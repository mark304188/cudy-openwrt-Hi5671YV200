#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: checking file size.
# Author: HSAN
# Create: 2024/01/05
# History:
#

import json
import os
import sys
import math

from elftools.elf.elffile import ELFFile


def warning(s: str) -> None:
	print('Warning:', s, file=sys.stderr)


def get_size(path: str) -> dict:
	with open(path, 'rb') as f:
		elf = ELFFile(f)
		sections = elf.iter_sections()
		section_list = ['.bss', '.rodata', '.data']
		code_size = dict()
		code_size['data'] = 0
		for section in sections:
			if section.name in section_list:
				code_size['data'] += section.data_size
			if section.name == '.text':
				code_size['text'] = section.data_size

		return code_size


def get_folder_size(folder_path):
	total_size = 0
	for filename in os.listdir(folder_path):
		file_path = os.path.join(folder_path, filename)
		if os.path.isfile(file_path):
			total_size += os.path.getsize(file_path)
		elif os.path.isdir(file_path):
			total_size += get_folder_size(file_path)

	return total_size


def get_dict_from_list(file_list: list) -> dict:
	code_size_dict = dict()
	for path in file_list:
		path = path.replace('\n', '')
		if not os.path.exists(path):
			continue
		if path.endswith(".a"):
			continue
		file = os.path.basename(path)
		code_size = get_size(path)
		code_size_dict[file] = code_size

	return code_size_dict


def save_dict(code_size_list: dict, file: str) -> None:
	with open(file, 'w') as f:
		json.dump(code_size_list, f, indent='\t')


def generate_base_line(file: str, chip: str, product: str) -> None:
	with open(file) as f:
		lines = f.readlines()
	code_size_dict = get_dict_from_list(lines)
	for value in code_size_dict.values():
		value['data'] = math.ceil(value['data'] * 1.2)
		value['text'] = math.ceil(value['text'] * 1.2)
	base = 'chip/{}/product_{}/size_baseline.json'.format(chip, product)
	save_dict(code_size_dict, base)


def add_base_line(file: str, chip: str, product: str) -> None:
	code_size_dict = get_dict_from_list([file])
	file = os.path.basename(file)
	code_size_dict[file]['data'] = math.ceil(code_size_dict[file]['data'] * 1.2)
	code_size_dict[file]['text'] = math.ceil(code_size_dict[file]['text'] * 1.2)
	json_path = 'chip/{}/product_{}/size_baseline.json'.format(chip, product)
	with open(json_path) as f:
		code_size_base = json.loads(f.read())
	code_size_base[file] = code_size_dict[file]
	save_dict(code_size_base, json_path)


def check_value(file: str, base: dict, code: dict) -> bool:
	ret = True
	for k, v in code.items():
		if k in base.keys():
			if base[k] < code[k]:
				warning('{} {} is out of baseline {}, now size is {}'.format(file, k, base[k], code[k]))
				ret = False
		else:
			warning('{} {} is not in code size baseline'.format(file, k))
			ret = False

	return ret


def check_code_size(base: str, file: str) -> bool:
	ret = True

	if not os.path.exists(base) or not os.path.exists(file):
		return ret

	with open(file) as f:
		lines = f.readlines()
		code_size = get_dict_from_list(lines)

	with open(base) as f:
		code_size_base = json.loads(f.read())

	for k, v in code_size.items():
		if k in code_size_base.keys():
			ret &= check_value(k, code_size_base[k], v)
		else:
			warning('{} is not in size baseline'.format(k))
			warning('please run ./scripts/python/check_size.py add ${}\'path $chip $product update it to baseline'.format(k))
			ret = False

	if ret:
		print('code size check success!')

	return ret


def check_path_size(size_base: dict, path: str, key: str) -> bool:

	if not os.path.exists(path):
		return True

	if key in size_base.keys():
		threshold = size_base[key]
	else:
		return True

	size = get_folder_size(path)
	if size > threshold:
		warning('{} size is out of threshold {}, now size is {}'.format(path, threshold, size))
		return False
	else:
		print('check {} size success!'.format(path))

	return True


def check_image_size(size_base: dict, path: str, file: str, key: str) -> bool:
	file_path = os.path.join(path, file)

	if not os.path.exists(file_path):
		return True

	if key in size_base.keys():
		threshold = size_base[key]
	else:
		warning('{} is not in size baseline'.format(key))
		return True

	size = os.path.getsize(file_path)
	if size > threshold:
		warning('{} size is out of threshold {}, now size is {}'.format(file, threshold, size))
		return False
	else:
		print('check {} size success!'.format(file))

	return True


def check_path(base: str, path: str) -> bool:
	ret = True

	home = os.path.join(path, "home")

	if not os.path.exists(base):
		return ret

	with open(base) as f:
		size_base = json.loads(f.read())

	ret &= check_path_size(size_base, home, 'rootfs_home_size')

	return ret

def check_image(base: str, path: str) -> bool:
	ret = True

	middleware = os.path.join(path, "..", "middleware")

	if not os.path.exists(base):
		return ret

	with open(base) as f:
		size_base = json.loads(f.read())

	if os.path.exists('interim_bin') or os.path.exists('wifi_bin'):
		ret &= check_image_size(size_base, path, 'rootfs.rw.img', 'rootfs_interim_bin_size')
		ret &= check_image_size(size_base, middleware, 'rootfs.basic.rw', 'rootfs_interim_bin_basic_size')
		ret &= check_image_size(size_base, middleware, 'rootfs.overlay.rw', 'rootfs_interim_bin_overlay_size')
	else:
		ret &= check_image_size(size_base, path, 'rootfs.rw.img', 'rootfs_size')
		ret &= check_image_size(size_base, middleware, 'rootfs.basic.rw', 'rootfs_basic_size')
		ret &= check_image_size(size_base, middleware, 'rootfs.overlay.rw', 'rootfs_overlay_size')

	ret &= check_image_size(size_base, path, 'kernel.images', 'kernel_size')
	ret &= check_image_size(size_base, path, 'hi_fip.bin', 'kernel_size')
	ret &= check_image_size(size_base, path, 'fwk.jffs2', 'fwk_size')

	return ret


if __name__ == '__main__':
	if sys.argv[1] == 'new':
		generate_base_line(sys.argv[2], sys.argv[3], sys.argv[4])
	else:
		add_base_line(sys.argv[2], sys.argv[3], sys.argv[4])
