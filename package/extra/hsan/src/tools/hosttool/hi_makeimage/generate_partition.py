#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2023-2024. All rights reserved.
# Description: Generating CSV and MBN partition files.

import sys
from math import ceil

class Partition:
	def __init__(self, path: str, partition_name: str,
			start_block: int, end_block: int, data_block: int,
			fill_data:int=0xffffffff):

		self.path = path
		self.start_block = start_block
		self.end_block = end_block
		self.data_block = data_block
		self.fill_data = fill_data
		self.partition_name=partition_name

	def toB(self, num: int, bit_with:int=4, byteorder:str='little') -> bytes():
		return num.to_bytes(bit_with, byteorder=byteorder)

	def generate_mbn(self):
		with open(f'{self.path}.mbn', 'ab') as f:
			f.write(self.toB(self.start_block))
			f.write(self.toB(self.end_block))
			f.write(self.toB(self.data_block))
			f.write(self.toB(self.fill_data))

	def generate_csv(self):
		with open(f'{self.path}.csv', 'a') as f:
			f.write('%d;%d;%d;0x%x;%s\n'
				% (self.start_block, self.end_block, self.data_block, self.fill_data, self.partition_name))

def main():
	path, partition_name, start_block, end_block, file_size, block_size = sys.argv[1:]
	data_block = ceil(int(file_size) / int(block_size))
	partition = Partition(path, partition_name, int(start_block), int(end_block), data_block)
	partition.generate_mbn()
	partition.generate_csv()

if __name__ == "__main__":
	main()
