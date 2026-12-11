#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright Huawei Technologies Co., Ltd. 2010-2018. All rights reserved.
# q00282893

import os
import sys
import struct
import binascii

if __name__ == "__main__":
    srcfname      = sys.argv[1]
    dstfname      = sys.argv[2]
    allowzeropad  = '1'
    align         = '4'

    unpack_fmt = {'4': '<L', '8': '<Q'}  #unpack format  Q: 8字节大小 L: 4字节大小
    hex_fmt = {'4': '{:0>8}', '8': '{:0>16}'} #format格式转换  {:0>8}: 数字补零(填充左边, 宽度为8)
                                                              #{:0>16}: 数字补零(填充左边, 宽度为16)

    with open(srcfname, "rb") as binfile, open(dstfname, "wb") as hexfile:
        while True:
            bindata = binfile.read(int(align))
            if not bindata:
                break
            modnum = len(bindata) % int(align)
            if modnum != 0 and allowzeropad == '1':
                barry = bytearray(int(align) - modnum)
                bindata += bytes(barry)
            longdata, = struct.unpack(unpack_fmt[align], bindata)
            hexstr = '{:x}'.format(longdata)  # dec to hex number str
            hexstr = '%s\r\n' % (hex_fmt[align].format(hexstr).upper())
            hexfile.write(bytes(hexstr, 'utf-8'))
