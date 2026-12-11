/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2019-2019. All rights reserved.
 * Description: 加密
 * Author: h00465620
 * Create: 2019-09-25
 * History: 2019-09-25 h00465620 基于os_enc的整改合入TEE的打包流程
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

#define HI_RET_FAIL (-1)
#define HI_RET_SUCC 0
#define HI_ARGC_MAX 9

#define HI_KEYFILE_SIZE 32
#define HI_KEYSTR_LEN   (HI_KEYFILE_SIZE * 2 + 1)

#define HI_PATH_LEN     256
#define HI_CMD_LEN      1024
#define HI_OSNVCNT_SIZE 7
#define HI_LINE_BUF     128
#define HI_ROUNDUP(addr, align) (((addr) + (align) - 1) & (~((align) - 1)))

#define HI_FLASH_BLOCK_SIZE (128 * 1024)    /* 128KB长度 */
#define HI_IMAGE_HASH_SIZE  32              /* image.hash = SHA256(image) 的长度字节 */
#define HI_KERNEL_SIGN_SIZE 256             /* kernel_enc 签名 kernel.sign 的长度字节 */
#define HI_RANDKEYS_SIZE    HI_KEYFILE_SIZE /* randkeys 长度32字节 */
#define HI_TWO_IV_SIZE      32
#define HI_KLHEADER_SIZE    (4 * 19)        /* klheader 长度76字节 */
#define HI_RESV_BLOCK_SIZE  (HI_FLASH_BLOCK_SIZE - HI_KLHEADER_SIZE - HI_TWO_IV_SIZE - \
                             HI_RANDKEYS_SIZE - HI_KERNEL_SIGN_SIZE - HI_IMAGE_HASH_SIZE)

#define HI_OFFSET_KLHEADER  (HI_FLASH_BLOCK_SIZE - HI_KLHEADER_SIZE)

#define HI_IVFILE_STR_LEN   (HI_TWO_IV_SIZE * 2 + 1)

struct HiKlHeaders {
    unsigned int klPreamble;
    unsigned int klHeadLen;
    unsigned int bl31Offset;
    unsigned int bl31Size;
    unsigned int secOsOffset;
    unsigned int secOsSize;
    unsigned int osOffset;
    unsigned int osSize;
    unsigned int randKeyOffset;
    unsigned int keyOffset; /* 三级加密Key */
    unsigned int osSignOffset;
    unsigned int osnvCounter[HI_OSNVCNT_SIZE];
    unsigned int resv[1];
};

/* HiKlHeaders resv[0] 表示img_type */
enum HiInputImgType {
    HI_IMGTYPE_JFFS = 0,
    HI_IMGTYPE_TEE  = 1,
};

struct HiKlBlockHeaders {
    unsigned char resvBlock[HI_RESV_BLOCK_SIZE];
    unsigned char imageHash[HI_IMAGE_HASH_SIZE];   /* 偏移 1FE54 */
    unsigned char kernelSign[HI_KERNEL_SIGN_SIZE]; /* 偏移 1FE74 */
    unsigned char randKeys[HI_RANDKEYS_SIZE];      /* 偏移 1FF74 */
    unsigned char iv[HI_TWO_IV_SIZE];              /* 偏移 1FF94 前16字节是 iv_kernel 后16字节iv_randkey */
    struct HiKlHeaders klHeaderBuf;                /* 偏移 1FFB4 */
};

struct InputCmdArgv {
    char *imgDir;
    char *encLevel;
    char *keyDir;
};

int PrintUsage(void)
{
    printf("usage:\r\n");
    printf("\t-imgdir   [image dir    ]\r\n");
    printf("\t-en_level [encrypt level 0 or 2]\r\n");
    printf("\t-sec_key  [sec_cfg dir  ]\r\n");
    printf("\t-img_type [0:jffs 1:tee ]\r\n");
    return HI_RET_SUCC;
}

unsigned int GetFileSize(const char *path)
{
    unsigned int fileSize = HI_RET_FAIL;
    struct stat statBuff;
    if (stat(path, &statBuff) < 0) {
        return fileSize;
    } else {
        fileSize = statBuff.st_size;
    }
    return fileSize;
}

unsigned int RoundupFile(const char *path, unsigned int align, unsigned int mode)
{
    FILE *file = NULL;
    unsigned int fileSize;
    unsigned int alignRem;
    char cmdStr[HI_CMD_LEN] = {0};

    fileSize = GetFileSize(path);

    /* 获取补齐长度 */
    alignRem = HI_ROUNDUP(fileSize, align) - fileSize;

    if (!alignRem) {
        return HI_RET_SUCC;
    }

    file = fopen("roundup_rem", "w+");
    if (file == NULL) {
        printf("error! open file fail: %s\r\n", path);
        return HI_RET_FAIL;
    }

    while (alignRem--) {
        fputc(0, file);
    }
    fclose(file);

    if (!mode) {
        snprintf(cmdStr, HI_CMD_LEN, "cat roundup_rem %s > roundup_new", path);
    } else {
        snprintf(cmdStr, HI_CMD_LEN, "cat %s roundup_rem > roundup_new", path);
    }
    puts(cmdStr);
    system(cmdStr);

    snprintf(cmdStr, HI_CMD_LEN, "mv -f roundup_new %s; rm -rf roundup_rem roundup_new", path);
    puts(cmdStr);
    system(cmdStr);

    return HI_RET_SUCC;
}

void ParaReadOsCfg(char *line, struct HiKlHeaders *header)
{
    char *pos = NULL;
    int offset;

    pos = strstr(line, "kl_preamble");
    if (pos) {
        pos += strlen("kl_preamble=");
        header->klPreamble = strtoul(pos, NULL, 16);
    }

    pos = strstr(line, "osnvcounter");
    if (!pos) {
        return;
    }
    
    pos += strlen("osnvcounter={");
    for (offset = 0; offset < HI_OSNVCNT_SIZE; offset++) {
            header->osnvCounter[offset] = strtoul(pos, NULL, 16);
            while (*pos != ',' && *pos != '}') {
                if (*pos == '\0') {
                    printf("error! get  osnvcounter fail \r\n");
                    break;
                }
                pos++;
            }
        pos++;
    }
}

int ReadOsCfg(struct HiKlHeaders *header, char *cfg)
{
    FILE *cfgFile = NULL;
    char line[HI_LINE_BUF] = {0};

    printf("open cfg file\r\n");
    cfgFile = fopen(cfg, "r");
    if (cfgFile == NULL) {
        printf("error! open file fail :%s\r\n", cfg);
        return HI_RET_FAIL;
    }

    while (!feof(cfgFile)) {
        memset(line, 0, HI_LINE_BUF);
        fgets(line, HI_LINE_BUF, cfgFile);

        if (strchr(line, '#')) {
            continue;
        }
        
        ParaReadOsCfg(line, header);
    }

    fclose(cfgFile);
    return HI_RET_SUCC;
}

int ReadKeyStr(const char *filePath, char *key)
{
    FILE *keyFile = NULL;
    unsigned char buff[HI_KEYFILE_SIZE] = {0};
    unsigned int i;

    if (GetFileSize(filePath) != HI_KEYFILE_SIZE) {
        printf("key file size is not %d bytes size=%d\r\n", HI_KEYFILE_SIZE, GetFileSize(filePath));
        return HI_RET_FAIL;
    }

    keyFile = fopen(filePath, "ro");
    if (keyFile == NULL) {
        printf("open file fail:%s\r\n", filePath);
        return HI_RET_FAIL;
    }
    fread(buff, 1, HI_KEYFILE_SIZE, keyFile);
    fclose(keyFile);

    for (i = 0; i < HI_KEYFILE_SIZE; i++) {
        snprintf(&key[i * 2], 3, "%02x", buff[i]);
    }

    return HI_RET_SUCC;
}

static int ReadFileDump(char *filePath, unsigned char *dataBuff, unsigned int readLen)
{
    FILE *fp = NULL;
    unsigned int fileSize;

    fp = fopen(filePath, "rb");
    if (fp == NULL) {
        printf("[err] Open File Fail %s\n", filePath);
        return HI_RET_FAIL;
    }

    fseek(fp, 0, SEEK_END);
    fileSize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (readLen != fileSize) {
        printf("[err] Read %s error size %u Byte\n", filePath, fileSize);
        fclose(fp);
        return HI_RET_FAIL;
    }

    fread(dataBuff, 1, readLen, fp);
    fclose(fp);
    return HI_RET_SUCC;
}

static int WriteFileDump(char *filePath, const unsigned char *dataBuff, unsigned int writeLen)
{
    FILE *fp = NULL;

    fp = fopen(filePath, "wb");
    if (fp == NULL) {
        printf("[err] Open File Fail %s\n", filePath);
        return HI_RET_FAIL;
    }

    fwrite(dataBuff, 1, writeLen, fp);
    fclose(fp);
    return HI_RET_SUCC;
}

int WriteKlHeader(const char *filePath, struct HiKlHeaders *klHeader)
{
    FILE *file = NULL;

    file = fopen(filePath, "w+");
    if (file == NULL) {
        printf("open file fail:%s\r\n", filePath);
        return HI_RET_FAIL;
    }

    fwrite(klHeader, 1, sizeof(struct HiKlHeaders), file);
    fclose(file);

    return HI_RET_SUCC;
}

/* 随机iv零级cbc加密函数 */
int EncLevel0(const char *imgDir, const char *keyDir, struct HiKlHeaders *klHeader,
              struct HiKlBlockHeaders *klBlockHeader)
{
    char filePath[HI_PATH_LEN] = {0};
    char keyStr[HI_KEYSTR_LEN] = {0};
    char cmdStr[HI_CMD_LEN] = {0};
    char ivStr[HI_IVFILE_STR_LEN] = {0};
    char ivRandkey[HI_TWO_IV_SIZE + 1] = {0};

    /* 读 randkey 的iv */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt_tee/iv", keyDir);
    ReadKeyStr(filePath, ivStr);
    strncpy(ivRandkey, &ivStr[HI_TWO_IV_SIZE], HI_TWO_IV_SIZE);

    snprintf(filePath, HI_PATH_LEN, "%s/encrypt_tee/iv", keyDir);
    ReadFileDump(filePath, klBlockHeader->iv, HI_TWO_IV_SIZE);

    /* 0级不加密，复制kernel.images为kernel_S.images */
    snprintf(cmdStr, HI_CMD_LEN, "cp %s/kernel.images %s/sec_tmp/kernel_S.images", imgDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/kernel_S.images", imgDir);
    klHeader->osSize = GetFileSize(filePath);
    klHeader->keyOffset = 0; /* keyOffset为0，表示不加密的镜像 */
    klHeader->randKeyOffset = HI_FLASH_BLOCK_SIZE - HI_KLHEADER_SIZE - HI_TWO_IV_SIZE - HI_RANDKEYS_SIZE;
    klHeader->osSignOffset = klHeader->randKeyOffset - HI_KERNEL_SIGN_SIZE; /* randKeyOffset - sizeof(kernel.sign) */

    /* 对randkey进行加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt_tee/msk", keyDir);
    ReadKeyStr(filePath, keyStr);

    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-cbc -K %s -iv %s -in %s/encrypt_tee/randkey -nopad -out %s/sec_tmp/randkeyS",
             keyStr, ivRandkey, keyDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);

    /* klheader写入临时文件 */
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/klheader", imgDir);
    WriteKlHeader(filePath, klHeader);

    /* 将加密key + iv + klheader + 加密kernel打包成一个文件 */
    snprintf(cmdStr, HI_CMD_LEN,
             "cat %s/sec_tmp/randkeyS %s/encrypt_tee/iv %s/sec_tmp/klheader %s/sec_tmp/kernel_S.images > %s/sec_tmp/kernel.enc",
             imgDir, keyDir, imgDir, imgDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);

    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/randkeyS", imgDir);
    ReadFileDump(filePath, klBlockHeader->randKeys, HI_RANDKEYS_SIZE);
    memcpy(&klBlockHeader->klHeaderBuf, klHeader, sizeof(struct HiKlHeaders));

    return HI_RET_SUCC;
}

/* 随机iv二级cbc加密函数 */
int EncLevel2(const char *imgDir, const char *keyDir, struct HiKlHeaders *klHeader,
              struct HiKlBlockHeaders *klBlockHeader)
{
    char filePath[HI_PATH_LEN] = {0};
    char keyStr[HI_KEYSTR_LEN] = {0};
    char cmdStr[HI_CMD_LEN] = {0};
    char ivStr[HI_IVFILE_STR_LEN] = {0};
    char ivKernel[HI_TWO_IV_SIZE + 1]  = {0};
    char ivRandkey[HI_TWO_IV_SIZE + 1] = {0};

    /* 读kernel和randkey的iv */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt_tee/iv", keyDir);
    ReadKeyStr(filePath, ivStr);
    strncpy(ivKernel, ivStr, HI_KEYFILE_SIZE);
    strncpy(ivRandkey, &ivStr[HI_KEYFILE_SIZE], HI_KEYFILE_SIZE);

    snprintf(filePath, HI_PATH_LEN, "%s/encrypt_tee/iv", keyDir);
    ReadFileDump(filePath, klBlockHeader->iv, HI_TWO_IV_SIZE);

    /* 对Kernel.images加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt_tee/randkey", keyDir);
    ReadKeyStr(filePath, keyStr);

    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-cbc -K %s -iv %s -in %s/kernel.images -nopad -out %s/sec_tmp/kernel_S.images",
             keyStr, ivKernel, imgDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/kernel_S.images", imgDir);
    klHeader->osSize = GetFileSize(filePath);
    klHeader->randKeyOffset = HI_FLASH_BLOCK_SIZE - HI_KLHEADER_SIZE - HI_TWO_IV_SIZE - HI_RANDKEYS_SIZE;
    klHeader->keyOffset = klHeader->randKeyOffset; /* keyOffset不为0，表示加密的镜像 */
    klHeader->osSignOffset = klHeader->randKeyOffset - HI_KERNEL_SIGN_SIZE; /* randKeyOffset - sizeof(kernel.sign) */

    /* 对randkey进行加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt_tee/msk", keyDir);
    ReadKeyStr(filePath, keyStr);

    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-cbc -K %s -iv %s -in %s/encrypt_tee/randkey -nopad -out %s/sec_tmp/randkeyS",
             keyStr, ivRandkey, keyDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/randkeyS", imgDir);

    /* klheader写入临时文件 */    
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/klheader", imgDir);
    WriteKlHeader(filePath, klHeader);

    /* 将加密key + iv + klheader + 加密kernel打包成一个文件 */
    snprintf(cmdStr, HI_CMD_LEN,
             "cat %s/sec_tmp/randkeyS %s/encrypt_tee/iv %s/sec_tmp/klheader %s/sec_tmp/kernel_S.images > %s/sec_tmp/kernel.enc",
             imgDir, keyDir, imgDir, imgDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);

    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/randkeyS", imgDir);
    ReadFileDump(filePath, klBlockHeader->randKeys, HI_RANDKEYS_SIZE);
    memcpy(&klBlockHeader->klHeaderBuf, klHeader, sizeof(struct HiKlHeaders));

    return HI_RET_SUCC;
}

int CheckInputCmdArgv(int argc, char *argv[], struct InputCmdArgv *cmdArgv, struct HiKlHeaders *klHeader)
{
    char *imgType = NULL;
    int cnt = 1;

    if (argc < HI_ARGC_MAX) {
        PrintUsage();
        return HI_RET_FAIL;
    }

    while (cnt < argc) {
        if (!strcmp(argv[cnt], "-imgdir")) {
            cmdArgv->imgDir = argv[cnt + 1];
        } else if (!strcmp(argv[cnt], "-en_level")) {
            cmdArgv->encLevel = argv[cnt + 1];
        } else if (!strcmp(argv[cnt], "-sec_key")) {
            cmdArgv->keyDir = argv[cnt + 1];
        } else if (!strcmp(argv[cnt], "-img_type")) {
            imgType = argv[cnt + 1];
        } else {
            PrintUsage();
            return HI_RET_FAIL;
        }
        cnt += 2;
    }

    if (!(cmdArgv->imgDir && cmdArgv->encLevel && cmdArgv->keyDir)) {
        PrintUsage();
        return HI_RET_FAIL;
    }

    if (!strcmp(imgType, "0")) {
        klHeader->resv[0] = HI_IMGTYPE_JFFS;
    } else if (!strcmp(imgType, "1")) {
        klHeader->resv[0] = HI_IMGTYPE_TEE;
    } else {
        PrintUsage();
        return HI_RET_FAIL;
    }

    return HI_RET_SUCC;
}

int HeaderCfgInit(struct InputCmdArgv cmdArgv, struct HiKlHeaders *klHeader)
{
    char subDir[HI_PATH_LEN] = {0};

    snprintf(subDir, HI_PATH_LEN, "%s/hi_klheader.cfg", cmdArgv.keyDir);
    if (ReadOsCfg(klHeader, subDir)) {
        return HI_RET_FAIL;
    }

    klHeader->klHeadLen = HI_KLHEADER_SIZE;
    klHeader->bl31Offset = HI_FLASH_BLOCK_SIZE;
    klHeader->secOsOffset = klHeader->bl31Offset;
    klHeader->osOffset = klHeader->secOsOffset;
    return HI_RET_SUCC;
}

int CalcKernelHash(const char *secTmp, const char *imgDir)
{
    char subDir[HI_PATH_LEN] = {0};
    char cmdStr[HI_CMD_LEN] = {0};

    /* 将kernel镜像按加密块大小补齐 */
    snprintf(subDir, HI_PATH_LEN, "%s/kernel.images", imgDir);
    if (RoundupFile(subDir, HI_KEYFILE_SIZE, 1)) {
        return HI_RET_FAIL;
    }

     /* 计算kernel.images的hash值 */
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl dgst -binary -out %s/images.hash -sha256 %s/kernel.images", secTmp, imgDir);
    system(cmdStr);

    return HI_RET_SUCC;
}

int CalcKernelEncSign(const char *secTmp, const char *keyDir)
{
    char subDir[HI_PATH_LEN] = {0};
    char cmdStr[HI_CMD_LEN] = {0};

    /* 对镜像文件计算hash */
    snprintf(cmdStr, HI_CMD_LEN, "openssl dgst -binary -out %s/kernel.hash -sha256 %s/kernel.enc", secTmp, secTmp);
    puts(cmdStr);
    system(cmdStr);

    /* hash值为32字节，填充0补齐至签名秘钥的长度2048bit */
    snprintf(subDir, HI_PATH_LEN, "%s/kernel.hash", secTmp);
    if (RoundupFile(subDir, 256, 0)) {
        return HI_RET_FAIL;
    }

    /* 对hash签名 */
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl rsautl -sign -inkey %s/sign/os/pri.pem -in %s/kernel.hash -raw -out %s/kernel.sign",
             keyDir, secTmp, secTmp);
    puts(cmdStr);
    system(cmdStr);
    return HI_RET_SUCC;
}

/* 输出klblock_header文件 */
int OutputKlBlockHeader(const char *secTmp, struct HiKlBlockHeaders *klBlockHeader)
{
    char subDir[HI_PATH_LEN] = {0};

    /* 读 imageHash */
    snprintf(subDir, HI_PATH_LEN, "%s/images.hash", secTmp);
    if (ReadFileDump(subDir, klBlockHeader->imageHash, HI_IMAGE_HASH_SIZE)) {
        return HI_RET_FAIL;
    }

    /* 读 kernelSign */
    snprintf(subDir, HI_PATH_LEN, "%s/kernel.sign", secTmp);
    if (ReadFileDump(subDir, klBlockHeader->kernelSign, HI_KERNEL_SIGN_SIZE)) {
        return HI_RET_FAIL;
    }

    snprintf(subDir, HI_PATH_LEN, "%s/klblock_header", secTmp);
    if (WriteFileDump(subDir, (unsigned char *)klBlockHeader, sizeof(struct HiKlBlockHeaders))) {
        return HI_RET_FAIL;
    }

    return HI_RET_SUCC;
}

int main(int argc, char *argv[])
{
    char secTmp[HI_PATH_LEN] = {0};
    char cmdStr[HI_CMD_LEN] = {0};
    struct InputCmdArgv cmdArgv = {NULL};
    struct HiKlHeaders klHeader = {0};
    struct HiKlBlockHeaders klBlockHeader = {0};

    if (CheckInputCmdArgv(argc, argv, &cmdArgv, &klHeader)) {
        return HI_RET_FAIL;
    }

    if (HeaderCfgInit(cmdArgv, &klHeader)) {
        return HI_RET_FAIL;
    }

    /* 创建sec_tmp文件夹 */
    snprintf(secTmp, HI_PATH_LEN, "%s/sec_tmp", cmdArgv.imgDir);
    snprintf(cmdStr, HI_CMD_LEN, "rm %s -fr", secTmp);
    system(cmdStr);
    snprintf(cmdStr, HI_CMD_LEN, "mkdir -p %s", secTmp);
    system(cmdStr);

    if (CalcKernelHash(secTmp, cmdArgv.imgDir)) {
        return HI_RET_FAIL;
    }

    /* 加密镜像文件 */
    if (!strcmp(cmdArgv.encLevel, "2")) {
        EncLevel2(cmdArgv.imgDir, cmdArgv.keyDir, &klHeader, &klBlockHeader);
    } else if (!strcmp(cmdArgv.encLevel, "0")) {
        EncLevel0(cmdArgv.imgDir, cmdArgv.keyDir, &klHeader, &klBlockHeader);
    } else {
        PrintUsage();
        return HI_RET_FAIL;
    }

    /* 计算kernel.enc的sign值 */
    if (CalcKernelEncSign(secTmp, cmdArgv.keyDir)) {
        return HI_RET_FAIL;
    }

    if (OutputKlBlockHeader(secTmp, &klBlockHeader)) {
        return HI_RET_FAIL;
    }

    /* 生成最终文件 */
    snprintf(cmdStr, HI_CMD_LEN,
             "cat %s/klblock_header %s/kernel_S.images > %s/kernelS.images", secTmp, secTmp, cmdArgv.imgDir);
    puts(cmdStr);
    system(cmdStr);

    puts(">> os_enc_tee succ\n");
    return HI_RET_SUCC;
}