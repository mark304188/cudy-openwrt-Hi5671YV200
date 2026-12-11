/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2018-2019. All rights reserved.
 * Description: 加密
 * Author: z00523165
 * Create: 2019-08-21
 * History: 2019-08-27 zhengxinxin z00523165 用户态代码检视
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>  

#define HI_PATH_LEN     256
#define HI_CMD_LEN      1024
#define HI_KEYFILE_SIZE 64
#define HI_OSNVCNT_SIZE 7
#define HI_LINE_BUF     128
#define HI_ROUNDUP(addr, align) (((addr) + (align) - 1) & (~((align) - 1)))

struct HiKlheaders {
    unsigned int klPreamble;
    unsigned int klHeadLen;
    unsigned int bl31Offset;
    unsigned int bl31Size;
    unsigned int secOsOffset;
    unsigned int secOsSize;
    unsigned int osOffset;
    unsigned int osSize;
    unsigned int randKeyOffset;
    unsigned int keyOffset;
    unsigned int osSignOffset;
    unsigned int osnvCounter[HI_OSNVCNT_SIZE];
    unsigned int resv[1];
};

int PrintUsage(void)
{
    printf("usage:\r\n");
    printf("\t-imgdir   [image dir    ]\r\n");
    printf("\t-en_level [encrypt level]\r\n");
    printf("\t-sec_key  [sec_cfg dir  ]\r\n");
    return 0;
}

unsigned int GetFileSize(const char *path)
{
    unsigned int fileSize = -1;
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
        return 0;
    }

    file = fopen("roundup_rem", "w+");
    if (file == NULL) {
        printf("error! open file fail: %s\r\n", path);
        return -1;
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

    return 0;
}

void ParaReadOsCfg(char *line, struct HiKlheaders *header)
{
    char *pos = NULL;
    int offset = 0;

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

int ReadOsCfg(struct HiKlheaders *header, char *cfg)
{
    FILE *cfgFile = NULL;
    char line[HI_LINE_BUF] = {0};

    printf("open cfg file\r\n");
    cfgFile = fopen(cfg, "r");
    if (cfgFile == NULL) {
        printf("error! open file fail :%s\r\n", cfg);
        exit (-1);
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
    return 0;
}

int ReadKeyStr(const char *filePath, char *key, unsigned int len)
{
    FILE *keyFile = NULL;
    unsigned char buff[HI_KEYFILE_SIZE] = {0};
    unsigned int loop = 0;

    (void)len;
    if (HI_KEYFILE_SIZE != GetFileSize(filePath)) {
        printf("key file size is not %d bytes size=%d\r\n", HI_KEYFILE_SIZE, GetFileSize(filePath));
        return -1;
    }

    keyFile = fopen(filePath, "ro");
    if (keyFile == NULL) {
        printf("open file fail:%s\r\n", filePath);
        return -1;
    }

    fread(buff, 1, HI_KEYFILE_SIZE, keyFile);
    fclose(keyFile);

    for (loop = 0; loop < HI_KEYFILE_SIZE; loop++) {
        snprintf(&key[loop * 2], 3, "%02x", buff[loop]);
    }

    return 0;
}

int WriteKlHeader(const char *filePath, struct HiKlheaders *klHeader)
{
    FILE *file = NULL;

    file = fopen(filePath, "w+");
    if (file == NULL) {
        printf("open file fail:%s\r\n", filePath);
        return -1;
    }

    fwrite(klHeader, 1, sizeof(struct HiKlheaders), file);
    fclose(file);

    return 0;
}

void EncLevel2(const char *imgDir, const char *keyDir, struct HiKlheaders *klHeader)
{
    char filePath[HI_PATH_LEN] = {0};
    char keyStr[HI_KEYFILE_SIZE * 2 + 1] = {0};
    char cmdStr[HI_CMD_LEN] = {0};

    /* 对kernel的镜像加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt/randkey", keyDir);
    ReadKeyStr(filePath, keyStr, sizeof(keyStr));
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-xts -K %s -iv 0 -in %s/sec_tmp/kernel.images -nopad -out %s/sec_tmp/kernel_S.images",
             keyStr, imgDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/kernel_S.images", imgDir);
    klHeader->osSize = GetFileSize(filePath);
    klHeader->keyOffset = klHeader->osOffset + klHeader->osSize;
    klHeader->randKeyOffset = klHeader->keyOffset;  

    /* 对randkey进行加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt/msk", keyDir);
    ReadKeyStr(filePath, keyStr, sizeof(keyStr));
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-xts -K %s -iv 0 -in %s/encrypt/randkey -nopad -out %s/sec_tmp/randkeyS",
             keyStr, keyDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/randkeyS", imgDir);
    klHeader->osSignOffset = klHeader->randKeyOffset + GetFileSize(filePath);

    /* klheader写入临时文件 */    
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/klheader", imgDir);
    WriteKlHeader(filePath, klHeader);

    /* 将klheader + 加密kernel +加密key打包成一个文件 */
    snprintf(cmdStr, HI_CMD_LEN,
             "cat %s/sec_tmp/klheader %s/sec_tmp/kernel_S.images  %s/sec_tmp/randkeyS  > %s/sec_tmp/kernel.enc",
             imgDir, imgDir, imgDir, imgDir);
    system(cmdStr);

    snprintf(cmdStr, HI_CMD_LEN, "rm -rf %s/sec_tmp/klheader %s/sec_tmp/randkeyS %s/sec_tmp/kernel_S.images",
             imgDir, imgDir, imgDir);
}

void EncLevel3(const char *imgDir, const char *keyDir, struct HiKlheaders *klHeader)
{
    char filePath[HI_PATH_LEN] = {0};
    char keyStr[HI_KEYFILE_SIZE * 2 + 1] = {0};
    char cmdStr[HI_CMD_LEN] = {0};

    /* 对kernel的镜像加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt/KEY", keyDir);
    ReadKeyStr(filePath, keyStr, sizeof(keyStr));
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-xts -K %s -iv 0 -in %s/sec_tmp/kernel.images -nopad -out %s/sec_tmp/kernel_S.images",
             keyStr, imgDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/kernel_S.images", imgDir);
    klHeader->osSize = GetFileSize(filePath);
    klHeader->keyOffset = klHeader->osOffset + klHeader->osSize;

    /* 对KEY加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt/randkey", keyDir);
    ReadKeyStr(filePath, keyStr, sizeof(keyStr));
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-xts -K %s -iv 0 -in %s/encrypt/KEY -nopad -out %s/sec_tmp/KEYS",
             keyStr, keyDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/KEYS", imgDir);
    klHeader->randKeyOffset = klHeader->keyOffset + GetFileSize(filePath);

    /* 对randkey进行加密 */
    snprintf(filePath, HI_PATH_LEN, "%s/encrypt/msk", keyDir);
    ReadKeyStr(filePath, keyStr, sizeof(keyStr));
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl enc -e -aes-256-xts -K %s -iv 0 -in %s/encrypt/randkey -nopad -out %s/sec_tmp/randkeyS",
             keyStr, keyDir, imgDir);
    printf("%s\r\n", cmdStr);
    system(cmdStr);
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/randkeyS", imgDir);
    klHeader->osSignOffset = klHeader->randKeyOffset + GetFileSize(filePath);

    /* klheader写入临时文件 */    
    snprintf(filePath, HI_PATH_LEN, "%s/sec_tmp/klheader", imgDir);
    WriteKlHeader(filePath, klHeader);

    /* 将klheader + 加密kernel +加密key + 加密randkey 打包成一个文件 */
    snprintf(cmdStr, HI_CMD_LEN,
             "cat %s/sec_tmp/klheader %s/sec_tmp/kernel_S.images %s/sec_tmp/KEYS %s/sec_tmp/randkeyS  "
             "> %s/sec_tmp/kernel.enc", imgDir, imgDir, imgDir, imgDir, imgDir);
    system(cmdStr);

    snprintf(cmdStr, HI_CMD_LEN,
             "rm -rf %s/sec_tmp/klheader %s/sec_tmp/randkeyS %s/sec_tmp/kernel_S.images %s/sec_tmp/KEYS",
             imgDir, imgDir, imgDir, imgDir);
}

int main(int argc, char *argv[])
{
    char secTmp[HI_PATH_LEN] = {0};
    char subDir[HI_PATH_LEN + 32] = {0};
    char cmdStr[HI_CMD_LEN] = {0};
    char *imgDir = NULL;
    char *encLevel = NULL;
    char *keyDir = NULL;
    int cnt = 1;
    struct HiKlheaders klHeader;

    if (argc < 5) {
        PrintUsage();
        return -1;
    }

    while (cnt < argc) {
        if (!strcmp(argv[cnt], "-imgdir")) {
            imgDir = argv[cnt + 1];
        } else if (!strcmp(argv[cnt], "-en_level")) {
            encLevel = argv[cnt + 1];
        } else if (!strcmp(argv[cnt], "-sec_key")) {
            keyDir = argv[cnt + 1];
        } else {
            PrintUsage();
            return -1;
        }
        cnt += 2;
    }

    if (!(imgDir && encLevel)) {
        PrintUsage();
        return -1;
    }

    memset(&klHeader, 0, sizeof(klHeader));
    snprintf(subDir, HI_PATH_LEN, "%s/hi_klheader.cfg", keyDir);
    ReadOsCfg(&klHeader, subDir);

    klHeader.klHeadLen = sizeof(klHeader);
    klHeader.bl31Offset = sizeof(klHeader);
    klHeader.secOsOffset = klHeader.bl31Offset;
    klHeader.osOffset = klHeader.secOsOffset;

    snprintf(secTmp, HI_PATH_LEN, "%s", imgDir);
    
    /* 将kernel镜像按加密块大小补齐 */
    snprintf(subDir, sizeof(subDir), "%s/sec_tmp/kernel.images", imgDir);
    RoundupFile(subDir, HI_KEYFILE_SIZE, 1);

     /* 计算kernel.images的hash值 */
    snprintf(cmdStr, HI_CMD_LEN, "openssl dgst -binary -out %s/sec_tmp/images.hash -sha256 %s/sec_tmp/kernel.images", secTmp, imgDir);
    system(cmdStr);
    
    /* 加密镜像文件 */
    if (!strcmp(encLevel, "2")) {
        EncLevel2(imgDir, keyDir, &klHeader);
    } else if (!strcmp(encLevel, "3")) {
        EncLevel3(imgDir, keyDir, &klHeader);
    }

    /* 对镜像文件计算hash */
    snprintf(cmdStr, HI_CMD_LEN, "openssl dgst -binary -out %s/sec_tmp/kernel.hash -sha256 %s/sec_tmp/kernel.enc", secTmp, secTmp);
    puts(cmdStr);
    system(cmdStr);

    /* hash值为32字节，填充0补齐至签名秘钥的长度2048bit */
    snprintf(subDir, sizeof(subDir), "%s/sec_tmp/kernel.hash", secTmp);
    RoundupFile(subDir, 256, 0);

    /* 对hash签名 */
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl rsautl -sign -inkey %s/sign/os/pri.pem -in %s/sec_tmp/kernel.hash -raw -out %s/sec_tmp/kernel.sign",
             keyDir, secTmp, secTmp);
    puts(cmdStr);
    system(cmdStr);

    /* 生成最终文件 */
    snprintf(cmdStr, HI_CMD_LEN, "cat %s/sec_tmp/kernel.enc %s/sec_tmp/kernel.sign %s/sec_tmp/images.hash > %s/sec_tmp/kernelS.images",
             secTmp, secTmp, secTmp, imgDir);
    puts(cmdStr);
    system(cmdStr);

    return 0;
}