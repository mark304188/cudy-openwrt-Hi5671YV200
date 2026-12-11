#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: sm2_cal.py
# Author: HSAN
# Create: 2024-01-23

from gmssl import sm2, func, sm3
from tools import add_data_list, sm3_cal
import struct
import binascii

base_message = [0, 128, 49, 50, 51, 52, 53, 54, 55, 56, 49, 50, 51, 52, 53, 54, 55, 56, 255, 255, 255, 254, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 252, 40, 233, 250, 158, 157, 159, 94, 52, 77, 90, 158, 75, 207, 101, 9, 167, 243, 151, 137, 245, 21, 171, 143, 146, 221, 188, 189, 65, 77, 148, 14, 147, 50, 196, 174, 44, 31, 25, 129, 25, 95, 153, 4, 70, 106, 57, 201, 148, 143, 227, 11, 191, 242, 102, 11, 225, 113, 90, 69, 137, 51, 76, 116, 199, 188, 55, 54, 162, 244, 246, 119, 156, 89, 189, 206, 227, 107, 105, 33, 83, 208, 169, 135, 124, 198, 42, 71, 64, 2, 223, 50, 229, 33, 57, 240, 160]

test_message = [0, 144, 65, 76, 73, 67, 69, 49, 50, 51, 64, 89, 65, 72, 79, 79, 46, 67, 79, 77, 255, 255, 255, 254, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 252, 40, 233, 250, 158, 157, 159, 94, 52, 77, 90, 158, 75, 207, 101, 9, 167, 243, 151, 137, 245, 21, 171, 143, 146, 221, 188, 189, 65, 77, 148, 14, 147, 50, 196, 174, 44, 31, 25, 129, 25, 95, 153, 4, 70, 106, 57, 201, 148, 143, 227, 11, 191, 242, 102, 11, 225, 113, 90, 69, 137, 51, 76, 116, 199, 188, 55, 54, 162, 244, 246, 119, 156, 89, 189, 206, 227, 107, 105, 33, 83, 208, 169, 135, 124, 198, 42, 71, 64, 2, 223, 50, 229, 33, 57, 240, 160]

def sm2_cal_za(pubkey, base = base_message):
    raw_message = b''
    for i in range(0, len(base)):
        data = struct.pack("B", base[i])
        raw_message += data
    buf = raw_message + pubkey
    #print("buf = {}".format(binascii.hexlify(buf)))
    return sm3_cal(buf)

def sm2_sign(pubkey, prikey, sm3_hash, k = b''):
    str_pubkey = ""
    for i in range(0, len(pubkey)):
        tmp_data, = struct.unpack("B", pubkey[i:i+1])
        str_pubkey += hex(tmp_data)[2:].zfill(2)

    str_prikey = ""
    for i in range(0, len(prikey)):
        tmp_data, = struct.unpack("B", prikey[i:i+1])
        str_prikey += hex(tmp_data)[2:].zfill(2)

    sm2_sign = sm2.CryptSM2(public_key = str_pubkey, private_key = str_prikey)
    if k != b'':
        print("len(k) = {0}, para_len = {1}".format(len(k), sm2_sign.para_len))
        if len(k) != sm2_sign.para_len//2:
            raise ValueError("Error len d {}".format(len(k)))
        str_k = ""
        for i in range(0, len(k)):
            tmp_data, = struct.unpack("B", k[i:i+1])
            str_k += hex(tmp_data)[2:].zfill(2)
    else :
        str_k = func.random_hex(sm2_sign.para_len)
    #sm3_hash byte
    sign = sm2_sign.sign(sm3_hash, str_k)

    sign_raw = b''
    for i in range(0, len(sign), 2):
        data = struct.pack("B", int(sign[i:i+2], 16))
        sign_raw += data

    print("sign = {}".format(sign))
    print("sign raw = {}".format(binascii.hexlify(sign_raw)))
    return sign_raw

def sm2_verify(pubkey, prikey, sm3_hash, sign_raw):

    tmp = ""
    for i in range(0, len(sign_raw)):
        tmp_data, = struct.unpack("B", sign_raw[i:i+1])
        tmp += hex(tmp_data)[2:].zfill(2)
    str_pubkey = ""
    for i in range(0, len(pubkey)):
        tmp_data, = struct.unpack("B", pubkey[i:i+1])
        str_pubkey += hex(tmp_data)[2:].zfill(2)

    str_prikey = ""
    for i in range(0, len(prikey)):
        tmp_data, = struct.unpack("B", prikey[i:i+1])
        str_prikey += hex(tmp_data)[2:].zfill(2)


    sm2_verify = sm2.CryptSM2(public_key = str_pubkey, private_key = str_prikey)

    #print("sign data = {0}, type = {1}".format(tmp, type(tmp)))
    print(binascii.hexlify(sm3_hash))
    print(sm2_verify.verify(tmp, sm3_hash))

def sm2_read_key(key_path):
    with open(key_path, 'rb') as rf:
        data = rf.read()
        pubkey = data[0:64]
        prikey = data[64:]

def main():
    message ='6D65737361676520646967657374'
    prikey = '128B2FA8BD433C6C068C8D803DFF79792A519A55171B1B650C23661D15897263'
    ax = 'D5548C7825CBB56150A3506CD57464AF8A1AE0519DFAF3C58221DC810CAF28DD'
    ay = '921073768FE3D59CE54E79A49445CF73FED23086537027264D168946D479533E'
    pubkey = ax + ay

    prikey_raw = b''
    for i in range(0, len(prikey), 2):
        data = struct.pack("B", int(prikey[i:i+2], 16))
        prikey_raw += data

    pubkey_raw = b''
    for i in range(0, len(pubkey), 2):
        data = struct.pack("B", int(pubkey[i:i+2], 16))
        pubkey_raw += data

    message_raw = b''
    for i in range(0, len(message), 2):
        data = struct.pack("B", int(message[i:i+2], 16))
        message_raw += data

    sign_data = '919D1EE40D1C49C4226B866FFA261DA06DEA274A44F4E3888A8B9784FCCA0AFAAB01A65860D8D9ABFF23CED952C19ACB94048563224A2D3CF8854A3569F6D25B'
    sign_data_raw = b''
    for i in range(0, len(sign_data), 2):
        data = struct.pack("B", int(sign_data[i:i+2], 16))
        sign_data_raw += data

    za_buf = sm2_cal_za(pubkey_raw, test_message)
    print("za buf = {}".format(binascii.hexlify(za_buf)))
    za_buf += message_raw
    hash_buf = sm3_cal(za_buf)
    print("hash_buf = {}".format(binascii.hexlify(hash_buf)))

    sm2_verify(pubkey_raw, prikey_raw, hash_buf, sign_data_raw)

    k = "34914C20251A59A2C311102944C600430A02285A0433144228142A1848004C14"
    k_raw = b''
    for i in range(0, len(k), 2):
        data = struct.pack("B", int(k[i:i+2], 16))
        k_raw += data

    test_sign_data = sm2_sign(pubkey_raw, prikey_raw, hash_buf, k_raw)

    print("sign data = {}".format(binascii.hexlify(test_sign_data)))

    sm2_verify(pubkey_raw, prikey_raw, hash_buf, test_sign_data)

if __name__ == "__main__":
    main()
