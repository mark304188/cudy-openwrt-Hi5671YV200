/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2018-2019. All rights reserved.
 * Description: randkey生成
 * Author: z00523165
 * Create: 2019-08-21
 * History: 2019-08-27 zhengxinxin z00523165 用户态代码检视
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define HI_PATH_LEN     256
#define HI_CMD_LEN      1024

int PrintUsage(void)
{
    printf("usage:\r\n");
    printf("\t-imgdir  [image dir]\r\n");
    return 0;
}

int main(int argc, char *argv[])
{
    char *imgDir = NULL;
    char acCmd[HI_CMD_LEN] = {0};
    int cnt = 1;

    if (argc < 3) {
        PrintUsage();
        return -1;
    }

    while (cnt < argc) {
        if (!strcmp(argv[cnt], "-imgdir")) {
            imgDir = argv[cnt + 1];
        } else {
            PrintUsage();
            return -1;
        }
        cnt += 2;
    }

    if (imgDir == NULL) {
        PrintUsage();
        return -1;
    }

    snprintf(acCmd, HI_CMD_LEN, "mkdir -p %s/sec_tmp", imgDir);
    puts(acCmd);
    system(acCmd);

    snprintf(acCmd, HI_CMD_LEN, "openssl rand -out %s/sec_tmp/KEY 32", imgDir);
    puts(acCmd);
    system(acCmd);

    snprintf(acCmd, HI_CMD_LEN, "openssl rand -out %s/sec_tmp/randkey 32", imgDir);
    puts(acCmd);
    system(acCmd);

    snprintf(acCmd, HI_CMD_LEN, "openssl rand -out %s/sec_tmp/msk 32", imgDir);
    puts(acCmd);
    system(acCmd);
    return 0;
}