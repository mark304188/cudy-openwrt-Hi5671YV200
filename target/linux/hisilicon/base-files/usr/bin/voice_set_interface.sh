#!/bin/sh

VOIP_FILE=/tmp/voip_wan_ip_list

section_id=$1

[ -z "$section_id"] && return

device_name=$(uci get network.${section_id}.device)

[ -z "$device_name"] && return

ipaddr=$(ip -4 addr show dev "$device_name" | awk '/inet / {print $2}' | cut -d/ -f1)

[ -z "$ipaddr" ] && {
    echo "$section_id    0.0.0.0" > $VOIP_FILE
    return
}

echo "$section_id    $ipaddr" > $VOIP_FILE
hi_ipc /home/cmd/voice/adpt/hi_adpt_cfg_wanip -v signalip $ipaddr mediaip $ipaddr ifmname $section_id