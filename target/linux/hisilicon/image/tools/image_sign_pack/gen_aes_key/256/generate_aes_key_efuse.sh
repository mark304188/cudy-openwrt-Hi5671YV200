#!/bin/bash
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: generate_aes_key_efuse.sh
# Author: HSAN
# Create: 2024-01-23

hexdump -v -e '"" 1/1 "0x%x ""\n"' $1 > $2
cat $2 | xargs > $3
echo "#!/bin/sh" > $4
echo "insmod ./lib/modules/5.10.0/gpio-generic.ko" >> $4
echo "insmod ./lib/modules/5.10.0/gpio-dwapb.ko" >> $4
echo "insmod ./lib/hisilicon/ko/hi_efuse.ko" >> $4
echo "cd /sys/devices/platform/efuse/efuse:logic_key" >> $4
while read line
do
	echo "echo" $line "> msk" >> $4
done < $3
echo "cat msk" >> $4