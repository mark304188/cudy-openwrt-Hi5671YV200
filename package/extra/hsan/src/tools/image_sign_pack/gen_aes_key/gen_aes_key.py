#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: gen_aes_key.py
# Author: HSAN
# Create: 2024-01-23

import sys
from Crypto import Random
from zlib import crc32
from tools import to_bytes

def gen_aes_key(key_len, out_path):
    key = Random.get_random_bytes(key_len)

    key_file = out_path + "/aes_key_" + str(key_len * 8) + ".txt"

    key_hex_file = out_path + "/aes_key_hex_" + str(key_len * 8) + ".txt"

    key_crc_file = out_path + "/aes_key_crc_" + str(key_len * 8) + ".txt"

    hex_str_big = ""
    hex_str_small = ""

    rever_key = key[::-1]
    print(key)
    print(rever_key)
    for data in key:
        print(str(hex(data)))
        tmp = str(hex(data))[2:].zfill(2).upper()
        hex_str_big += tmp
        hex_str_small = tmp + hex_str_small

    print("#####")
    for data in rever_key:
        print(str(hex(data)))

    print(hex_str_big)
    print(hex_str_small)
    print(len(hex_str_big))

    with open(key_file, "wb") as wf, open(key_hex_file, "w") as wf2:
        wf.write(key)
        wf2.write(hex_str_big)
        wf2.write("\n\n")
        wf2.write(hex_str_small)

    with open(key_crc_file, "w") as wf:
        crc_value = str(hex(crc32(rever_key)))[2:]
        if len(crc_value) % 2 == 1:
            crc_len = len(crc_value) + 1
        else:
            crc_len = len(crc_value)

        crc_value = crc_value.zfill(crc_len).upper()
        print(crc_value)
        wf.write(crc_value)

def main():
    key_len = int(sys.argv[1]) // 8
    out_path = sys.argv[2]
    gen_aes_key(key_len, out_path)

if __name__ == '__main__':
    main()
