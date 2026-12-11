#!/bin/bash
# Add info to the image header func.
# Copyright Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.

parasing_param()
{
    opt=$1
    OPTARG=$2
    case "$opt" in
        r)
            echo "root_key=$OPTARG,-------------------root key is $OPTARG"
            ;;
        i)
            echo "bin=$OPTARG,-------------------source bin is $OPTARG"
            ;;
        o)
            echo "output=$OPTARG,-------------------output dir is $OPTARG"
            ;;
        s)
            echo "sub_key=$OPTARG,-------------------sub key is $OPTARG"
            ;;
        b)
            echo "bcm_key=$OPTARG,-------------------bcm key is $OPTARG"
            ;;
        k)
            echo "enc_key=$OPTARG,-------------------enc key is $OPTARG"
            ;;
        m)
            echo "mode=$OPTARG,-------------------mode is $OPTARG"
            ;;
        v)
            echo "armmode=$OPTARG,-------------------armmode is $OPTARG"
            ;;
        l)
            echo "esbc_len=$OPTARG,-------------------esbc_len is $OPTARG"
            ;;
        u)
            echo "uboot_region_size=$OPTARG,-------------------uboot_region_size is $OPTARG"
            ;;
        c)
            echo "chip_name=$OPTARG,-------------------chip_name is $OPTARG"
            ;;
        h)
            echo "hash_bypass=$OPTARG,-------------------hash_bypass is $OPTARG"
            ;;
        ?)
            echo ",wrong para"
            ;;
    esac
}

mkdir_if_no_exists()
{
    if [ ! -d "$1" ]; then
        mkdir $1 -p
    fi
}

echo_if_exists()
{
    key=$1
    value=$2
    if [ -n "$value" ];then
        echo "-$key $value"
        return 0
    fi
}
