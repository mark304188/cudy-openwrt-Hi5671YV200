#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: Memory calculation, verification, packaging.
# Author: HSAN
# Create: 2024/04/30
# History:
#
try:
    import sh
except ImportError:
    print("notfuound sh, use easy sh")
    from hsan_package.easy_sh import Easy_Sh
    sh = Easy_Sh()
import os
import sys
import json
import math
import configparser

overlay_reserved_percentage = 1.1
ubifs_usage = 0.95
rootfs_reserved = 1024 * 1024

class Color:
    RED = '\033[91m'
    END = '\033[0m'

    @classmethod
    def red(cls, string):
        return cls.RED + string + cls.END

def get_idle_size_th(json_file):
    with open(json_file, 'r') as file:
        data = json.load(file)

    if os.path.exists('../../interim_bin') or os.path.exists('../../wifi_bin'):
        if 'rootfs_iterim_idle_size' in data:
            idle_size_th = data['rootfs_iterim_idle_size']
        else:
            return 0
    else:
        if 'rootfs_idle_size' in data:
            idle_size_th = data['rootfs_idle_size']
        else:
            return 0

    return idle_size_th

def get_file_size(file_path):
    if os.path.exists(file_path):
        return os.path.getsize(file_path)
    else:
        print(Color.red("Error：{} not found".format(file_path)))
        sys.exit(-1)

def compute_ubifs(overlay_file, basic_file, block_size, rootfs_total_size, basic_journal_size, overlay_journal_size):
    overlay_size = get_file_size(overlay_file)
    basic_size = get_file_size(basic_file)

    overlay_vol_size = math.ceil((overlay_size * overlay_reserved_percentage) / block_size) * block_size
    basic_vol_size = rootfs_total_size - rootfs_reserved - basic_journal_size - overlay_journal_size - overlay_vol_size
    idle_size = math.floor(basic_vol_size * ubifs_usage - basic_size)
    return overlay_vol_size, basic_vol_size, idle_size

def gen_config_file(file_path, overlay_vol_size, basic_vol_size, basic_file, overlay_file):
    config = configparser.ConfigParser()
    config.read(file_path)

    config['basic']['vol_size'] = '{}'.format(basic_vol_size)
    config['basic']['image'] = basic_file
    config['overlay']['vol_size'] = '{}'.format(overlay_vol_size)
    config['overlay']['image'] = overlay_file

    with open(file_path,'w') as configfile:
        config.write(configfile)

def check_idle_size(json_file, idle_size):
    idle_size_th = get_idle_size_th(json_file)

    if idle_size <= idle_size_th:
        print(Color.red("Error：idle size less than threshold {}, now size is {}".format(idle_size_th, idle_size)))
        return False
    return True

def packaging(output_image, block_size, flash_pagesize, ubinize_file):
    sh.fakeroot("ubinize", "-v", ubinize_file, o = output_image, m = flash_pagesize, p = block_size, _out = print, _err = print)

#sys.argv[1]:json文件路径
#sys.argv[2]:flash块大小
#sys.argv[3]:flash页大小
#sys.argv[4]:rootfs分区大小
#sys.argv[5]:basic_journal大小
#sys.argv[6]:overlay_journal大小
#sys.argv[7]:芯片产品名路径

if __name__ == "__main__":
    json_file = '../../chip/{}'.format(sys.argv[1])
    overlay_file = '../../output/{}/middleware/rootfs.overlay.rw'.format(sys.argv[7])
    basic_file = '../../output/{}/middleware/rootfs.basic.rw'.format(sys.argv[7])
    ubinize_file ='../../tmp/{}/tools/hosttool/mkp/ubinize_rootfs_rw.cfg'.format(sys.argv[7])
    output_image = '../../output/{}/images/rootfs.rw.img'.format(sys.argv[7])

    overlay_vol_size, basic_vol_size, idle_size = compute_ubifs(overlay_file, basic_file, int(sys.argv[2]), int(sys.argv[4]), int(sys.argv[5]), int(sys.argv[6]))

    ret = check_idle_size(json_file, idle_size)
    if not ret:
        sys.exit(-1)

    gen_config_file(ubinize_file, overlay_vol_size, basic_vol_size, basic_file, overlay_file)

    packaging(output_image, sys.argv[2], sys.argv[3], ubinize_file)
