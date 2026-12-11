#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: image_pack.py
# Author: HSAN
# Create: 2024-01-23

import argparse
import textwrap
import binascii
import sys
import os
import shutil

from tools import *

def get_args():
    parser = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter,
                                     description=textwrap.dedent('''
                                     A tool to pack image with new structure'''))
    parser.add_argument('-raw_img', required=True, dest='raw', help='INPUT: The raw image')
    parser.add_argument('-out_img', required=True, dest='out',
                        help='OUTPUT: The processed image. Filename can be same to input image')
    parser.add_argument('--kdf', help="indicate kdf present or not", action="store_true")

    # input for soc
    parser.add_argument('-root', required=False, dest='root', help='INPUT: CA cert, Parse N/E from it')
    parser.add_argument('--root_pem', help='root key whether is pem file', action="store_true")
    parser.add_argument('-cert', required=False, dest='cert', help='INPUT: The soc cert')
    parser.add_argument('-sig', required=False, dest='sig', help='INPUT: The soc signature')
    parser.add_argument('--pss', help="choose the code signature algo", action="store_true")

    # input for bcm
    parser.add_argument('-bcmcert', required=False, dest='bcmcert', help='INPUT: The bcm cert')
    parser.add_argument('-G', help="chose GCM mode", action = "store_true")

    parser.add_argument('-sm', help="choose sm mode", action = "store_true")

    # input for cms
    parser.add_argument('-cms', required=False, dest='cms', help='INPUT: The cms file')
    parser.add_argument('-ini', required=False, dest='ini', help='INPUT: The ini file')
    parser.add_argument('-crl', required=False, dest='crl', help='INPUT: The crl file')

    # 1910_version
    parser.add_argument('-version', required=False, dest='ver', help='INPUT: The version number')

    # flag cmd
    parser.add_argument('--addsoc', help="choose whether add soc", action="store_true")
    parser.add_argument('-S', help="choose whether Onchiprom", action="store_true")

    parser.add_argument('-D', help="choose whether double ", action="store_true")
    parser.add_argument('-B', help="choose whether bcm", action="store_true")
    parser.add_argument('-V', help="choose verifyboot mode", action="store_false")

    parser.add_argument('--addcms', help="choose whether add cms", action="store_true")

    parser.add_argument('--esbc', help="image is esbc", action="store_true")

    parser.add_argument('--rootfs', help="image is rootfs", action="store_true")

    parser.add_argument('--armv8', help="image is armv8", action="store_true")

    # encrypt related
    parser.add_argument('-enc', help="choose whether enc", action="store_true")
    parser.add_argument('-key', required=False, dest='key', help='INPUT: The encrypt key')

    # test
    parser.add_argument('-kmireationcnt', required=True, dest='kmireationcnt', type=int,
                        help='INPUT: the secure cnt')
    parser.add_argument('-DeriveSeed', required=False, dest='DeriveSeed', help='INPUT: The salt')
    parser.add_argument('-key_work', required=False, dest='key_work', help='INPUT: The key_work')
    parser.add_argument('-salt_work', required=False, dest='salt_work', help='INPUT: The salt_work')
    parser.add_argument('-gcm_iv', required=False, dest='gcm_iv', help='INPUT: iv')
    parser.add_argument('-gcm_add', required=False, dest='gcm_add', help='INPUT: add')
    parser.add_argument('-gcm_tag', required=False, dest='gcm_tag', help='INPUT: tag')
    return parser.parse_args()


def main():
    with open(args.raw, "rb") as f:
        if args.sm:
            hash_buf = cal_image_sm3(f)
        else:
            hash_buf = cal_image_hash(f)
        code_len = get_filelen(f)

        code_hash_file = args.out + '.description_hash'
        with open(code_hash_file, 'w+') as hash_f:
            if args.V == False:
                hash_data = f.read(256)
                if args.sm:
                    tmp_hash_buf = sm3_cal(hash_data)
                else:
                    tmp_hash_buf = cal_bin_hash(hash_data)
                f.seek(0)
            else :
                tmp_hash_buf = hash_buf
            import struct
            #print(len(tmp_hash_buf))
            #print(tmp_hash_buf.hex())
            #print(binascii.hexlify(tmp_hash_buf))
            hash_f.write(tmp_hash_buf.hex())

        tmp_file = args.out + '.tmp'
        with open(tmp_file, 'wb+') as o_f:
            platform.write_header_huawei(args, o_f, tmp_hash_buf, code_len)
            if args.D:
                platform.write_header_customer(args, o_f, tmp_hash_buf, code_len)
            elif args.B:
                print(args.bcmcert)
                platform.write_header_bcm(args.bcmcert, o_f)
            platform.write_image(args, o_f)
            platform.write_cms(args, o_f)
            platform.write_extern(args, o_f, [hash_buf, code_len])

    shutil.copyfile(tmp_file, args.out)
    if os.path.exists(tmp_file):
        os.remove(tmp_file)

if __name__ == '__main__':
    args = get_args()
    import platform_pack as platform
    main()
