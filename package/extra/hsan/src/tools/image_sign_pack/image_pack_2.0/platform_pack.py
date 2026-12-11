#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2021-2024. All rights reserved.
# Description: Calculate the encryption information.


import struct
import sys
import hashlib
from tools import *
import binascii
from ctypes import *
import os
from sm2_cal import *
import codecs

# typedef struct secboot_image_head_st
# {
#     uint32_t preamble;/*0x55aa55aa*/
#     uint8_t  header_version[16] /* header tag and version  */
#     uint32_t file_len /* esbc file len */
#     uint32_t head_len; /*don't check in secure boot*/
#     uint32_t user_len; /*don't check in secure boot*/
#     uint8_t  user_define_data[32]; /*don't check in secure boot*/
#     uint8_t  code_hash[HASH_SIZE]; /*image hash value, don't check in secure boot*/
#     uint32_t sub_key_cert_offset;
#     uint32_t subcer_len;     /* sub cer len */
#     uint32_t rootkey_alg;    /* root key hash : [15:0] 0x0 SHA256, 0x20 SM3*/
#     uint32_t code_sign_algo; /*[15:0]Hash algorithm;0x0-SHA256,others: reserved
#                           [31:22](10bit)signature parasms.RSA_PKCS1-0,RSA_PSS standsfor salt length(byte)
#                           [21:16](6bit)signature algorithm.0x0:RSA_PKCS1; 0x1: RSA_PSS*/
#     uint32_t root_pubkey_len; /*rootpukkey length,512 bytes*/
#     uint8_t  root_pubkey[RSA_ROOTKEY_WIDTH_BYTES]; /*N value, length is RootPubKLen*/
#     uint8_t  root_pubkey_e[RSA_ROOTKEY_WIDTH_BYTES]; /*E valuse and fixed to 65537*/
#     uint32_t code_offset; /*addr offset between code_image*/
#     uint32_t code_len;
#     uint32_t sign_offset;
#     uint32_t sign_len;    /* sign len */
#     uint32_t code_encrypt_flag;
#     uint32_t code_encrypt_algo;
#     uint8_t  code_derive_seed[SCB_DERIVE_SEED_LEN];
#     uint32_t km_iretation_cnt; /* km derive cnt  */
#     uint8_t  code_encrypt_iv[SCB_ENCRPT_IV_LEN];
#     uint8_t  code_encrypt_tag[16];
#     uint8_t  code_encrypt_add[16];
#     uint8_t  code_encrypt_tag[16];  /*16 bytes reserved*/
#     uint8_t  rsv[88]; /* rsv for hydra */
#     uint32_t h2c_lic_mode;   /* h2c mode label:0x41544941 - enable; other -disable  */
#     uint32_t h2c_cer_len;
#     uint32_t h2c_cer_offset;
#     uint8_t rsv[24];             /* todo use for align */
#     uint32_t head_magic; /*0x33cc33cc*/
#     uint8_t  head_hash[HASH_SIZE];
# } SE_IMAGE_HEAD;

def __construct_header(N_buf, E_buf, hash_buf, code_len, suffix, head_type, kmireationcnt, gcm_add,
    enc=False, armv8=False, esbc=False, pss=False, bcm=False, gm = False, gcm = False, verifymode = True):

    header_base = 0x1000 if head_type else 0
    zero_bytes_32 = int(0).to_bytes(32, 'big') if sys.version > '3' else to_bytes(0, 32)

    #s = struct.Struct('I16sIII32s32sIIIII512s512sIIIIII32sI16s16s16s88sIIIIQII')
    s = struct.Struct('I16sIII32s32sIIIII512s512sIIIIII32sI16s16s16s88sIII24sI')
    preamble = 0x14000440 if armv8 else 0xEA00043E
    header_ver = zero_bytes_32[:16]
    file_len = code_len + 0x1000
    head_len = 0x1000
    user_len = 0xFFFFFFFF
    user_define_data = zero_bytes_32
    code_hash = hash_buf
    sub_key_cert_offset = 0x600 + header_base
    sub_cer_len = 0x618
    uw_rootkey_alg = 0x100020 if gm else 0x0

    if gm:
        code_sign_algo = 0x100020
        root_pubkey_len = 32
        sign_len = 64
    else:
        if pss:
            code_sign_algo = 0x8010000
        else :
            code_sign_algo = 0
        root_pubkey_len = 512
        sign_len = 512
    root_pubkey = N_buf
    root_pubkey_e = E_buf
    # offset 0xC000 for onchiprom, 0x4000 for normal img
    code_offset = 0x1000
    true_code_len = code_len if verifymode else 0x100
    sign_offset = header_base + 0xE00
    code_encrypt_flag = 0x5AA55AA5 if enc else 0xFFFFFFFF
    if enc :
        if gm :
            code_encrypt_algo = 0x20
        elif gcm :
            print("gcm mode")
            code_encrypt_algo = 0x2
        else :
            code_encrypt_algo = 0x1
    else:
        code_encrypt_algo = 0

    code_derive_seed = zero_bytes_32
    km_ireation_cnt = kmireationcnt
    code_encrypt_iv = zero_bytes_32[:16]
    code_encrypt_tag = zero_bytes_32[:16]
    if gcm_add != None:
        code_encrypt_add = bytes().fromhex(gcm_add)
    else :
        code_encrypt_add = zero_bytes_32[:16]
    print("code_encrypt_add :{}".format(binascii.hexlify(code_encrypt_add)))

    rsv = int(0).to_bytes(88, 'big') if sys.version > '3' else to_bytes(0, 88)
    rsv1 = int(0).to_bytes(24, 'big') if sys.version > '3' else to_bytes(0, 24)

    if bcm:
        h2c_enable = 0x41544941
        h2c_cert_len = 0x67F
        h2c_cert_offset = 0x1000
    else:
        h2c_enable = 0xA5A55555
        h2c_cert_offset = 0
        h2c_cert_len = 0

    head_magic = 0x33CC33CC if esbc else 0xCC33CC33
    pack_list = (preamble, header_ver, file_len, head_len, user_len, user_define_data, code_hash,
                 sub_key_cert_offset, sub_cer_len, uw_rootkey_alg, code_sign_algo, root_pubkey_len, root_pubkey,
                 root_pubkey_e, code_offset, true_code_len, sign_offset, sign_len, code_encrypt_flag, code_encrypt_algo,
                 code_derive_seed, km_ireation_cnt, code_encrypt_iv, code_encrypt_tag, code_encrypt_add, rsv, h2c_enable,
                 h2c_cert_len, h2c_cert_offset, rsv1, head_magic)
    header = s.pack(*pack_list)
    print("header size = {}".format(len(header)));
    #print(binascii.hexlify(header))
    return header


def __write_header(out, header, suffix=False, head_type=0):
    header_base = 0x1000 if head_type else 0
    offset = (0xC000 + header_base) if suffix else header_base
    out.seek(offset)
    out.write(header)


def __write_header_hash(out, suffix=False, head_type=0, sm = False):
    header_base = 0x1000 if head_type else 0
    offset = header_base
    out.seek(offset)
    header = out.read(0x560)
    if sm == False:
        out.write(cal_bin_hash(header))
    else:
        out.write(sm3_cal(header))


def __write_cert(out, cert, suffix=False, head_type=0):
    header_base = 0x1000 if head_type else 0
    offset = (0xC000 + header_base + 0x600) if suffix else (header_base + 0x600)
    with open(cert, 'rb') as c_f:
        cert_buf = c_f.read()
        out.seek(offset)
        out.write(cert_buf)


def __write_signature(out, sig, suffix=False, head_type=0):
    header_base = 0x1000 if head_type else 0
    offset = (0xC000 + header_base + 0xE00) if suffix else (header_base + 0xE00)
    with open(sig, 'rb') as s_f:
        sig_buf = s_f.read()
        out.seek(offset)
        out.write(sig_buf)

    signed_size = os.path.getsize(sig)
    out.seek(header_base + 0x488)
    raw_signed_size = struct.pack('I', signed_size)
    out.write(raw_signed_size)

# image encrypt operation:
def __img_key_and_nonce_gen(key_path, key_len, kmireationcnt, DeriveSeed="", key_work="", salt_work="", kdf = False):
    from Crypto import Random

    if DeriveSeed != None:
        salt = bytes().fromhex(DeriveSeed)
    else :
        salt = Random.get_random_bytes(32)

    print("salt :{}".format(binascii.hexlify(salt)))
    print("kmireationcnt :{}".format(kmireationcnt))

    with open(key_path, 'rb') as f:
        key = f.read()
    key_rvs = key[::-1]
    print("key_rvs = {}".format(binascii.hexlify(key_rvs)))

    if key_len == 32:  #pbkdf2-sha256
        from Crypto.Protocol.KDF import PBKDF2
        from Crypto.Hash import SHA256, HMAC
        if key_work != None:
            key_der_b3 = bytes().fromhex(key_work)
            if salt_work != None:
                salt = bytes().fromhex(salt_work)
            else :
                salt = Random.get_random_bytes(32)
        else :
            key_der = PBKDF2(key_rvs, salt, key_len, kmireationcnt, prf=lambda p,s: HMAC.new(p, s, SHA256).digest())
            print('******************')
            print("key_der1 没有大小端之前 = {}".format(binascii.hexlify(key_der)))
            key_der_b2 = codecs.encode(key_der[::-1], 'hex')
            key_der_b3 = codecs.decode(key_der_b2, 'hex')
        print("key_der_b3  = {}".format(binascii.hexlify(key_der_b3)))
        nonce = Random.get_random_bytes(12)
        if kdf:
            return key_der_b3, salt, nonce # qishan 通过kdf派生密钥
        else :
            return key_rvs, salt, nonce # xiling 没有kdf，所以不做密钥派生
    elif key_len == 16: #pbkdf2-sm3
        '''
        _file = 'libalgorithm.so'
        _path = os.path.join(*(os.path.split(os.path.abspath(__file__))[:-1] + (_file,)))
        crypto_lib = cdll.LoadLibrary(_path)
        key_rvs = key_rvs[:key_len]
        print(binascii.hexlify(key_rvs))
        c_sm3_root_key = (c_char * len(key_rvs))(*key_rvs)
        c_salt = (c_char * len(salt))(*salt)
        key_der = create_string_buffer(len(key_rvs))
        # unsigned char *sm3_pbkdf2(const unsigned char *salt, size_t salt_len,
        # const unsigned char *data, size_t data_len, size_t cnt, unsigned char *h);

        crypto_lib.sm3_pbkdf2(c_salt, len(salt), c_sm3_root_key, len(key_rvs), 1000, key_der)
        '''
        import gm.sm3 as gm_sm3
        sm3_key = [0] * len(key_rvs)
        key_der = gm_sm3.sm3_pbkdf2(salt, len(salt), key_rvs, len(key_rvs), 1000, sm3_key)

        print("key_der = {}".format(binascii.hexlify(key_der)))

        iv = Random.get_random_bytes(16)
        return key_der, salt, iv

def __header_write_salt_and_iv(out, salt, nonce="", counter=0, iv="", head_type=0, mode = False):
    offset = 0x148C if head_type else 0x48C
    out.seek(offset)
    out.write(salt)

    offset += 36
    out.seek(offset)
    if mode :
        out.write(nonce)
    else:
        if nonce != "":
            offset += 4
            out.seek(offset)
            out.write(nonce)
            counter_bin = counter.to_bytes(4, 'big') if sys.version > '3' else to_bytes(counter, 4)
            out.write(counter_bin)
        elif iv != "":
            out.write(iv)

def __write_raw_img(out, raw, suffix=False, rootfs=False):
    offset = 0 if suffix else 0x1000
    out.seek(offset)
    with open(raw, 'rb') as raw_file:
        if not rootfs:
            for byte_block in iter(lambda: raw_file.read(4096), b""):
                out.write(byte_block)
        else:
            out.write(raw_file.read(0x100))

def __aes_encrypt_and_write_raw_img(out, key, nonce, counter, raw, gcm_tag="", mode = True, suffix=False, verifymode = True, Double_mode = True):
    offset = 0 if suffix else 0x1000
    out.seek(offset)
    cipher = ''
    with open(raw, 'rb') as raw_file:
        from Crypto.Cipher import AES
        if mode == False:
            cipher = AES.new(key, AES.MODE_CTR, nonce=nonce, initial_value=counter)
        else :
            cipher = AES.new(key, AES.MODE_GCM, nonce=nonce)

        if verifymode == False:
            data = raw_file.read(256)
            out.write(data)
        for byte_block in iter(lambda: raw_file.read(4096), b""):
            byte_block_ct = cipher.encrypt(byte_block)
            out.write(byte_block_ct)

        if mode == True:
            tag = cipher.digest()
            if gcm_tag != None:
                tag = bytes().fromhex(gcm_tag)
            out.seek(0x4C0)
            out.write(tag)
            if Double_mode:
                out.seek(0x14C0)
                out.write(tag)
            print("\ntag   = {}".format(binascii.hexlify(tag)))  #这个代码是转为16进制的样子的意思


def __sm4_encrypt_and_write_raw_img(out, key, iv, raw, suffix=False, verifymode = True):
    offset = 0 if suffix else 0x2000
    out.seek(offset)
    print("sm4_key:")
    print(key.hex())

    with open(raw, 'rb') as raw_file:
        from gmssl.sm4 import CryptSM4, SM4_ENCRYPT
        crypt_sm4 = CryptSM4()
        crypt_sm4.set_key(key, SM4_ENCRYPT)

        if verifymode == False:
            data = raw_file.read(256)
            out.write(data)
        pt = raw_file.read()
        ct = crypt_sm4.crypt_cbc(iv, pt)
        out.write(ct)


def __add_in_tail(offset, inFile, outFile, header, length):
    outFile.seek(offset, 1)
    outFile.write(header)
    outFile.write(inFile.read())
    outFile.seek(-(length + 16), 1)


def __construct_cms_header(tag, length):
    s = struct.Struct('12sI')
    if (len(tag) > 11):
        raise RuntimeError('name too long')
    value = (tag.encode(), length)
    header = s.pack(*value)
    # print(binascii.hexlify(header))
    return header


def __write_cms(out, cms):
    with open(cms, 'rb') as cf:
        length = __get_filelen(cf)
        header = __construct_cms_header('cms', length)
        __add_in_tail(16, cf, out, header, length)


def __write_ini(out, ini):
    with open(ini, 'rb') as ifile:
        length = __get_filelen(ifile)
        header = __construct_cms_header('ini', length)
        __add_in_tail(8 * 1024, ifile, out, header, length)


def __write_crl(out, crl):
    with open(crl, 'rb') as af:
        length = __get_filelen(af)
        header = __construct_cms_header('crl', length)
        __add_in_tail(2 * 1024, af, out, header, length)


def __construct_version(ver):
    s = struct.Struct("4I")
    value = tuple(map(int, ver.split('.'), [16] * 4))
    return s.pack(*value)


def __write_version(out, ver, suffix=False):
    version = __construct_version(ver)
    # print(binascii.hexlify(version))
    offset = 0xC480 if suffix else 0x480
    out.seek(offset)
    out.write(version)


def __add_magic_number_and_file_size(out, cms_flag, suffix):
    if cms_flag and suffix:
        raise RuntimeError("Invalid Param: --addcms and -S can't input in the same time.")

    out.seek(0, 2)
    fileSize = out.tell()
    s = struct.Struct('QI')
    if cms_flag:
        value = (0xABCD1234AA55AA55, fileSize)
    else:
        value = (0x0, fileSize)
    stream = s.pack(*value)
    # print(binascii.hexlify(stream))
    offset = 0xC490 if suffix else 0x490
    out.seek(offset, 0)
    out.write(stream)

# platform_api as follow

def __write_single_header(args, out, hash_buf, code_len, head_type=0):
    if args.addsoc:
        with open(args.root, 'rb') as r_f:
            if args.sm == True:
                pk = r_f.read()
                N_buf = pk[0:64] + int('10').to_bytes(512- 64, 'little')
                E_buf = int('32').to_bytes(512, 'little')
                print("N_buf= {}".format(N_buf))
            else:
                from Crypto.PublicKey import RSA

                if args.root_pem:
                    pk = RSA.importKey(r_f.read())

                else:
                    N_data = int(r_f.readline().strip(), 16)
                    E_data = int(r_f.readline().strip(), 16)
                    D_data = int(r_f.readline().strip(), 16)
                    pk = RSA.construct((N_data, E_data, D_data))
                if sys.version > '3':
                    N_buf, E_buf = pk.n.to_bytes(512, 'big'), pk.e.to_bytes(512, 'big')
                else:
                    N_buf, E_buf = to_bytes(pk.n, 512), to_bytes(pk.e, 512)

            #print(binascii.hexlify(N_buf))

        __write_cert(out, args.cert, args.S, head_type)
        __write_signature(out, args.sig, args.S, head_type)

    else:
        if sys.version > '3':
            N_buf, E_buf = int(0).to_bytes(512, 'big'), int(0).to_bytes(512, 'big')
        else:
            N_buf, E_buf = to_bytes(0, 512), to_bytes(0, 512)
    header = __construct_header(N_buf, E_buf, hash_buf, code_len, args.S, head_type, args.kmireationcnt, args.gcm_add,
    args.enc, args.armv8, args.esbc, pss=args.pss, bcm=args.B, verifymode = args.V, gcm = args.G, gm = args.sm)
    __write_header(out, header, args.S, head_type)


def write_header_huawei(args, out, hash_buf, code_len):
    __write_single_header(args, out, hash_buf, code_len)


def write_header_customer(args, out, hash_buf, code_len):
    __write_single_header(args, out, hash_buf, code_len, 1)

def __write_bcm_cert(out, cert):
    offset = 0x1000
    with open(cert, 'rb') as c_f:
        cert_buf = c_f.read()
        out.seek(offset)
        out.write(cert_buf)

def write_header_bcm(cert, out):
   __write_bcm_cert(out, cert)

def write_image(args, out):

    if args.enc :
        if args.sm == False:
            key_der, salt, nonce = __img_key_and_nonce_gen(args.key, 32, args.kmireationcnt, args.DeriveSeed, args.key_work, args.salt_work, kdf = args.kdf)
            counter = 0x1
            if args.G == True:
                if args.gcm_iv != None:
                    nonce = bytes().fromhex(args.gcm_iv)
                print("nonce :{}".format(binascii.hexlify(nonce)))
                __header_write_salt_and_iv(out, salt, nonce=nonce, head_type=0, mode=args.G)
            else:
                __header_write_salt_and_iv(out, salt, nonce=nonce, counter=counter, head_type=0)
            if args.B:
                print("BCM mode")
            elif args.D:
                if args.G == True:
                    __header_write_salt_and_iv(out, salt, nonce = nonce, head_type=1, mode = args.G) #这个head_type决定了是否需要客户单根，head_type=1是需要的意思，head_type=0是不需要
                else:
                    __header_write_salt_and_iv(out, salt, nonce=nonce, counter=counter, head_type=1)
            __aes_encrypt_and_write_raw_img(out, key_der, nonce, counter, args.raw, args.gcm_tag, mode = args.G, suffix = args.S, verifymode = args.V, Double_mode = args.D)

        else:
            key_der, salt, iv = __img_key_and_nonce_gen(args.key, 16)
            __header_write_salt_and_iv(out, salt, iv=iv, head_type=0)
            if args.B:
                print("BCM mode")
            elif args.D:
                __header_write_salt_and_iv(out, salt, iv=iv, head_type=1)
            __sm4_encrypt_and_write_raw_img(out, key_der, iv, args.raw, suffix = args.S, verifymode = args.V)
    else:
        __write_raw_img(out, args.raw, args.S, args.rootfs)
    __write_header_hash(out, args.S, 0, args.sm)

    if args.B:
        print("BCM MODE")
    elif args.D:
        __write_header_hash(out, args.S, 1, args.sm)

def write_cms(args, out):
    return

def write_extern(args, out, list):
    return
