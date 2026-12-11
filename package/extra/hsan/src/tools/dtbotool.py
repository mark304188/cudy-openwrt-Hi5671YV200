#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: dtbtool.py
# Author: HSAN
# Create: 2024-01-23

from __future__ import print_function
import subprocess
import sys
import os

def main():
    dtbo_list = ""

    for i in range(2, sys.argv.__len__()):
        dtbo_list = "".join((dtbo_list, f'{sys.argv[1]}/{sys.argv[i]}.dtbo '))

    object_sh = subprocess.Popen("python3 %s/mkdtboimg.py create %s/dtbo.img %s"
        % (os.path.dirname(os.path.abspath(__file__)), sys.argv[1], dtbo_list),
        shell=True, stdout=subprocess.PIPE, stderr=sys.stdout.fileno())

    object_sh.communicate()
    if object_sh.returncode != 0:
        raise ValueError("dtbo package error")

if __name__ == '__main__':
    main()
