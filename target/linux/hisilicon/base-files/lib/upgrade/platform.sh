platform_check_image() {
	upgrade_file=$1
	file_length=$(($(ls -l $upgrade_file | awk '{print $5}')))
    result=$(hi_ipc /home/cmd/upgrade/hi_upgrade_image_check_file -v filename $upgrade_file len $file_length | grep 'succ')
	if [ -z "$result" ]  ; then
		return 1
	else
		return 0
	fi
}

get_upgrade_result() {
	local upgrade_flag=$1
	sleep 1
	local kernel_flag=$(hi_ipc /home/cmd/upgrade/hi_upgrade_flag_get| grep 'flag'|awk '{print $3}')
	if [ $upgrade_flag == $kernel_flag ]  ; then
		echo "upgrade succ"
		exit 0
	fi
	# 查询是否升级成功
	for i in $(seq 0 1 20)
	do
		kernel_flag=$(hi_ipc /home/cmd/upgrade/hi_upgrade_flag_get| grep 'flag'|awk '{print $3}')
		if [ $upgrade_flag == $kernel_flag ]  ; then
			echo "upgrade succ"
			exit 0
		fi
		sleep 1
	done
	echo "upgrade fail"
}

platform_do_upgrade() {
	upgrade_file=$1
	file_length=$(($(ls -l $upgrade_file | awk '{print $5}')))
	kernel_flag=$(hi_ipc /home/cmd/upgrade/hi_upgrade_flag_get| grep 'flag'|awk '{print $3}')

	if [ "$kernel_flag" -eq 0 ]  ; then
		upgrade_flag=1;
	else
		upgrade_flag=0;
	fi
	echo "file len $file_length"
	echo "now kernel flag $kernel_flag"
	echo "upgrade flag $upgrade_flag"
	result=$(hi_ipc /home/cmd/upgrade/hi_upgrade_image_write_file -v flag $upgrade_flag filename $upgrade_file len $file_length crc 0 | grep 'succ')
	[[ "" = "$result" ]] && {
		echo "run hi_upgrade_image_write_file fail"
		exit
	}

	get_upgrade_result $upgrade_flag
}
