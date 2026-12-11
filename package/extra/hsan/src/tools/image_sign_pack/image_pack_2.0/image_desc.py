#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: image_desc.py
# Author: HSAN
# Create: 2024-01-23

import argparse
import textwrap
import struct
import sys
from tools import get_filelen, sm3_cal
import hashlib


def get_args():
    parser = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter,
                                     description=textwrap.dedent('''
                                     A tool to pack image with new structure'''))
    parser.add_argument('-raw_img', required=True, dest='raw', help='INPUT: The raw image')
    parser.add_argument('-out_img', required=True, dest='out',
                        help='OUTPUT: The processed image. Filename can be same to input image')
    parser.add_argument('-nvcnt', required=True, dest='nvcnt', choices=range(32), type=int,
                        help='INPUT: the secure version number')
    parser.add_argument('-tag', required=True, dest='tag', help='INPUT: image name tag')
    parser.add_argument('-esbc_len', required=False, dest='esbc_len', type=int, help='INPUT: esbc origin length')
    parser.add_argument('-uboot_region_size', required=False, dest='uboot_region_size', type=int, help='INPUT: uboot region length')
    parser.add_argument('-root', required=False, dest='root', help='INPUT: CA cert, Parse N/E from it')
    parser.add_argument('-hash_bypass', required=False, dest='hash_bypass', help='INPUT: bypass check')
    parser.add_argument('-sm', required=False, help='INPUT: hash_alg : sha256', action="store_true")
    return parser.parse_args()

def __write_single_header(args):
    with open(args.root, 'rb') as r_f:
        if args.sm == True:
            pk = r_f.read()
            N_buf = pk[0:64] + int('10').to_bytes(512- 64, 'little')
            E_buf = int('32').to_bytes(512, 'little')
            print("N_buf= {}".format(N_buf))
        else:
            from Crypto.PublicKey import RSA

            N_data = int(r_f.readline().strip(), 16)
            E_data = int(r_f.readline().strip(), 16)
            D_data = int(r_f.readline().strip(), 16)
            pk = RSA.construct((N_data, E_data, D_data))
            if sys.version > '3':
                N_buf, E_buf = pk.n.to_bytes(512, 'big'), pk.e.to_bytes(512, 'big')
            else:
                N_buf, E_buf = to_bytes(pk.n, 512), to_bytes(pk.e, 512)
    return N_buf + E_buf

if __name__ == '__main__':
    args = get_args()

    s = struct.Struct('16sII64sIIII64sI84s')

    code_tag = bytes(args.tag,'ascii')
    nvcnt_code = args.nvcnt

    if args.sm == False :
        hash_alg = 0
        hash_ex = hashlib.sha256()
    else :
        hash_alg = 0x20
    code_offset = 0x100

    uboot_region_size = args.uboot_region_size

    if args.root:
        rootkey = __write_single_header(args)
        hash_exe = hashlib.sha256()
        hash_exe.update(rootkey)
        rootkey_hash = hash_exe.digest()
    else :
        rootkey_hash = int(0).to_bytes(64, 'big')

    second_image_offfset = args.esbc_len + 0x100

    if args.hash_bypass == 'y':
        hash_bypass = 0x55aaaa55
    else :
        hash_bypass = 0
    rsv2 = int(0)
    para = int(0).to_bytes(84, 'big')

    with open(args.raw, 'rb') as f:
        code_len = get_filelen(f)
        f.seek(0)
        with open(args.out, 'wb') as o_f:
            o_f.seek(0x100)

            code = b''
            for byte_block in iter(lambda: f.read(4096), b""):
                o_f.write(byte_block)

                if args.sm == False:
                    hash_ex.update(byte_block)
                else :
                    code += byte_block

            if args.sm == False:
                code_hash = hash_ex.digest()
            else:
                code_hash = sm3_cal(code)

            pack_list = (code_tag, nvcnt_code, hash_alg, code_hash,  code_offset, code_len, second_image_offfset, uboot_region_size, rootkey_hash, hash_bypass, para)
            header = s.pack(*pack_list)
            o_f.seek(0)
            o_f.write(header)

        with open(args.out + '.code_hash.' + ('sm3' if args.sm else 'sha256'), 'wb') as hash_f:
            hash_f.write(code_hash)
