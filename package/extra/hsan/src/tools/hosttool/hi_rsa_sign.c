/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2018-2019. All rights reserved.
 * Description: 密钥签名
 * Author: z00523165
 * Create: 2019-08-21
 * History: 2019-08-27 zhengxinxin z00523165 用户态代码检视
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

#define HI_PRINTF      printf
#define HI_PUBK_LEN    512
#define HI_ROUNDUP(n, align)   (((n) + (align) - 1) & (~((align) - 1))) 
#define HI_LINE_BUF    128
#define HI_CMD_LEN     1024
#define HI_FILE_PATH   256
#define HI_SHA256_HASH_LEN 32

struct HiBlHeader g_hiBlHeader;
unsigned int g_pageSize = 2048;

struct HiBlHeader {
    unsigned int blPreamble;
    int  blHeadLen;
    int  hiBootSCOffset;
    int  hiBootOffset;
    int  blSignOffset;
    int  osPubkOffset;
    char pubKAlg[4];
    int  pubKLen;
    int  revokedKeyMask;
    int  bl31EncEnable;
    int  lnxOsEncEnable;
    int  decryptKeyMode;
    int  decryptAlg;
    int  blnvCounter;
};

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

int PrintUsage(void)
{
    HI_PRINTF("usage:\r\n");
    HI_PRINTF("\t-sec_arg   [sec.cfg path    ]\r\n");
    HI_PRINTF("\t-imgdir    [hi_boot.sc path ]\r\n");
    HI_PRINTF("\t-keydir    [key dir         ]\r\n");
    return 0;
}

void ParseHibootParam(char *line, struct HiBlHeader *header)
{
    char *pos = NULL;
    
    pos = strstr(line, "BLPreamble");
    if (pos) {
        pos += strlen("BLPreamble=");
        header->blPreamble = strtoul(pos, NULL, 16);
    }

    pos = strstr(line, "PubKAlg");
    if (pos) {
        pos += strlen("PubKAlg=");
        strncpy(header->pubKAlg, pos, 3);
    }

    pos = strstr(line, "PubKLen");
    if (pos) {
        pos += strlen("PubKLen=");
        header->pubKLen = strtoul(pos, NULL, 10);
    }

    pos = strstr(line, "RevokedKeyMask");
    if (pos) {
        pos += strlen("RevokedKeyMask=");
        header->revokedKeyMask = strtoul(pos, NULL, 16);
    }

    pos = strstr(line, "BLNVCounter");
    if (pos) {
        pos += strlen("BLNVCounter=");
        header->blnvCounter = strtoul(pos, NULL, 16);
    }
}

void ParseOsEncParam(char *line, struct HiBlHeader *header)
{
    char *pos = NULL;
    
    pos = strstr(line, "BL31EncEnable");
    if (pos) {
        pos += strlen("BL31EncEnable=");
        header->bl31EncEnable = strtoul(pos, NULL, 10);
    }
    
    pos = strstr(line, "LnxOSEncEnable");
    if (pos) {
        pos += strlen("LnxOSEncEnable=");
        header->lnxOsEncEnable = strtoul(pos, NULL, 10);
    }
    
    pos = strstr(line, "DecryptKeyMode");
    if (pos) {
        pos += strlen("DecryptKeyMode=");
        header->decryptKeyMode = strtoul(pos, NULL, 10);
    }
    
    pos = strstr(line, "DecryptAlg");
    if (pos) {
        pos += strlen("DecryptAlg=");
        header->decryptAlg = strtoul(pos, NULL, 10);
    }
}

int ReadBootcfg(struct HiBlHeader *header, const char *cfg, unsigned int *pageSize)
{
    FILE *headerCfgFile = NULL;
    char *pos = NULL;
    char line[HI_LINE_BUF] = {0};
    
    headerCfgFile = fopen(cfg, "r");
    if (headerCfgFile == NULL) {
        HI_PRINTF("error! open file fail :%s\r\n", cfg);
        exit (-1);
    }

    while (!feof(headerCfgFile)) {
        memset(line, 0, HI_LINE_BUF);
        fgets(line, HI_LINE_BUF, headerCfgFile);

        if (strchr(line, '#')) {
            continue;
        }

        ParseHibootParam(line, header);
        ParseOsEncParam(line, header);

        pos = strstr(line, "pagesize");
        if (pos) {
            pos += strlen("pagesize=");
            *pageSize = strtoul(pos, NULL, 10);
        }
    }

    fclose(headerCfgFile);
    return 0;
}

int WriteBlheader(struct HiBlHeader *header, unsigned int pageSize, const char *pubk, const char *out)
{
    FILE *fOut = NULL;
    unsigned int size = HI_ROUNDUP(sizeof(struct HiBlHeader) + HI_PUBK_LEN * 4, pageSize);
    unsigned int remain = size - (sizeof(struct HiBlHeader) + HI_PUBK_LEN * 4); 
    char cmdStr[HI_CMD_LEN] = {0};
    
    fOut = fopen(out, "w+");
    if (fOut == NULL) {
        HI_PRINTF("error! fail to open file :%s\r\n", out);
        return -1;
    }

    fwrite(header, sizeof(struct HiBlHeader), 1, fOut);
    fclose(fOut);

    snprintf(cmdStr, HI_CMD_LEN, "cat %s >> %s", pubk, out);
    system(cmdStr);

    /* 按flash pageSize对齐 */
    fOut = fopen(out, "a+");
    if (fOut == NULL) {
        HI_PRINTF("error! fail to open file :%s\r\n", out);
        return -1;
    }
    fseek(fOut, 0, SEEK_END);
    while (remain--) {
        fputc(0, fOut);
    }
    fclose(fOut);
    return 0;
}

int WriteBoot(const char *imgDir)
{
    char cmdStr[HI_CMD_LEN] = {0};

    snprintf(cmdStr, HI_CMD_LEN, "cat %s/hi_boot.bin >> %s/hi_bootS.bin", imgDir, imgDir);
    system(cmdStr);
    return 0;
}

int WriteOspubk(const char *imgDir, const char *keyDir)
{
    char cmdStr[HI_CMD_LEN] = {0};

    snprintf(cmdStr, HI_CMD_LEN, "cat %s/os/pub.bin >> %s/hi_bootS.bin", keyDir, imgDir);
    system(cmdStr);
    return 0;
}

int WriteSign(struct HiBlHeader *header, const char *keyDir, const char *imgDir, const char *out)
{
    char cmdStr[HI_CMD_LEN] = {0};
    char subDir[HI_FILE_PATH] = {0};
    unsigned int id = 0;
    unsigned int cnt;
    FILE *file = NULL;
    
    /* 计算有效签名秘钥 */
    while (id < 4) {
        if (!((header->revokedKeyMask >> id) & 0x1)) {
            break;
        }
        id++;
    }

    /* 计算hash值 */
    snprintf(cmdStr, HI_CMD_LEN, "openssl dgst -binary -out %s/data.hash -sha256 %s", imgDir, out);
    system(cmdStr);

    /* hash值为32字节(256bit)，填充0补齐至签名秘钥的长度 */
    snprintf(subDir, HI_FILE_PATH, "%s/padding.hash", imgDir);
    file = fopen(subDir, "w+");
    if (file == NULL) {
        HI_PRINTF("error! open file fail: padding.hash\r\n");
        return -1;
    }

    cnt = (header->pubKLen >> 1) - HI_SHA256_HASH_LEN;
    while (cnt--) {
        fputc(0, file);
    }
    fclose(file);
    snprintf(cmdStr, HI_CMD_LEN, "cat %s/data.hash >> %s/padding.hash", imgDir, imgDir);
    system(cmdStr);
    
    /* 对hash值进行签名 */
    snprintf(cmdStr, HI_CMD_LEN,
             "openssl rsautl -sign -inkey %s/%d/pri.pem -in %s/padding.hash -raw -out %s/hash.sign",
             keyDir, id + 1, imgDir, imgDir);
    system(cmdStr);

    /* 将签名写入hiboot镜像 */
    snprintf(cmdStr, HI_CMD_LEN, "cat %s/hash.sign >> %s", imgDir, out);
    system(cmdStr);

    return 0;
}

int main(int argc, char *argv[])
{
    char *bootCfg = NULL;
    char *keyDir = NULL;
    char *imgDir = NULL;
    int cnt = 1;
    char pubk[HI_FILE_PATH] = {0};
    char subDir[HI_FILE_PATH] = {0};

    if (argc < 3) {
        PrintUsage();
        return -1;
    }

    /* 解析参数 */
    while (cnt < argc) {
        if (!strcmp(argv[cnt], "-sec_arg")) {
            bootCfg = argv[cnt + 1];
        } else if (!strcmp(argv[cnt], "-imgdir")) {
            imgDir = argv[cnt + 1];
        }
        else if (!strcmp(argv[cnt], "-keydir")) {
            keyDir = argv[cnt + 1];
            snprintf(pubk, HI_FILE_PATH, "%s/puball.bin", argv[cnt + 1]);
        } else {
            HI_PRINTF("error! invalid para %s\r\n", argv[cnt]);
            PrintUsage();
            return -1;
        }
        cnt += 2;
    }
    if (!(bootCfg && imgDir && keyDir)) {
        PrintUsage();
        return -1;
    }
    
    /* 读取配置文件，填充BL HEADER数据 */
    memset(&g_hiBlHeader, 0, sizeof(struct HiBlHeader));
    ReadBootcfg(&g_hiBlHeader, bootCfg, &g_pageSize);
    g_hiBlHeader.blHeadLen = HI_ROUNDUP(sizeof(struct HiBlHeader) + HI_PUBK_LEN * 4, g_pageSize);
    g_hiBlHeader.hiBootOffset = g_hiBlHeader.blHeadLen;
    snprintf(subDir, HI_FILE_PATH, "%s/hi_boot.bin", imgDir);
    g_hiBlHeader.osPubkOffset = g_hiBlHeader.hiBootOffset + GetFileSize(subDir);
    snprintf(subDir, HI_FILE_PATH, "%s/os/pub.bin", keyDir);
    g_hiBlHeader.blSignOffset = g_hiBlHeader.osPubkOffset + GetFileSize(subDir);

    /* 将BL header数据写入新的镜像文件 */
    snprintf(subDir, HI_FILE_PATH, "%s/hi_bootS.bin", imgDir);
    WriteBlheader(&g_hiBlHeader, g_pageSize, pubk, subDir);

    /* 将boot的数据写入新的镜像文件 */
    WriteBoot(imgDir);

    /* 将OSPubk的数据写入新的镜像文件 */
    WriteOspubk(imgDir, keyDir);

    /* 将签名数据写入新的镜像文件 */
    snprintf(subDir, HI_FILE_PATH, "%s/hi_bootS.bin", imgDir);
    WriteSign(&g_hiBlHeader, keyDir, imgDir, subDir);

    return 0;
}
