#!/bin/bash
# Copyright (C), Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description   : generate open_src patch
set -e
root_dir="$(pwd)"/../..

source_dir=$1
build_dir=$2
target_name=$3
patch_src_dir="$1/patch-$3"
patch_dir="$1/patches_$3"
mkdir -p "${patch_dir}"

if [ "$4" == "copy" ]; then
    echo "${build_dir}/*.patch ${patch_dir}"
    [ -f ${build_dir}/*.patch ]  && cp -f "${build_dir}"/*.patch "${patch_dir}"/
    echo "copying patchfile"
    exit 0
fi
src_dir="${build_dir}/${target_name}"
tmp_dir="${build_dir}/tmp"

echo "Deleting temporary files"
[ -d "${tmp_dir}" ] && rm -r "${tmp_dir}"

mkdir -p "${tmp_dir}"
echo "Copying source code..."
cp -rf "${src_dir}"/. "${tmp_dir}"/
# apply source code patch
cp -rf "${patch_src_dir}"/. "${tmp_dir}"/

cd "${src_dir}"
if [ "$(ls -A ${patch_dir})" ]; then
    echo "Installing existing patch..."
    for patchfile in $(ls ${patch_dir}/*.patch | sort -n); do
        filename=$(basename "$patchfile")
        patch_idx="${filename:0:3}"
        patch -p1 < "${patchfile}" > patch_output.log
        cat patch_output.log
        # 检查输出中是否包含"hunk"字样，忽略大小写
        if grep -qi "hunk" "patch_output.log"; then
            echo "Error: Patch $patchfile failed with hunk issues."
            exit 1
        fi
    done
else
    echo "No existing patch there"
fi
rm -rf patch_output.log
patchnum=$(echo -e "$patch_idx" | sed -r 's/0*([0-9])/\1/')
patchnum=$((patchnum+1))
cd "${build_dir}"
if diff -rq "${target_name}" "tmp" > /dev/null; then
    echo "source code no change, exit."
else
    echo "Generating a new patch..."
    file_num="$(printf "%03d" $patchnum)"
    diff -Naur --no-dereference "${target_name}" "tmp" > "${build_dir}"/"${file_num}"_"${target_name}".patch || true
    echo "${file_num}_${target_name}.patch generated,applying new patch."
    cd "${src_dir}"
    patch -p1 < "${build_dir}"/"${file_num}"_"${target_name}".patch
fi

echo "Deleting temporary files"
[ -d "${tmp_dir}" ] && rm -r "${tmp_dir}"
echo "finish."
