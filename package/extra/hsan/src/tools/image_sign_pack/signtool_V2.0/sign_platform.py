#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2021-2024. All rights reserved.
# Description: Verify and sign the file.

import struct
import sys
import os

from tools import *
from Crypto.PublicKey import RSA
from Crypto.Signature import PKCS1_v1_5
from Crypto.Signature import PKCS1_PSS
from sm2_cal import *

def gen_rsa_key(key_file, pem):
    with open(key_file, 'rb') as r_f:
        if pem:
            pk = RSA.importkey(r_f.read())
        else:
            N_buf = int(r_f.readline().strip(), 16)
            E_buf = int(r_f.readline().strip(), 16)
            D_buf = int(r_f.readline().strip(), 16)

            pk = RSA.construct((N_buf, E_buf, D_buf))
    return pk

def __sign_data(data, key, sign_alg, verify_mode):

    digest_data = data if verify_mode else data[0:256]

    sign_mode = (sign_alg >> 16) & 0x3F
    if sign_mode == 0x20:
        print("sm2 mode")
        pubkey = key[0:64]
        prikey = key[64:]

        za_buf = sm2_cal_za(pubkey)
        za_buf += digest_data
        #print("za buf = {}".format(binascii.hexlify(za_buf)))
        hash_buf = sm3_cal(za_buf)

        #print("za buf = {}".format(binascii.hexlify(za_buf)))
        signature = sm2_sign(pubkey, prikey, hash_buf)
        signature += b'1234'
    else:
        from Crypto.Hash import SHA256
        digest = SHA256.new()
        digest.update(digest_data)

        if sign_mode == 0:
            # pkcs mode
            signer = PKCS1_v1_5.new(key)
        elif sign_mode == 1:
            # pss mode
            salt_len = (sign_alg >> 22) & 0x3FF
            signer = PKCS1_PSS.new(key, saltLen = salt_len)
        else:
            raise ValueError("Wrong sign alg")

        signature = signer.sign(digest)

    return signature

def __write_cert(cert_file, cert, signature):
    with open(cert_file, 'wb') as w_f:
        w_f.write(cert)
        w_f.write(signature)

def gen_subcert(out_dir, root_key, sub_key, subkey_id, subkey_category, sign_alg):
    sign_mode = (sign_alg >> 16) & 0x3F
    subkey_version = 1

    if sign_mode == 0x20:
        print("sm2 mode")
        s = struct.Struct("IIIIII64s")
        subkey_len = 32
        subkey_sign_len = 64
        pubkey = sub_key[0:64]
        subkey_info = (0x20 << 8) & 0xFFFFFFFF
        subkey_info += subkey_id
        print("pubkey = {}".format(binascii.hexlify(pubkey)))
        pack_list = (subkey_version, sign_alg, int(subkey_category), subkey_info, subkey_len, subkey_sign_len, pubkey)
    else:

        if sub_key.size_in_bytes() == 256:
            s = struct.Struct('IIIIII256s256s')
            subkey_len = 256
        else:
            s = struct.Struct('IIIIII512s512s')
            subkey_len = 512

        subkey_info = subkey_id
        subkey_sign_len = root_key.size_in_bytes()
        if sys.version > '3':
            N_buf, E_buf = sub_key.n.to_bytes(subkey_len, 'big'), sub_key.e.to_bytes(subkey_len, 'big')
        else:
            N_buf, E_buf = to_bytes(sub_key.n, subkey_len), to_bytes(sub_key.e, subkey_len)
        pack_list = (subkey_version, sign_alg, int(subkey_category), subkey_info, subkey_len, subkey_sign_len, N_buf, E_buf)


    header = s.pack(*pack_list)
    signature = __sign_data(header, root_key, sign_alg, True)

    subcert_file = os.path.join(out_dir, "subcert.bin")

    __write_cert(subcert_file, header, signature)

def gen_bcmcert(out_dir, sub_key, bcm_key, sign_alg):

    tag= bytes("h2clicensetag", "ascii")
    subk_id = 1
    quantity = 2
    license_id_0 = bytes.fromhex('0000abcd0000abcd')
    license_id_1 = bytes.fromhex('0000abef0000cdab')
    license_id_2 = bytes.fromhex('000000000000')

    extend_bit = 2 << 2

    rsv1 = int(0).to_bytes(20, 'big') if sys.version > '3' else to_bytes(0, 20)

    sign_mode = (sign_alg >> 16) & 0x3F

    if sign_mode == 0x20:
        sign_len = 64
        pubkey_id = (0x20 << 8) & 0xFFFFFFFF
        pubkey_len = 32

        rsv = b'\0'*960

        pub_bcm_key = bcm_key[0:64]

        s = struct.Struct('16sIIII64s960sI8s8s8s8s8s8s8s8sII20s')
        pack_list = (tag, subk_id, sign_len, pubkey_id, pubkey_len, pub_bcm_key, rsv, quantity, license_id_0, license_id_1, license_id_2, license_id_2, license_id_2, license_id_2, license_id_2, license_id_2, extend_bit, sign_alg, rsv1)
        header = s.pack(*pack_list)
    else:
        if bcm_key.size_in_bytes() == 512:
            s = struct.Struct('16sIIII512s512sI8s8s8s8s8s8s8s8sII20s')
        else:
            raise ValueError("Wrong Bcm key file")

        sign_len = sub_key.size_in_bytes()
        pubkey_id = 0

        pubkey_len = 512


        bcm_key_len = bcm_key.size_in_bytes()

        if sys.version > '3':
            N_buf, E_buf = bcm_key.n.to_bytes(bcm_key_len, 'big'), bcm_key.e.to_bytes(bcm_key_len, 'big')
        else:
            N_buf, E_buf = to_bytes(bcm_key.n, bcm_key_len), to_bytes(bcm_key.e, bcm_key_len)

        pack_list = (tag, subk_id, sign_len, pubkey_id, pubkey_len, N_buf, E_buf, quantity, license_id_0, license_id_1, license_id_2, license_id_2,
                license_id_2, license_id_2, license_id_2, license_id_2, extend_bit, sign_alg, rsv1)

        header = s.pack(*pack_list)

    signature = __sign_data(header, sub_key, sign_alg, True)

    h2ccert_file = os.path.join(out_dir, "h2ccert.bin")

    __write_cert(h2ccert_file, header, signature)

def gen_signature(out_dir, code_file, sign_key, sign_alg, verify_mode = True):
    with open(code_file, "rb") as r_f:
        code = r_f.read();

    print("sign_alg = {0:08x}".format(sign_alg))

    signature = __sign_data(code, sign_key, sign_alg, verify_mode)

    signature_file = os.path.join(out_dir, "signature.bin")

    with open(signature_file, "wb") as w_f:
        w_f.write(signature)

def gen_pss_alg(pss_salt_len, pad_pss):
    sign_alg = pss_salt_len << 22 | pad_pss << 16

    return sign_alg
