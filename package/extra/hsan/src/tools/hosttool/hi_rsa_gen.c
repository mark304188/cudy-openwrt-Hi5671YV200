/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2018-2019. All rights reserved.
 * Description: rsa 密钥对生成
 * Author: z00523165
 * Create: 2019-08-21
 * History: 2019-08-27 zhengxinxin z00523165 用户态代码检视
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define HI_CMD_LEN          1024
#define HI_PATH_LEN         256
#define HI_LINE_BUF_LEN     256
#define HI_FILE_BUF_LEN     (1024 * 2)
#define IS_DATA_VALID(c)    ((((c) >='0')&&((c) <= '9'))||(((c) >= 'a')&&((c) <= 'f')))

int PrintUsage(void)
{
    printf("usage:\r\n");
    printf("\t-bit     [encrypt bit]\r\n");
    printf("\t-dir     [dir path   ]\r\n");
    return 0;
}

/* 生成公钥(e,n) */
int GenPubbin(FILE *keyData, FILE *pubBin, int len)
{
    long start = 0;
    long end = 0;
    char acLine[HI_LINE_BUF_LEN] = {0};
    char acFile[HI_FILE_BUF_LEN] = {0};
    char *data = NULL;
    int cnt;
    int pos;
    char byte[2] = {0};
    long value = 0;

    data = (char*)malloc(len);
    if (data == NULL) {
        printf("error! malloc fail.\r\n");
        return -1;
    }
    memset(data, 0, len);

    data[len - 1] = 0x1;
    data[len - 3] = 0x1;
    fwrite(data, 1, len, pubBin);

    /* 查找开始标签 */
    while (!feof(keyData)) {
        memset(acLine, 0, HI_LINE_BUF_LEN);
        
        fgets(acLine, HI_LINE_BUF_LEN, keyData);

        /* 匹配标签 */
        if (strstr(acLine, "modulus")) {
            start = ftell(keyData) - strlen(acLine);
            break;
        }
    }
    if (feof(keyData)) {
        printf("start tag not find [modulus]\r\n");
        free(data);
        return -1;
    }

    /* 逐行解析 */
    while (!feof(keyData)) {
        memset(acLine, 0, HI_LINE_BUF_LEN);
        
        fgets(acLine, HI_LINE_BUF_LEN, keyData);

        /* 匹配标签 */
        if (strstr(acLine, "publicExponent")) {
            end = ftell(keyData) - strlen(acLine);
            break;
        }
    }
    
    if (feof(keyData)) {
        printf("end tag not find [publicExponent]\r\n");
        free(data);
        return -1;
    }

    if ((end - start) > HI_FILE_BUF_LEN) {
        printf("error! keydata size too large\r\n");
        free(data);
        return -1;
    }
    fseek(keyData, start, SEEK_SET);
    fread(acFile, 1, end - start, keyData);

    /* 写入n */
    memset(data, 0, len);
    pos = end - start - 1;
    cnt = len - 1;
    while (pos > 0) {
        if (cnt < 0) {
            break;
        }
        
        if (acFile[pos] == 'x') {
            break;
        }

        if (IS_DATA_VALID(acFile[pos])) {
            byte[1] = acFile[pos];
            byte[0] = acFile[pos - 1];
            value = strtol(byte, NULL, 16);
            data[cnt] = value;
            pos -= 2;
            cnt--;
            continue;
        }

        pos--;
        continue;
    }

    fwrite(data, 1, len, pubBin);
    free(data);
    return 0;
}

int GenKeys(const char *keyDir, int encBit)
{
    FILE *keyData = NULL;
    FILE *pubBin  = NULL;
    char acCmd[HI_CMD_LEN] = {0};
    char acPath[HI_PATH_LEN] = {0};

    /* 创建生成秘钥目录 */
    snprintf(acCmd, HI_CMD_LEN, "rm -rf %s;mkdir -p %s", keyDir, keyDir);
    system(acCmd);

    /* 生成私钥 */
    snprintf(acCmd, HI_CMD_LEN, "openssl genrsa -f4 -out  %s/pri.pem %d", keyDir, encBit);
    system(acCmd);

    /* 生成key值 */
    snprintf(acCmd, HI_CMD_LEN, "openssl rsa -text -in %s/pri.pem -out %s/keydata", keyDir, keyDir);
    system(acCmd);

    /* 生成公钥(pem格式) */
    snprintf(acCmd, HI_CMD_LEN, "openssl rsa -pubout -in %s/pri.pem -out %s/pub.pem", keyDir, keyDir);
    system(acCmd);

    /* 生成公钥(e,n) */
    snprintf(acPath, HI_PATH_LEN, "%s/keydata", keyDir);
    keyData = fopen(acPath, "r");
    if (keyData == NULL) {
        printf("error! fail to open file:%s\r\n", acPath);
        return -1;
    }
    snprintf(acPath, HI_PATH_LEN, "%s/pub.bin", keyDir);
    pubBin = fopen(acPath, "wb+");
    if (pubBin == NULL) {
        fclose(keyData);
        printf("error! fail to open file:%s\r\n", acPath);
        return -1;
    }
    GenPubbin(keyData, pubBin, (encBit>>3));
    fclose(pubBin);
    fclose(keyData);

    return 0;
}

int GenAllPubbin(const char *keyDir)
{
    char acCmd[HI_CMD_LEN] = {0};
    
    snprintf(acCmd, HI_CMD_LEN, "cat %s/1/pub.bin %s/2/pub.bin %s/3/pub.bin %s/4/pub.bin > %s/puball.bin", 
             keyDir, keyDir, keyDir, keyDir, keyDir);
    system(acCmd);
    return 0;
}

int GenPubbinHash(const char *keyDir)
{
    char acCmd[HI_CMD_LEN] = {0};

    snprintf(acCmd, HI_CMD_LEN, "openssl dgst -binary -out %s/pubk.ha -sha256 %s/puball.bin", keyDir, keyDir);
    system(acCmd);
    return 0;
}

int main(int argc, char *argv[])
{
    int  encBit = 2048;
    int  cnt = 1;
    char acDir[HI_PATH_LEN] = "key";
    char acSubdir[HI_PATH_LEN + 32] = {0};

    if (argc < 3) {
        PrintUsage();
        return -1;
    }
        
    /* 分析参数 */
    while (cnt < argc) {
        if (!strcmp(argv[cnt], "-bit")) {
            encBit = strtoul(argv[cnt + 1], NULL, 10);
        } else if (!strcmp(argv[cnt], "-dir")) {
            snprintf(acDir, HI_PATH_LEN, "%s", argv[cnt + 1]);
        } else {
            printf("error! invalid para %s\r\n", argv[cnt]);
            PrintUsage();
            return -1;
        }
        cnt += 2;
    }

    /* 校验加密bit */
    switch (encBit) {
        case 32:
        case 64:
        case 128:
        case 256:
        case 512:
        case 1024:
        case 2048:
        case 4096:
            break;
        default:
            printf("encrypt bit not support.[select 256,521,1024,2048,4096]\r\n");
            return -1;
    }

    for (cnt = 1; cnt <= 4; cnt++) {
        snprintf(acSubdir, sizeof(acSubdir), "%s/%d", acDir, cnt);
        GenKeys(acSubdir, encBit);
    }
    snprintf(acSubdir, sizeof(acSubdir), "%s/os", acDir);
    GenKeys(acSubdir, encBit);

    snprintf(acSubdir, sizeof(acSubdir), "%s/root", acDir);
    GenKeys(acSubdir, encBit);

    /* 生成4个pubk的数据文件 */
    GenAllPubbin(acDir);

    /* 生成4个pubk的数据文件的hash文件 */
    GenPubbinHash(acDir);

    return 0;
}