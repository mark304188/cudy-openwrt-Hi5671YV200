#!/usr/bin/env python
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: convert to utf8

import sys
import binascii
with open(sys.argv[1], "r") as fd:
  lines = fd.readlines()

func = lambda e:binascii.a2b_hex(e)
for l in lines:
  colon_index = 0
  try:
    colon_index = l.index(':')
    l = l[colon_index+1:]
  except:
    colon_index = 0
  elems = l.strip().split()
  for e in elems:
    hex = func(e)
    #print hex,
    sys.stdout.write(hex)
