/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2018-2019. All rights reserved.
 * Description: 制作多bios启动镜像
 * Author: o00302765
 * Create: Tue 27 Nov 2018 08:36:10 AM CST
 * History: 2019-08-27 zhengxinxin z00523165 用户态代码检视
 */

#include<stdio.h>
#include<stdlib.h>
#include<string.h> 

#define HI_NOOT_MULTI_CNT_MAX         6
#define HI_NOOT_MULTI_IMAGE_SIZE_MAX  (128 * 1024)
#define HI_BOOT_MULTI_OUTPUT_FILEPATH "./hi_boot.bin"
#define HI_BOOT_MULTI_PAD             0x5a

char g_errorValue[128];
char g_mark[HI_NOOT_MULTI_CNT_MAX];

unsigned int HiCheckSum(unsigned int base, const unsigned char *data, unsigned int dataLen)
{
    unsigned int i;
    for (i = 0; i < dataLen; i++) {
    base += data[i];
    }

    return base;
}

int BuffInfd(int cnt, FILE *inFd, char *mark, FILE *outFd, char *errorValue)
{
    int i;
    unsigned int size = 0;
    char buf[128] = {0};
    unsigned int imageLen = 0;
    unsigned int len = HI_NOOT_MULTI_IMAGE_SIZE_MAX - (2 * sizeof(unsigned int));
    unsigned int crc32 = 0;
    unsigned char *pad = NULL;

    for (i = 0; i < cnt; i++) {
        while ((size = fread(buf, sizeof(char), sizeof(buf), inFd)) > 0) {
            imageLen += size;
            len -= size;
    
            crc32 = HiCheckSum(crc32, (unsigned char *)buf, size);
    
            if (mark[i] && (fwrite(buf, sizeof(char), size, outFd) < size)) {
                return -1;
            }
            if ((!mark[i]) && (fwrite(errorValue, sizeof(char), size, outFd) < size)) {
                return -1;
            }
        }
    
        pad = malloc(len);
        if (pad == NULL) {
            return -1;
        }
        memset(pad, HI_BOOT_MULTI_PAD, len);
        if (fwrite((void *)pad, sizeof(char), len, outFd) < len) {
            free(pad);
            return -1;
        }
        free(pad);
    
        if (fwrite((void *)&imageLen, sizeof(char), sizeof(imageLen), outFd) < sizeof(imageLen)) {
            return -1;
        }

        if (fwrite((void *)&crc32, sizeof(char), sizeof(crc32), outFd) < sizeof(crc32)) {
            return -1;
        }
        
        fseek(inFd, 0, SEEK_SET);
        crc32 = 0;
        imageLen = 0;
        len = HI_NOOT_MULTI_IMAGE_SIZE_MAX - (2 * sizeof(unsigned int));
    }
    return 0;
}

int main(int argc, char *argv[])
{
    FILE *inFd = NULL;
    FILE *outFd = NULL;
    char *filePath = NULL;
    char *targetFile = NULL;
    int cnt;
    int i;
    int ret = 0;
    
    if (argc < 4) {
        printf("hiboot multiple image is failed !!\n");
        return -1;
    }

    cnt = argc - 3;
    filePath = argv[1];
    targetFile = argv[2];
    
    for (i = 0; i < cnt; i++) {
        g_mark[i] = atoi(argv[i + 3]); 
        if (g_mark[i] != 0 && g_mark[i] != 1) {
            printf("hiboot multiple image is failed !!\n");
            return -1;
        }
    }
    
    if (cnt > HI_NOOT_MULTI_CNT_MAX || cnt < 1) {
        printf("hiboot multiple image is failed !!\n");
        return -1;
    }

    inFd = fopen(filePath, "r");
    if (inFd == NULL) {
        printf("hiboot multiple image is failed !!\n");
        return -1;
    }
    outFd = fopen(targetFile, "w+");
    if (outFd == NULL) {
        fclose(inFd);
        printf("hiboot multiple image is failed !!\n");
        return -1;
    }

    memset(g_errorValue, 0x12, 128);

    ret = BuffInfd(cnt, inFd, g_mark, outFd, g_errorValue);
    fclose(inFd);
    fclose(outFd);

    if (ret) {
        printf("hiboot multiple image is failed !!\n");
    } else {
        printf("hiboot multiple image is created successfully !!\n");
    }

    return ret;
}