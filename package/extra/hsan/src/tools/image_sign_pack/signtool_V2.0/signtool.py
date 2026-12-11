#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2021-2024. All rights reserved.
# Description: Signature verification tool.

import argparse
import sys
import os
import shutil

import binascii
import textwrap

from tools import *

def get_args():
    parser = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter,
                                     description=textwrap.dedent('''
                                     A tool to sign image'''))
    parser.add_argument('-raw_img', required=True, dest='raw', help='INPUT : The raw image')
    parser.add_argument('-out_dir', required=True, dest='out', help='OUTPUT : The dest dir')

    parser.add_argument('-root_key_file', required=True, dest='root_key_file', help='INPUT : The root rsa key')
    parser.add_argument('--root_key_pem', help='INPUT : root rsa key whether is pem file', action="store_true")
    parser.add_argument('--root_sign_pss', help='INPUT : sign alg is pss or pkcs', action="store_true")
    parser.add_argument('-root_pss_salt_len', required=False, dest='root_pss_salt_len', help='INPUT : salt len in pss mode')

    parser.add_argument('-sub_key_file', required=True, dest='sub_key_file', help='INPUT : The sub rsa key')
    parser.add_argument('--sub_key_pem', help='INPUT : sub rsa key whether is pem file', action="store_true")
    parser.add_argument('-subkey_category', help='INPUT : subkey category', required=True, dest='subkey_category')
    parser.add_argument('-subkey_id', required=True, dest='subkey_id', choices=range(31), type=int,
                        help='INPUT: the subkey version number')
    parser.add_argument('--sub_sign_pss', help='INPUT : sign alg is pss or pkcs', action="store_true")
    parser.add_argument('-sub_pss_salt_len', required=False, dest='sub_pss_salt_len', help='INPUT : salt len in pss mode')

    parser.add_argument('-B', help='Choose whethre bcm mode', action="store_true")
    parser.add_argument('-bcm_key_file', required=False, dest='bcm_key_file', help='INPUT : The bcm rsa key')
    parser.add_argument('--bcm_key_pem', help='INPUT : bcm rsa key whether is pem file', action="store_true")
    parser.add_argument('--bcm_sign_pss', help='INPUT : sign alg is pss or pkcs', action="store_true")
    parser.add_argument('-bcm_pss_salt_len', required=False, dest='bcm_pss_salt_len', help='INPUT : salt len in pss mode')

    parser.add_argument('-V', help='Choose whethre verify mode1', action="store_false")

    parser.add_argument("-sm", help="Choose whether gm", action = "store_true")
    return parser.parse_args()

def __gen_sign_alg(pss, salt_len, sm):
    if sm:
        sign_alg = 0x200020
    elif pss:
        if salt_len:
            sign_alg = platform.gen_pss_alg(int(salt_len), 1)
        else:
            raise ValueError("Lack of pss salt len when using pss alg")
    else:
            sign_alg = 0
    return sign_alg


def main():
    if args.sm:
        print("GM MODE")
        import sm2_cal
        root_key = sm2_cal.sm2_read_key(args.root_key_file)
        sub_key = sm2_cal.sm2_read_key(args.sub_key_file)
    else:
        root_key = platform.gen_rsa_key(args.root_key_file, args.root_key_pem)
        sub_key = platform.gen_rsa_key(args.sub_key_file, args.sub_key_pem)

    root_sign_alg = __gen_sign_alg(args.root_sign_pss, args.root_pss_salt_len, args.sm)

    sub_sign_alg = __gen_sign_alg(args.sub_sign_pss, args.sub_pss_salt_len, args.sm)

    print("root sign alg = {0:08x}, sub sign alg = {1:08x}".format(root_sign_alg, sub_sign_alg));

    platform.gen_subcert(args.out, root_key, sub_key, args.subkey_id, args.subkey_category, sub_sign_alg)

    if args.B:
        if args.bcm_key_file:
            print("BCM MODE!")

            if args.sm:
                import sm2_cal
                bcm_key = sm2_cal.sm2_read_key(args.bcm_key_file)
            else:
                bcm_key = platform.gen_rsa_key(args.bcm_key_file, args.bcm_key_pem)
            bcm_sign_alg = __gen_sign_alg(args.bcm_sign_pss, args.bcm_pss_salt_len, args.sm)

            platform.gen_bcmcert(args.out, sub_key, bcm_key, bcm_sign_alg)

            sign_key = bcm_key
        else:
            print("Error need bcm key!")
            return
    else:
        sign_key = sub_key

    sign_alg = root_sign_alg

    print("root sign alg = {0:08x}, sub sign alg = {1:08x}".format(root_sign_alg, sub_sign_alg));
    print("sign alg = {0:08x}".format(sign_alg))
    platform.gen_signature(args.out, args.raw, sign_key, sign_alg, args.V)

if __name__ == '__main__':
    args = get_args()
    import sign_platform as platform
    main()
