#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2025-2025. All rights reserved.
# Description: Generate or check the MD5 value of the specified file list.
# Author: HSAN
# Create: 2025/1/3
# History:
#
import os
import re
import sys
import json
import hashlib
import argparse
from typing import List, Dict

class CheckMD5Error(Exception):
    def __init__(self, info):
        super().__init__(self)
        self.errorinfo = f"CHECK MD5SUM FAILED\n{info}"
    def __str__(self):
        return self.errorinfo

def get_args():
    parser = argparse.ArgumentParser(
        description="Construction Parameters:\n\n",
        epilog="""usage:""",
        formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument('-w', '--working-dir', default=os.getcwd())
    parser.add_argument('-f', '--file', required=True)
    parser.add_argument('-o', '--output', default=os.getcwd())

    return parser.parse_args()

def get_file_md5(file: str) -> str:
    with open(file, 'rb') as f:
        res = hashlib.md5(f.read()).hexdigest()
    return res

def gen_md5_json(files: List[str], output: str, working_dir: str):
    md5_dict = dict()
    for each in set(files):
        md5sum = get_file_md5(os.path.join(working_dir, each))
        md5_dict[each] = md5sum
    with open(os.path.join(output, "wifi_md5sum.json"), "w") as f:
        json.dump(md5_dict, f, sort_keys=True, indent=4)
    print(f"Generating File {os.path.join(output, 'wifi_md5sum.json')}")

def check_fs_md5sum(fs_md5sum: Dict[str, str], working_dir: str):
    error_info = ""
    for file, md5sum in fs_md5sum.items():
        file_path = os.path.join(working_dir, file)
        # 跳过不存在的文件
        if not os.path.exists(file_path):
            continue
        n_md5sum = get_file_md5(file_path)
        if n_md5sum != md5sum:
            error_info = f"{error_info} {file_path} now md5sum is `{n_md5sum}` not eq `{md5sum}`\n"
    if error_info:
        print("check md5 failed")
        raise CheckMD5Error(error_info)

if __name__ == '__main__':
    p = get_args()
    is_json = True
    with open(p.file, "r") as f:
        try:
            dictx = json.load(fp=f)
        except json.decoder.JSONDecodeError:
            is_json = False
        except Exception as e:
            print(f"unKnown Error: {e}")
            sys.exit(1)
        else:
            check_fs_md5sum(dictx, p.working_dir)

    if not is_json:
        with open(p.file, "r") as f:
            l = list(filter(lambda text: not re.match("^#", text), map(lambda x: x.strip(), f.readlines())))
        gen_md5_json(l, p.output, p.working_dir)
