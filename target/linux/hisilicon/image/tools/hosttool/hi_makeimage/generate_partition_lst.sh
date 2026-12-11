#!/bin/bash
# Obtains partition information based on the dtb.
# Copyright Huawei Technologies Co., Ltd. 2022-2024. All rights reserved.

set -e

export LOCAL_KERNEL_FILE=kernel.images
bad_block_tolerance=0.1
export LOCAL_FILE_BLOCK_SIZE=1
export LOCAL_FILE_NAME=""

print_partition()
{
	local name=$1
	local add=$2
	local len=$3
	local part_list=$4
	local path=""

	case "$name" in
		esbc*)
			LOCAL_FILE_NAME=hi_esbc.bin
			path=hi_esbc.bin
		;;
		uboot*)
			LOCAL_FILE_NAME=hi_uboot.bin
			path=hi_uboot.bin
		;;
		env*)
			LOCAL_FILE_NAME=env.bin
			path=null
		;;
		fac*)
			LOCAL_FILE_NAME=fac.bin
			path=null
		;;
		cfg*)
			LOCAL_FILE_NAME=cfg.bin
			path=null
		;;
		log*)
			LOCAL_FILE_NAME=log.bin
			path=null
		;;
		pstore*)
			LOCAL_FILE_NAME=pstore
			path=null
		;;
		kernel*)
			LOCAL_FILE_NAME=$LOCAL_KERNEL_FILE
			path=$LOCAL_KERNEL_FILE
		;;
		rootfs | rootfsa | rootfsb)
			LOCAL_FILE_NAME=rootfs.ro.img
			path=rootfs.ro.img
		;;
		fwk*)
			LOCAL_FILE_NAME=fwk.jffs2
			path=fwk.jffs2
		;;
		app*)
			LOCAL_FILE_NAME=app.bin
			path=null
		;;
		*)
			LOCAL_FILE_NAME=$name
			path=null
		;;
	esac

	text=$(printf "   %-12s %-17s 0x%07x     0x%-7x      %s\n" $name $LOCAL_FILE_NAME $add $len $path)
	echo "$text" >> $part_list
}


gen_partition_files()
{
	local name=$1
	local add=$2
	local len=$3
	local part_file=$4
	local images_dir=$5

	if test $(expr $add % $LOCAL_FILE_BLOCK_SIZE) -ne 0 || test $(expr $len % $LOCAL_FILE_BLOCK_SIZE) -ne 0;then
		echo "$name: Inaccurate partitioning"
		exit -1
	fi

	if test -n "$images_dir/$LOCAL_FILE_NAME" && test -e $images_dir/$LOCAL_FILE_NAME;then
		file_size=$(wc -c $images_dir/$LOCAL_FILE_NAME | awk '{print $1}')
	else
		echo "notfund $images_dir/$LOCAL_FILE_NAME, skipping"
		return 0
	fi

	redundancy_is_ok="print(1) if $len * (1 - $bad_block_tolerance) >= $file_size else print(0)"
	if test $(python3 -c """$redundancy_is_ok""") -eq 0;then
		echo "$name: Insufficient Redundancy of Error Partitions"
		# exit -1
	fi

	start_block=$(python3 -c "print($add // $LOCAL_FILE_BLOCK_SIZE)")
	end_block=$(python3 -c "print($start_block + $len // $LOCAL_FILE_BLOCK_SIZE - 1)")

	python3 -B ./tools/hosttool/hi_makeimage/generate_partition.py $part_file $name $start_block $end_block $file_size $LOCAL_FILE_BLOCK_SIZE
}


get_partitions()
{
	local chip=$1
	local images_dir=$2
	local dtb=$2/$1.dtb
	local output_dir=$3
	local part_list=$4
	local part_file=$output_dir/partition
	local dts_parttion_dir=$(python3 -B tools/hosttool/hi_makeimage/get_cfg.py tools/hosttool/hi_makeimage/partition.cfg dts fdt_path)
	LOCAL_FILE_BLOCK_SIZE=$(expr $5 \* $6)

	if ! test -e $output_bin_path;then
		mkdir -p $output_bin_path
	fi

	rm -f $part_file.*

	if [[ "$chip" =~ tiangong0|tiangong2 ]];then
		LOCAL_KERNEL_FILE=hi_fip.bin
	fi

	local partitions=$(fdtget $dtb $dts_parttion_dir -l)
	for partition in $partitions
	do
		local props=$(fdtget $dtb $dts_parttion_dir/$partition -p)
		for prop in $props
		do
			if [ "$prop" == label ];then
				label=$(fdtget $dtb $dts_parttion_dir/$partition $prop)
			elif [ "$prop" == reg ];then
				reg=$(fdtget $dtb $dts_parttion_dir/$partition $prop)
			fi
		done
		print_partition $label $reg $part_list
		gen_partition_files $label $reg $part_file $images_dir
	done
}
