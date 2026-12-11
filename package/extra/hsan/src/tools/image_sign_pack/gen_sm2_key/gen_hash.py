#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: gen_hash.py
# Author: HSAN
# Create: 2024-01-23

from Crypto.Hash import SHA256
import sys

input_file = sys.argv[1]

with open(input_file, "r") as rf:
    data = rf.read()
    print(data)
    h = SHA256.new()
    h.update(data)

    print(h.hexdigest())
