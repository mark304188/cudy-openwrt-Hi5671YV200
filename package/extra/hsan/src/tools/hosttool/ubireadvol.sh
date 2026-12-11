#!/bin/bash
# ubi dump scripts.
# Copyright Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.

# Supports decompression of a single volume in .squashfs format.
# Dependency: sudo apt-get install squashfs-tools
# Usage: ./tools/hosttool/ubireadvol.sh output/xx/images/rootfs.ro.img ./rootfs.squashfs 128k 124k ./rootfs

in_file="$1"
out_file="$2"
peb_size="$3"
leb_size="$4"
rootfs_dir="$5"

tmp_file="$out_file.tmp"
block="$tmp_file.0"
leb_block="$tmp_file.1"

log_filter="status=none"
file_cnt=
hdr_k=

rm_ubi_supper()
{
	rm -f $out_file
	dd if=$in_file of=$tmp_file bs=$peb_size skip=2 $log_filter
}

compute_pebs()
{
	peb_k=${peb_size%k}
	leb_k=${leb_size%k}
	file_cnt=$(ls -l $tmp_file | awk '{print $5}')
	file_cnt=$(expr $file_cnt / 1024 / $peb_k - 1)
	hdr_k=$(expr $peb_k - $leb_k)
}

lebs_to_blocks()
{
	dd if=$tmp_file of=$block bs=$peb_size count=1 $log_filter
	dd if=$block of=$out_file bs=1k skip=$hdr_k $log_filter
	rm $block

	for i in $(seq 1 $file_cnt)
	do
		dd if=$tmp_file of=$block bs=$peb_size count=1 skip=$i $log_filter
		dd if=$block of=$leb_block bs=1k skip=$hdr_k $log_filter
		cat $leb_block >> $out_file
    
		rm $block
		rm $leb_block
	done
}

rm_pads()
{
	rm $tmp_file

	pad_size=$(hexdump -s 0x28 -n 4 -e '1/4 "%d"' $out_file)
	pad_size=$(expr $pad_size + 96)
	pad_size=$(expr $pad_size / 4096 + 1)
	pad_size=$(expr $pad_size \* 4096)

	dd if=$out_file of=$tmp_file bs=$pad_size count=1
	mv $tmp_file $out_file
}

rm_ubi_supper
compute_pebs
lebs_to_blocks
rm_pads

if [ -n "$rootfs_dir" ];then
	rm -rf $rootfs_dir
	unsquashfs -d $rootfs_dir $out_file 
fi