/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2014-2019. All rights reserved.
 * Description: 二级加密，重新打包版本镜像
 * Author: HSAN
 * Create: 2019-04-12
 * History: 2019-04-12 HSAN 初稿
 *          2019-08-27 zhengxinxin z00523165 用户态代码检视
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <sys/stat.h>

#ifdef __MACRO__
#endif
#define HI_HASH_LEN         32      /* sha256 摘要长度 */
#define HI_LINE_BUF         128
#define HI_CMD_LEN          4096
#define HI_PATH_LEN         1024
#define HI_GENERAL_NVCNTR   7       /* 升级次数控制，7个字节，最高位1个bit标识升级次数是否耗尽 */
#define HI_REVOKED_KEY_MASK_NUM 32  /* 密钥吊销列表 每个产品可支持最多32个二级密钥 */

#define RSA2048_PUBK_LEN 512 /* RSA2048算法：PubKLen=0x200 —— 包含了 (e, n)各2048bit，共4096bit=512B */

#define HI_ROUNDUP(n, align) (((n) + (align) - 1) & (~((align) - 1)))

#define MODULE_BOOT         "boot"
#define MODULE_OS           "os"
#define MODULE_APP          "app"

#define PARAM_OPT_CFG_FILE  "-cfg"
#define PARAM_OPT_IMG_DIR   "-imgdir"
#define PARAM_OPT_KEY_DIR   "-keydir"

struct HiRevokedKey {
    unsigned int  productId;          /* 产品标识 */
    unsigned int  revokedKeyMask;     /* 吊销列表 */
    unsigned char sign[0];            /* 根公钥签名 */
};

struct HiSubPubk {
    unsigned int  productId;     /* 产品标识 */
    unsigned int  subkId;        /* 二级公钥标识 [0-31] */
    unsigned char subKey[0];     /* 二级公钥 */
};

struct HiBlHeader {
    unsigned int  preamble;                /* 前导码 (0x55aa55aa) */
    int           headLen;                 /* 头长度 (包含PubK，单位: 字节) */
    int           esbcOffset;              /* ESBC 首地址 */
    int           revokedKeyOffset;        /* 二级密钥吊销信息首地址 */
    int           subkOffset;              /* 二级公钥首地址 */
    int           subkSignOffset;          /* 二级公钥签名首地址 */
    int           biosOffset;              /* BIOS 首地址 */
    int           biosSignOffset;          /* BIOS 签名首地址 */
    char          pubkAlg[4];              /* 公钥签名算法 */
    int           pubkLen;                 /* 公钥长度 */
    int           revokedKeyMask;          /* 二级密钥吊销列表 */
    int           nvCntr;                  /* Hiboot版本号，用于版本校验 */
    unsigned int  ddrbinOffset;            /* hi_ddr_init 首地址 */
    unsigned int  ddrbinSignOffset;        /* hi_ddr_init 签名首地址 */
    unsigned char resv[8];                 /* 预留扩展 */
    unsigned char pubKey[0];               /* 根公钥，长度为 pubkLen */
};

struct HiGeneralHeader {
    unsigned int preamble;      /* 前导码 (0x7b5a5a7b) */
    int          productId;
    int          imgOffset;
    int          imgSignOffset;
    unsigned int nvCntr[HI_GENERAL_NVCNTR];
};

struct FilePathParam {
    char *cfgFile;
    char *keyDir;
    char *imgDir;
    char src[HI_PATH_LEN];
    char out[HI_PATH_LEN];
    char key[HI_PATH_LEN];
};

static void PrintUsage(char *argv[])
{
    printf("usage:\r\n");
    printf("\t%s cmd", argv[0]);
    printf("  -cfg <sec cfg path>");
    printf("  -imgdir <target image path> ]");
    printf("  -keydir <top of keys dir>");
    printf("\r\n\tcmd\t boot|os|app");
    printf("\r\n");
    printf("\r\nEach option has no default value!\r\n");
}

static int GetFileSize(const char *path)
{
    int fileSize = -1;
    struct stat statBuff;

    if (stat(path, &statBuff) < 0) {
        return fileSize;  
    } else {
        fileSize = statBuff.st_size;
    }

    return fileSize;
}

void ReadBootcfgPara(char *line, struct HiBlHeader *header)
{
    char *pos = NULL;
    
    pos = strstr(line, "BLPreamble");
    if (pos) {
        pos += strlen("BLPreamble=");
        header->preamble = strtoul(pos, NULL, 16);
    }

    pos = strstr(line, "PubKAlg");
    if (pos) {
        pos += strlen("PubKAlg=");
        strncpy(header->pubkAlg, pos, 3);
    }

    pos = strstr(line, "PubKLen");
    if (pos) {
        pos += strlen("PubKLen=");
        header->pubkLen = strtoul(pos, NULL, 10);
    }

    pos = strstr(line, "RevokedKeyMask");
    if (pos) {
        pos += strlen("RevokedKeyMask=");
        header->revokedKeyMask = strtoul(pos, NULL, 16);
    }

    pos = strstr(line, "BLNVCounter");
    if (pos) {
        pos += strlen("BLNVCounter=");
        header->nvCntr = strtoul(pos, NULL, 16);
    }
}

/* config : 配置文件(每一行一个配置，key=value，"="两边不能有空白符，"#"开始的行是注释) */
static int ReadBootcfg(struct HiBlHeader *header, const char *config, unsigned int *pageSize, unsigned int *productId)
{
    FILE *fp = NULL;
    char *pos = NULL;
    char line[HI_LINE_BUF] = {0};

    fp = fopen(config, "r");
    if (fp == NULL) {
        printf("error! open file fail :%s\r\n", config);
        exit (-1);
    }

    while (!feof(fp)) {
        memset(line, 0, HI_LINE_BUF);
        fgets(line, HI_LINE_BUF, fp);

        if (strchr(line, '#')) {
            continue;
        }
        
        pos = strstr(line, "ProductID");
        if (pos) {
            pos += strlen("ProductID=");
            *productId = strtoul(pos, NULL, 10);
        }

        ReadBootcfgPara(line, header);

        pos = strstr(line, "pagesize");
        if (pos) {
            pos += strlen("pagesize=");
            if (pageSize) {
                (*pageSize) = strtoul(pos, NULL, 10);
            }
        }
    }

    fclose(fp);
    return 0;
}

/* config : 配置文件(每一行一个配置，key=value，"="两边不能有空白符，"#"开始的行是注释) */
static int ReadGeneralCfg(struct HiGeneralHeader *header, const char *config)
{
    FILE *fp = NULL;
    int i;
    char *pos = NULL;
    char line[HI_LINE_BUF] = {0};

    fp = fopen(config, "r");
    if (fp == NULL) {
        printf("error! open file fail :%s\r\n", config);
        exit (-1);
    }

    while (!feof(fp)) {
        memset(line, 0, HI_LINE_BUF);
        fgets(line, HI_LINE_BUF, fp);

        /* 跳过注释行 */
        if (strchr(line, '#')) {
            continue;
        }

        pos = strstr(line, "ProductID");
        if (pos) {
            pos += strlen("ProductID=");
            header->productId = strtoul(pos, NULL, 10);
        }

        pos = strstr(line, "KLPreamble");
        if (pos) {
            pos += strlen("KLPreamble=");
            header->preamble = strtoul(pos, NULL, 16);
        }

        pos = strstr(line, "NVCOUNTER");
        if (!pos) {
            continue;
        }
        pos += strlen("NVCOUNTER={");

        for (i = 0; i < HI_GENERAL_NVCNTR; i++) {
            header->nvCntr[i] = strtoul(pos, NULL, 16);
            while (*pos != ','  && *pos != '}') {
                if (*pos == '\0') {
                    printf("error! get  general nvcounter fail \r\n");
                    break;
                }
                pos++;
            }
            pos++;
        }
    }

    fclose(fp);
    return 0;
}

static void GenDgst(const char *file, const char *dgst)
{
    char cmd[HI_CMD_LEN] = {0};

    snprintf(cmd, HI_CMD_LEN, "openssl dgst -sha256 -binary -out %s %s", dgst, file);
    system(cmd);
}

static int WriteHeader(const char *target, const void *header, unsigned int len)
{
    FILE *fp = NULL; 
    
    fp = fopen(target, "w+");
    if (fp == NULL) {
        printf("error! fail to open file :%s\r\n", target);
        return -1;
    }

    fwrite(header, len, 1, fp);
    fclose(fp);

    return 0;
}

static int TailPadding(unsigned int padLen, char padding, const char *target)
{
    FILE *fp = NULL;

    fp = fopen(target, "a+");
    if (fp == NULL) {
        printf("error! fail to open file :%s\r\n", target);
        return -1;
    }

    while (padLen--) {
        fputc(padding, fp);
    }
    fclose(fp);

    return 0;
}

static int GenRevokedKeyFile(struct HiBlHeader *header, unsigned int productId, const char *target)
{
    FILE *fp = NULL;
    struct HiRevokedKey *revokedKey = NULL;

    revokedKey = (struct HiRevokedKey *)malloc(sizeof(struct HiRevokedKey) + (header->pubkLen >> 1));
    if (revokedKey == NULL) {
        printf("revokedKey malloc failed.\n");
        return -1;
    }

    revokedKey->productId = productId;
    revokedKey->revokedKeyMask = header->revokedKeyMask;

    fp = fopen(target, "wb+");
    if (fp == NULL) {
        printf("error! fail to open file: %s\n", target);
        free(revokedKey);
        return -1;
    }

    fwrite(revokedKey, 1, offsetof(struct HiRevokedKey, sign), fp);
    fclose(fp);
    free(revokedKey);

    return 0;
}

static int WrapSubk(struct HiBlHeader *header, unsigned int productId, const char *key, const char *target)
{
    FILE *fp = NULL;
    char cmd[HI_CMD_LEN] = {0};
    unsigned int keyId = 0;
    unsigned int i;
    struct HiSubPubk *subKey = NULL;

    /* 找到一个最小的未被吊销的二级密钥id */
    printf("[INFO] revoked key mask: 0x%08x\n", header->revokedKeyMask);
    for (i = 0; i < HI_REVOKED_KEY_MASK_NUM; i++) {
        if (((header->revokedKeyMask >> i) & 0x1) == 0) {
            keyId = i;
            break;
        }
    }

    if (i == HI_REVOKED_KEY_MASK_NUM) {
        printf("error! all subk have been revoked!\n");
        return -1;
    }

    printf("[INFO] sub key id is : %u\n", keyId);
    
    subKey = (struct HiSubPubk *)malloc(sizeof(struct HiSubPubk) + header->pubkLen);
    if (subKey == NULL) {
        printf("sub key malloc failed.!");
        return -1;
    }

    fp = fopen(target, "wb+");
    if (fp == NULL) {
        printf("error! fail to open file: %s\n", target);
        free(subKey);
        return -1;
    }

    subKey->productId = productId;
    subKey->subkId = keyId;
    fwrite(subKey, 1, offsetof(struct HiSubPubk, subKey), fp);
    fclose(fp);
    free(subKey);

    snprintf(cmd, HI_CMD_LEN, "cat %s >> %s", key, target);
    system(cmd);

    return 0;
}

static int GenSign(struct HiBlHeader *header, const char *key, const char *target, const char *sign)
{
    FILE *fp = NULL;
    char  cmd[HI_CMD_LEN] = {0};
    unsigned int signLenMin = (header->pubkLen >> 1);
    unsigned int padLen = signLenMin - HI_HASH_LEN;

    /* 生成摘要，文件命名为 : ${target}.hash */
    snprintf(cmd, HI_CMD_LEN, "openssl dgst -sha256 -binary -out %s.hash %s", target, target);
    system(cmd);

    /* 在摘要前面补0，文件命名为: ${target}.hash.padding */
    snprintf(cmd, HI_CMD_LEN, "%s.hash.padding", target);
    fp = fopen(cmd, "w+");
    if (fp == NULL) {
        printf("error! fail to open file :%s\r\n", cmd);
        return -1;
    }

    /* 前端填充0，补齐签名需要的最小长度 */
    while (padLen--) {
        fputc(0, fp);
    }
    fclose(fp);
    snprintf(cmd, HI_CMD_LEN, "cat %s.hash >> %s.hash.padding", target, target);
    system(cmd);

    /* 生成摘要签名，文件命名为: ${target}.sg */
    snprintf(cmd, HI_CMD_LEN, "openssl rsautl -sign -raw -inkey %s -in %s.hash.padding -out %s", key, target, sign);
    system(cmd);

    return 0;
}

static void AppendModule(const char *module, const char *target)
{
    char cmd[HI_CMD_LEN] = {0};

    /* 将模块写到文件末尾 */
    snprintf(cmd, HI_CMD_LEN, "cat %s >> %s", module, target);
    system(cmd);
}

int ResolvePara(int argc, char *argv[], struct FilePathParam *packPath)
{
    int argId;

    argId = 2;
    while (argId < argc) {
        if (!strcmp(argv[argId], PARAM_OPT_CFG_FILE)) {
            packPath->cfgFile = argv[argId + 1];
        } else if (!strcmp(argv[argId], PARAM_OPT_IMG_DIR)) {
            packPath->imgDir = argv[argId + 1];
        } else if (!strcmp(argv[argId], PARAM_OPT_KEY_DIR)) {
            packPath->keyDir = argv[argId + 1];
        } else {
            printf("error! invalid para %s\r\n", argv[argId]);
            PrintUsage(argv);
            return -1;
        }
        argId += 2;
    }

    if (!(packPath->cfgFile && packPath->imgDir && packPath->keyDir)) {
        PrintUsage(argv);
        return -1;
    }

    return 0;
}

static int AlignHiEsbc(char *imgDir, char *esbcDir, char *keyDir)
{
    char tmp[HI_CMD_LEN] = {0};
    char out[HI_PATH_LEN] = {0};
    char pub[HI_PATH_LEN] = {0};
    unsigned int size = GetFileSize(esbcDir);
    int ret;
    
    /* 保存原始的hi_esbc.bin */
    snprintf(out, HI_PATH_LEN, "%s/sec_tmp/hi_esbc_origin.bin", imgDir);
    snprintf(tmp, HI_CMD_LEN, "cat %s > %s", esbcDir, out);
    ret = system(tmp);
    if (ret != 0) {
        printf("[ERROR] generate hi_esbc_origin.bin fail \n");
        return -1;
    }  
    printf("info: align hi-esbc.bin 4 bytes!\n");
    /* 4字节对齐，补0x0 */
    ret = TailPadding(((size / 4) + 1) * 4 - size, 0x0, esbcDir);
    if (ret != 0) {
        printf("[ERROR] TailPadding hi_esbc.bin fail \n");
        return -1;
    }  
    snprintf(pub, HI_PATH_LEN, "%s/root/pub.bin", keyDir);
    snprintf(out, HI_PATH_LEN, "%s/sec_tmp/hi_pubk_esbc", imgDir);
    snprintf(tmp, HI_CMD_LEN, "cat %s %s > %s", pub, esbcDir, out);
    ret = system(tmp);
    if (ret != 0) {
        printf("[ERROR] generate hi_pubk_esbc fail \n");
        return -1;
    }
    return 0;
}

int ChkIsRsa2048(struct HiBlHeader *header)
{
    if (header->pubkLen == RSA2048_PUBK_LEN) {
        return 1;
    } else {
        return 0;
    }
}

int Rsa2048PaddingEsbc(char *imgDir, char *keyDir)
{
    char src[HI_PATH_LEN] = {0};
    char out[HI_PATH_LEN] = {0};
    char cmdBuf[HI_CMD_LEN] = {0};
    int ret;

    snprintf(src, HI_PATH_LEN, "%s/sec_tmp/hi_esbc.bin", imgDir);
    snprintf(cmdBuf, HI_CMD_LEN, "mv %s %s/sec_tmp/hi_esbc_nopad.bin", src, imgDir);
    ret = system(cmdBuf);
    if (ret != 0) {
        printf("[ERROR] Rsa2048PaddingEsbc mv\n");
        return -1;
    }

    snprintf(cmdBuf, HI_CMD_LEN, "touch %s", src);
    ret = system(cmdBuf);
    if (ret != 0) {
        printf("[ERROR] Rsa2048PaddingEsbc touch\n");
        return -1;
    }

    ret = TailPadding(RSA2048_PUBK_LEN, 0, src);
    if (ret != 0) {
        printf("[ERROR] Rsa2048PaddingEsbc TailPadding\n");
        return -1;
    }

    snprintf(cmdBuf, HI_CMD_LEN, "cat %s/sec_tmp/hi_esbc_nopad.bin >> %s", imgDir, src);
    ret = system(cmdBuf);
    if (ret != 0) {
        printf("[ERROR] Rsa2048PaddingEsbc cat\n");
        return -1;
    }

    snprintf(out, HI_PATH_LEN, "%s/sec_tmp/hi_pubk_esbc", imgDir);
    snprintf(cmdBuf, HI_CMD_LEN, "cat %s/root/pub.bin %s > %s", keyDir, src, out);
    ret = system(cmdBuf);
    if (ret != 0) {
        printf("[ERROR] generate hi_pubk_esbc fail \n");
        return -1;
    }

    return 0;
}

int FillHeaderPare(struct HiBlHeader *header, unsigned int pageSize, char *src, char *imgDir, char *keyDir)
{
    int fileSize;
    int ret;

    header->headLen = HI_ROUNDUP(sizeof(struct HiBlHeader)+ header->pubkLen, pageSize);  /* 包含了根公钥的长度 */

    if (ChkIsRsa2048(header)) {
        header->headLen -= RSA2048_PUBK_LEN;
        ret = Rsa2048PaddingEsbc(imgDir, keyDir);
        if (ret != 0) {
            return -1;
        }
    }

    header->esbcOffset = header->headLen;

    snprintf(src, HI_PATH_LEN, "%s/sec_tmp/hi_esbc.bin", imgDir);
    fileSize = GetFileSize(src);
    
    /* hi_esbc.bin非4字节对齐时，补0对齐 */
    if (fileSize % 4 != 0) {
        ret = AlignHiEsbc(imgDir, src, keyDir);
        if (ret != 0) {
            return -1;
        }
    }

    header->revokedKeyOffset = header->esbcOffset + GetFileSize(src);

    snprintf(src, HI_PATH_LEN, "%s/sec_tmp/revoked_key", imgDir);
    header->subkOffset = header->revokedKeyOffset + GetFileSize(src) + (header->pubkLen >> 1);

    snprintf(src, HI_PATH_LEN, "%s/sec_tmp/sub_pubk.bin", imgDir);
    header->subkSignOffset = header->subkOffset + GetFileSize(src);
    
    header->biosOffset = header->subkSignOffset + (header->pubkLen >> 1);

    snprintf(src, HI_PATH_LEN, "%s/sec_tmp/hi_bios.bin", imgDir);
    header->biosSignOffset = header->biosOffset + GetFileSize(src);

    header->ddrbinOffset = header->biosSignOffset + (header->pubkLen >> 1);

    snprintf(src, HI_PATH_LEN, "%s/sec_tmp/hi_ddr_init.bin", imgDir);
    header->ddrbinSignOffset = header->ddrbinOffset + GetFileSize(src);

    return 0;
}

int BootPackMirror(struct FilePathParam *packPath, struct HiBlHeader *header)
{
    char tmp[HI_PATH_LEN] = {0};
    int ret;

    /* 生成 PubK+ESBC 的摘要(sha256) */
    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/hi_pubk_esbc", packPath->imgDir);
    snprintf(packPath->out, HI_PATH_LEN, "%s/sec_tmp/hi_pubk_esbc.hash", packPath->imgDir);
    GenDgst(tmp, packPath->out);

    /* 生成镜像 */
    /* 1. header */
    snprintf(packPath->out, HI_PATH_LEN, "%s/sec_tmp/hi_bootS.bin", packPath->imgDir);
    ret = WriteHeader(packPath->out, (void *)header, sizeof(struct HiBlHeader));
    if (ret != 0) {
        printf("[ERROR] write header fail.\n");
        return -1;
    }

    /* 2. PubK(root) */
    snprintf(tmp, HI_PATH_LEN, "%s/root/pub.bin", packPath->keyDir);
    AppendModule(tmp, packPath->out);
    /* header 剩余部分填充0 */
    TailPadding((header->headLen - sizeof(struct HiBlHeader) - header->pubkLen), 0, packPath->out);

    /* 3. ESBC */
    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/hi_esbc.bin", packPath->imgDir);
    AppendModule(tmp, packPath->out);

    /* 4. 吊销信息以及签名 */
    snprintf(packPath->src, HI_PATH_LEN, "%s/sec_tmp/revoked_key", packPath->imgDir);
    AppendModule(packPath->src, packPath->out);

    snprintf(packPath->key, HI_PATH_LEN, "%s/root/pri.pem", packPath->keyDir);
    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/revoked_key.sg", packPath->imgDir);
    ret = GenSign(header, packPath->key, packPath->src, tmp);
    if (ret != 0) {
        printf("[ERROR] gen revoked key sign fail.\n");
        return -1;
    }
    AppendModule(tmp, packPath->out);

    /* 5. 二级密钥以及签名 */
    snprintf(packPath->src, HI_PATH_LEN, "%s/sec_tmp/sub_pubk.bin", packPath->imgDir);
    AppendModule(packPath->src, packPath->out);

    snprintf(packPath->key, HI_PATH_LEN, "%s/root/pri.pem", packPath->keyDir);
    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/sub_pubk.bin.sg", packPath->imgDir);
    ret = GenSign(header, packPath->key, packPath->src, tmp);
    if (ret != 0) {
        printf("[ERROR] gen subk sign fail.\n");
        return -1;
    }
    AppendModule(tmp, packPath->out);

    /* 6. BIOS以及签名 */
    snprintf(packPath->src, HI_PATH_LEN, "%s/sec_tmp/hi_bios.bin", packPath->imgDir);
    AppendModule(packPath->src, packPath->out);

    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/hi_bios.bin.sg", packPath->imgDir);
    snprintf(packPath->key, HI_PATH_LEN, "%s/sub/pri.pem", packPath->keyDir);
    ret = GenSign(header, packPath->key, packPath->src, tmp);
    if (ret != 0) {
        printf("[ERROR] gen bios sign fail.\n");
        return -1;
    }
    AppendModule(tmp, packPath->out);

    /* 7. ddr_init.bin以及签名 */
    snprintf(packPath->src, HI_PATH_LEN, "%s/sec_tmp/hi_ddr_init.bin", packPath->imgDir);
    AppendModule(packPath->src, packPath->out);

    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/hi_ddr_init.bin.sg", packPath->imgDir);
    snprintf(packPath->key, HI_PATH_LEN, "%s/root/pri.pem", packPath->keyDir);
    ret = GenSign(header, packPath->key, packPath->src, tmp);
    if (ret != 0) {
        printf("[ERROR] gen hi_ddr_init sign fail.\n");
        return -1;
    }
    AppendModule(tmp, packPath->out);

    return 0;
}

static int DoBootPack(int argc, char *argv[])
{
    struct HiBlHeader header;
    unsigned int pageSize = 0;
    unsigned int productId = 0;
    int ret;
    struct FilePathParam bootPackPath = { NULL, NULL, NULL, {0}, {0}, {0} };

    /* 解析参数 */
    ret = ResolvePara(argc, argv, &bootPackPath);
    if (ret != 0) {
        return -1;
    }

    /* 读取配置文件，填充BL HEADER数据 */
    memset(&header, 0, sizeof(struct HiBlHeader));
    ReadBootcfg(&header, bootPackPath.cfgFile,  &pageSize, &productId);

    /* 生成吊销信息文件(revoked_key) */
    snprintf(bootPackPath.out, HI_PATH_LEN, "%s/sec_tmp/revoked_key", bootPackPath.imgDir);
    GenRevokedKeyFile(&header, productId, bootPackPath.out);

    /* 格式化二级密钥(sub_pubk.bin) */
    snprintf(bootPackPath.key, HI_PATH_LEN, "%s/sub/pub.bin", bootPackPath.keyDir);
    snprintf(bootPackPath.out, HI_PATH_LEN, "%s/sec_tmp/sub_pubk.bin", bootPackPath.imgDir);
    ret = WrapSubk(&header, productId, bootPackPath.key, bootPackPath.out);
    if (ret != 0) {
        printf("[ERROR] wrap subk fail.\n");
        return -1;
    }

    /* 填充header参数 */
    ret = FillHeaderPare(&header, pageSize, bootPackPath.src, bootPackPath.imgDir, bootPackPath.keyDir);
    if (ret != 0) {
        return -1;
    }
    ret = BootPackMirror(&bootPackPath, &header);
    if (ret != 0) {
        return -1;
    }
    return 0;
}

static int DoOsPack(int argc, char *argv[])
{
    int argId;
    int ret;
    unsigned int productId;
    struct FilePathParam appPackPath = { NULL, NULL, NULL, {0}, {0}, {0} };
    char tmp[HI_PATH_LEN] = {0};
    struct HiGeneralHeader header;
    struct HiBlHeader blHeader;

    argId = 2;
    while (argId < argc) {
        if (!strcmp(argv[argId], PARAM_OPT_CFG_FILE)) {
            appPackPath.cfgFile = argv[argId + 1];
        } else if (!strcmp(argv[argId], PARAM_OPT_IMG_DIR)) {
            appPackPath.imgDir = argv[argId + 1];
        } else if (!strcmp(argv[argId], PARAM_OPT_KEY_DIR)) {
            appPackPath.keyDir = argv[argId + 1];
        } else {
            printf("error! invalid para %s\r\n", argv[argId]);
            PrintUsage(argv);
            return -1;
        }
        argId += 2;
    }

    memset(&blHeader, 0, sizeof(blHeader));
    ReadBootcfg(&blHeader, appPackPath.cfgFile, NULL, &productId);

    memset(&header, 0, sizeof(header));
    ReadGeneralCfg(&header, appPackPath.cfgFile);
    header.imgOffset = sizeof(header);

    snprintf(appPackPath.out, HI_PATH_LEN, "%s/sec_tmp/kernelS.images", appPackPath.imgDir);
    snprintf(appPackPath.src, HI_PATH_LEN, "%s/sec_tmp/kernel.images", appPackPath.imgDir);
    header.imgSignOffset = header.imgOffset + GetFileSize(appPackPath.src);

    WriteHeader(appPackPath.out, &header, sizeof(header));
    AppendModule(appPackPath.src, appPackPath.out);

    snprintf(appPackPath.key, HI_PATH_LEN, "%s/sub/pri.pem", appPackPath.keyDir);
    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/kernel.images.sg", appPackPath.imgDir);
    ret = GenSign(&blHeader, appPackPath.key, appPackPath.out, tmp);
    if (ret != 0) {
        printf("[ERROR] gen kernel sign fail.\n");
        return -1;
    }
    AppendModule(tmp, appPackPath.out);

    return 0;
}

static int DoAppPack(int argc, char *argv[])
{
    int argId;
    int ret;
    unsigned int productId;
    struct FilePathParam appPackPath = { NULL, NULL, NULL, {0}, {0}, {0} };
    char tmp[HI_PATH_LEN] = {0};
    struct HiGeneralHeader header;
    struct HiBlHeader blHeader;

    argId = 2;
    while (argId < argc) {
        if (!strcmp(argv[argId], PARAM_OPT_CFG_FILE)) {
            appPackPath.cfgFile = argv[argId + 1];
        } else if (!strcmp(argv[argId], PARAM_OPT_IMG_DIR)) {
            appPackPath.imgDir = argv[argId + 1];
        } else if (!strcmp(argv[argId], PARAM_OPT_KEY_DIR)) {
            appPackPath.keyDir = argv[argId + 1];
        } else {
            printf("error! invalid para %s\r\n", argv[argId]);
            PrintUsage(argv);
            return -1;
        }
        argId += 2;
    }

    memset(&blHeader, 0, sizeof(blHeader));
    ReadBootcfg(&blHeader, appPackPath.cfgFile, NULL, &productId);

    memset(&header, 0, sizeof(header));
    header.productId = productId;
    header.imgOffset = sizeof(header);

    snprintf(appPackPath.out, HI_PATH_LEN, "%s/sec_tmp/rootfsS.jffs2", appPackPath.imgDir);
    snprintf(appPackPath.src, HI_PATH_LEN, "%s/rootfs.jffs2", appPackPath.imgDir);
    header.imgSignOffset = header.imgOffset + GetFileSize(appPackPath.src);

    WriteHeader(appPackPath.out, &header, sizeof(header));
    AppendModule(appPackPath.src, appPackPath.out);

    snprintf(appPackPath.key, HI_PATH_LEN, "%s/sub/pri.pem", appPackPath.keyDir);
    snprintf(tmp, HI_PATH_LEN, "%s/sec_tmp/rootfs.jffs2.sg", appPackPath.imgDir);
    ret = GenSign(&blHeader, appPackPath.key, appPackPath.out, tmp);
    if (ret != 0) {
        printf("[ERROR] gen rootfs sign fail.\n");
        return -1;
    }
    AppendModule(tmp, appPackPath.out);

    return 0;
}

int main(int argc, char *argv[])
{
    unsigned int argId;

    if (argc < 8) {
        PrintUsage(argv);
        return -1;
    }

    argId = 1; /* 解析模块 (boot/os/app) */
    if (!strcmp(argv[argId], MODULE_BOOT)) {
        DoBootPack(argc, argv);
    } else  if (!strcmp(argv[argId], MODULE_OS)) {
        DoOsPack(argc, argv);
    } else if (!strcmp(argv[argId], MODULE_APP)) {
        DoAppPack(argc, argv);
    } else {
        PrintUsage(argv);
        return -1;
    }

    return 0;
}