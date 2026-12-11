#!/bin/bash
# make package.
# Copyright Huawei Technologies Co., Ltd. 2022-2024. All rights reserved.

root_dir=$1
cfg_path=$2
mkp_func=$3
shift
shift
shift

set_right()
{
	local path=$1
	local type=$2
	local own_grp=$3
	local mod=$4
	[ -d "$path" -a "$type" == d ] && {
		chown $own_grp $path
		chmod $mod $path
	}

	[ -f "$path" -a "$type" == f ] && {
		chown $own_grp $path
		chmod $mod $path
	}
}

walk_path()
{
	local path=$1
	local recursive=$2
	shift
	shift

	for each in $root_dir/$path
	do
		set_right $each $@
		[ -f "$each" -o "$recursive" != r ] && {
			continue
		}

		[ -h "$each" ] && {
			continue
		}

		local list=$(ls $each)
		for item in $list
		do
			walk_path $path/$item r $@
		done
	done
}

while read line
do
	[ -n "$line" ] && [[ ! "$line" =~ ^\# ]] && {
		walk_path $line
	}
done < $cfg_path

$mkp_func $@
