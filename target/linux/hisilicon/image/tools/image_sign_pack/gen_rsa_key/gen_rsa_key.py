#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: gen_rsa_key.py
# Author: HSAN
# Create: 2024-01-23

import sys
from Crypto import Random
from Crypto.Hash import SHA256

def gen_rsa_key(key_len, out_dir):
    from Crypto.PublicKey import RSA
    random_generator = Random.new().read
    pk = RSA.generate(key_len, random_generator)

    N_buf = str(hex(pk.n))[2:]
    N_buf = N_buf.zfill(len(N_buf) % 2 + len(N_buf)).upper()
    E_buf = str(hex(pk.e))[2:]
    E_buf = E_buf.zfill(len(E_buf) % 2 + len(E_buf)).upper()
    D_buf = str(hex(pk.d))[2:]
    D_buf = D_buf.zfill(len(D_buf) % 2 + len(D_buf)).upper()

    print(N_buf)
    print(E_buf)
    print(D_buf)
    print(pk.n)

    raw_rsa_key = out_dir + "/rsa_key_" + str(key_len) + ".txt"
    with open(raw_rsa_key, "w") as wf:
        wf.write(N_buf)
        wf.write(E_buf)
        wf.write(D_buf)

    test_rsa_key = out_dir + "/test_rsa_key_" + str(key_len) + ".txt"
    with open(test_rsa_key, "w") as wf:
        wf.write(N_buf)
        wf.write("\n")
        wf.write(E_buf)
        wf.write("\n")
        wf.write(D_buf)
        wf.write("\n")

    h = SHA256.new()
    h.update(pk.n.to_bytes(key_len // 8, 'big'))
    h.update(pk.e.to_bytes(key_len // 8, 'big'))

    hash_data = str(h.hexdigest())
    print(hash_data)

    pem_rsa_private_key = out_dir + "/rsa_private_key_" + str(key_len) + ".pem"
    with open(pem_rsa_private_key, "wb") as wf:
        data = pk.export_key()
        wf.write(data)

    pem_rsa_public_key = out_dir + "/rsa_public_key_" + str(key_len) + ".pem"
    with open(pem_rsa_public_key, "wb") as wf:
        data = pk.publickey().export_key()
        wf.write(data)


    rptk_file = out_dir + "/rsa_key_" + str(key_len) + "_hash.txt"
    with open(rptk_file, "w") as wf:
        for index in range(len(hash_data)//4):
            print("compass diagubuswrite 5 {0} {1}".format(hex(82 + index * 2), hash_data[index * 4 : index * 4 + 4]))
            wf.write("compass diagubuswrite 5 {0} {1}".format(hex(82 + index * 2), hash_data[index * 4 : index * 4 + 4]))
            wf.write("\n")

        wf.write("\n")
        print("\n")

        for index in range(len(hash_data)//4):
            print("compass diagubuswrite 5 {0} {1}".format(hex(114 + index * 2), hash_data[index * 4 : index * 4 + 4]))
            wf.write("compass diagubuswrite 5 {0} {1}".format(hex(114 + index * 2), hash_data[index * 4 : index * 4 + 4]))
            wf.write("\n")

        wf.write("\n")
        print("\n")

def main(key_len, out_dir):
    gen_rsa_key(key_len, out_dir)

if __name__ == '__main__':
    key_len = int(sys.argv[1])
    main(key_len, sys.argv[2])
