#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: read_sm2_key.py
# Author: HSAN
# Create: 2024-01-23

import sys
import struct

key_path = sys.argv[1]

with open(key_path, "r") as rf, open(key_path+"_raw", "wb+") as wf:
    raw_key = rf.read().rstrip("\n")

    str_pubkey = raw_key[0:64]
    str_prikey = raw_key[64:]

    pubkey = b''
    for i in range(0, len(str_pubkey), 2):
        data = struct.pack("B", int(str_pubkey[i:i+2], 16))
        pubkey += data

    prikey = b''
    for i in range(0, len(str_prikey), 2):
        data = struct.pack("B", int(str_prikey[i:i+2], 16))
        prikey += data

    wf.write(pubkey)
    wf.write(prikey)
