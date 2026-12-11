#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: get cfg value
# Author: HSAN
# Create: 2024/05/28
# History:
#

import configparser
import sys

def get_cfg(file_path: str, section: str, key: str) -> str:
    config = configparser.ConfigParser()
    config.read(file_path)
    try:
        return config.get(section, key)
    except configparser.NoOptionError or configparser.NoSectionError as e:
        return ""

if __name__ == "__main__":
    file_path = sys.argv[1]
    section = sys.argv[2]
    key = sys.argv[3]
    print(get_cfg(file_path, section, key), end = "")