#!/usr/bin/env python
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
    align         = '16'

    unpack_fmt = {'4': '<L', '16': '<QQ'}  #unpack format  Q: 8字节大小 L: 4字节大小
    hex_fmt = {'4': '{:0>8}', '16': '{:0>32}'} #format格式转换  {:0>8}: 数字补零(填充左边, 宽度为8)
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
            longdatah, longdatal = struct.unpack(unpack_fmt[align], bindata)
            #longdata = (longdatah << 64) | longdatal
            longdata = (longdatal << 64) | longdatah
            hexstr = '{:x}'.format(longdata)  # dec to hex number str
            hexstr = '%s\r\n' % (hex_fmt[align].format(hexstr).upper())
            hexfile.write(bytes(hexstr, 'utf-8'))
