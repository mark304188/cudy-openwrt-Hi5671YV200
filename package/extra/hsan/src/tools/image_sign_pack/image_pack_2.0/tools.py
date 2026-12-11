#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: tools.py
# Author: HSAN
# Create: 2024-01-23

import hashlib
import struct
import binascii

def cal_bin_hash(buf):
    sha256_hash = hashlib.sha256()
    sha256_hash.update(buf)
    return sha256_hash.digest()


def cal_image_hash(f):
    sha256_hash = hashlib.sha256()
    for byte_block in iter(lambda: f.read(4096), b""):
        sha256_hash.update(byte_block)
    f.seek(0)
    return sha256_hash.digest()


def to_bytes(n, length, endianess='big'):
    h = '%x' % n
    s = ('0' * (len(h) % 2) + h).zfill(length * 2).decode('hex')
    return s if endianess == 'big' else s[::-1]


def get_filelen(f):
    f.seek(0, 2)
    length = f.tell()
    f.seek(0)
    return length

def add_data_list(data_list, data):
    data_len = len(data)

    for begin in range(0, data_len):
        raw_data, = struct.unpack("B", data[begin:begin+1])
        data_list.append(raw_data)

def sm3_cal(buf):
    buf_data_list = []
    add_data_list(buf_data_list, buf)

    #print(buf_data_list)
    from gmssl import sm3
    sm3_hash = sm3.sm3_hash(buf_data_list)
    #print(sm3_hash)
    hex_sm3_hash = [0] * 32
    for i in range(0, len(sm3_hash), 2):
        hex_sm3_hash[i//2] = int(sm3_hash[i:i+2], 16)

    print("sm3 hash = {}".format(hex_sm3_hash))
    raw_hex_sm3_hash = struct.pack("32B", *hex_sm3_hash)
    return raw_hex_sm3_hash

def cal_image_sm3(f):
    data = f.read()
    f.seek(0)
    return sm3_cal(data)
