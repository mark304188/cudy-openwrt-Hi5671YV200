#!/bin/bash 
# hi_uboot_cpoy.sh
# Copyright Huawei Technologies Co., Ltd. 2021-2021. All rights reserved.

set -e
export define_cmake_output_args
#
# Make
#

fname() {
	find ./ -name "*.o"
}

define_cmake_output_args=$(fname)
echo $define_cmake_output_args
cp $define_cmake_output_args ./
