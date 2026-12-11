#!/bin/bash
# Add info to the image header.
# Copyright Huawei Technologies Co., Ltd. 2022-2024. All rights reserved.

source ./gen_all_bin_func.sh

function help(){
    echo "Usage: $0 -i bin/OnchipRom.bin -o out_dir -r root_rsa_key -s sub_rsa_key -b bcm_rsa_key -a enc_alg -k enc_key"
}

declare -A param_dict
param_dict=([root_key]="" [bin]="" [output]="" [sub_key]="" [bcm_key]="" [enc_key]="" [mode]="" [armmode]="" [esbc_len]="" [uboot_region_size]="" [chip_name]="" [hash_bypass]="")

while getopts ":i:o:r:s:b:k:m:v:l:u:c:h:" opt
do
    text=$(parasing_param $opt $OPTARG)
    echo ${text##*,}
    prarm=${text%,*}
    value=${prarm##*=}
    key=${prarm%%=*}
    if test -n "$key" &&  test -n "$value";then
        param_dict[$key]=$value
    fi
done

tool_path=$(pwd)
image_pack_path=${tool_path}/image_pack_2.0
signtool_path=${tool_path}/signtool_V2.0

output0=${param_dict[output]}/verifyboot0
mkdir_if_no_exists $output0

double_output0=${output0}/double
mkdir_if_no_exists $double_output0

nvcnt=$(cat config_for_pack | grep "codeNVCNT" | awk '{print $2}')
if [ -z "$nvcnt" ];then
    nvcnt=1
fi
echo nvcnt $nvcnt

add_root_key=$(echo_if_exists root ${param_dict[root_key]})
python3 -B ${image_pack_path}/image_desc.py \
    -raw_img ${param_dict[bin]} -out_img ${double_output0}/image_attached_desc.bin \
    -nvcnt $nvcnt -tag hboot1tag -esbc_len ${param_dict[esbc_len]} \
    -uboot_region_size ${param_dict[uboot_region_size]} ${add_root_key} \
    -hash_bypass ${param_dict[hash_bypass]}

if [ "luofu" == "${param_dict[chip_name]}" ];then
    exit 0
fi

subkey_category=$(cat config_for_pack | grep "subkeyCategory" | awk '{print $2}')
if [ -z "$subkey_category" ];then
    subkey_category=4039106433
fi
echo subkey_category $subkey_category

subkeyid=$(cat config_for_pack | grep "subkeyid" | awk '{print $2}')
if [ -z "$subkeyid" ];then
    subkeyid=0
fi
echo subkeyid $subkeyid

verifyboot_mode=""
if [[ 'qishan' != "${param_dict[chip_name]}" ]] && [[ 'xiling' != "${param_dict[chip_name]}" ]];then
    verifyboot_mode=$(echo -V)
fi

python3 -B ${signtool_path}/signtool.py \
    -raw_img ${double_output0}/image_attached_desc.bin -out_dir ${double_output0} \
    -root_key_file ${param_dict[root_key]} -sub_key_file ${param_dict[sub_key]} \
    -subkey_category $subkey_category -subkey_id $subkeyid  $verifyboot_mode \
    --sub_sign_pss -sub_pss_salt_len 32 --root_sign_pss -root_pss_salt_len 32

KmIretationCnt=$(cat config_for_pack | grep "KmIretationCnt" | awk '{print $2}')
if [ -z "$KmIretationCnt" ];then
    KmIretationCnt=1000
fi
echo KmIretationCnt $KmIretationCnt

if [ "xiling" == "${param_dict[chip_name]}" ];then
    # xiling 使用 AES-CTR-256算法进行加解密，无kdf模块，无法进行密钥派生
    encrypt_pmt=$(echo -enc -key ${param_dict[enc_key]} -kmireationcnt $KmIretationCnt)
else
    # qishan 使用 AES-GCM-256算法进行加解密，有kdf模块，可进行密钥派生
    encrypt_pmt=$(echo -enc -key ${param_dict[enc_key]} -G --kdf -kmireationcnt $KmIretationCnt)
fi

derive_seed=$(cat config_for_pack | grep "DeriveSeed" | awk '{print $2}')
encrypt_pmt=$(echo $encrypt_pmt $(echo_if_exists DeriveSeed $derive_seed))

if [ "tiangong0" == "${param_dict[chip_name]}" ];then
key_work=$(cat config_for_pack | grep "key_work" | awk '{print $2}')
if [ -n "$key_work" ];then
    encrypt_pmt=$(echo $encrypt_pmt -key_work $key_work)
fi

salt_work=$(cat config_for_pack | grep "salt_work" | awk '{print $2}')
if [ -n "$salt_work" ];then
    encrypt_pmt=$(echo $encrypt_pmt -salt_work $salt_work)
fi
fi

gcm_iv=$(cat config_for_pack | grep "gcm_iv" | awk '{print $2}')
encrypt_pmt=$(echo $encrypt_pmt $(echo_if_exists gcm_iv $gcm_iv))

gcm_add=$(cat config_for_pack | grep "gcm_add" | awk '{print $2}')
encrypt_pmt=$(echo $encrypt_pmt $(echo_if_exists gcm_add $gcm_add))

gcm_tag=$(cat config_for_pack | grep "gcm_tag" | awk '{print $2}')
encrypt_pmt=$(echo $encrypt_pmt $(echo_if_exists gcm_tag $gcm_tag))

if [ "esbc" == "${param_dict[mode]}" ];then
    esbc=$(echo --esbc)
fi
echo esbc $esbc

if [ "rootfs" == "${param_dict[mode]}" ];then
    rootfs=$(echo --rootfs)
fi
echo rootfs $rootfs

if [ "armv8" == "${param_dict[armmode]}" ];then
    armv8=$(echo --armv8)
fi
echo armv8 $armv8

echo encrypt_pmt $encrypt_pmt

python3 -B ${image_pack_path}/image_pack.py -raw_img ${double_output0}/image_attached_desc.bin \
    -out_img ${double_output0}/mini_hboot_a.bin.soc.pss.bin -root ${param_dict[root_key]} \
    -cert ${double_output0}/subcert.bin -sig ${double_output0}/signature.bin \
    --addsoc --pss -kmireationcnt $KmIretationCnt $esbc $rootfs $armv8 $verifyboot_mode

python3 -B ${image_pack_path}/image_pack.py -raw_img ${double_output0}/image_attached_desc.bin \
    -out_img ${double_output0}/mini_hboot_a.bin.soc.pss.aes.bin $verifyboot_mode \
    -root ${param_dict[root_key]} --addsoc --pss $encrypt_pmt $esbc $rootfs $armv8 \
    -cert ${double_output0}/subcert.bin -sig ${double_output0}/signature.bin

mv ${double_output0}/subcert.bin ${double_output0}/subcert.bin.pss
mv ${double_output0}/signature.bin ${double_output0}/signature.bin.pss
