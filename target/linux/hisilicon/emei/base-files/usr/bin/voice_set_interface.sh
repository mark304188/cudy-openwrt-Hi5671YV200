#!/bin/sh
source /lib/functions/network.sh

VOIP_FILE=/tmp/voip_wan_ip_list

section_id=$1
[ -z "$section_id" ] && return

device_name=$(uci get network.${section_id}.device)
[ -z "$device_name" ] && return

ipaddr=$(ip -4 addr show dev "$device_name" | awk '/inet / {print $2}' | cut -d/ -f1)
[ -z "$ipaddr" ] && {
    echo "$section_id    0.0.0.0" > $VOIP_FILE
    return
}

mask_addr=$(ifconfig "$device_name" | grep "$ipaddr" | awk '{print $4}' | cut -d':' -f2)
[ -z "$mask_addr" ] && return

network_get_subnet mask "$section_id"
[ -z "$mask" ] && return
subnet_num="${mask#*/}"

network_get_gateway gateway "$section_id"

subnet_addr="$(network_get_subnet_addr $ipaddr $mask_addr)"

ip route flush table voice
voip_addr="$(ip rule | awk '/voice/' | cut -d ' ' -f 2)"
[ -n "$voip_addr" ] && {
    ip rule del from $voip_addr lookup voice
}

[ -n "$gateway" ] && {
    ip route add default via $gateway dev $device_name proto static src $ipaddr metric 1024 table voice
}
ip route add blackhole default metric 8000 table voice
ip route add $subnet_addr/$subnet_num dev $device_name proto static scope link metric 1024 table voice
ip rule add from $ipaddr/32 table voice
#clean conntrack
CONNTRACK_FILE="/proc/net/nf_conntrack"
echo f > ${CONNTRACK_FILE}
#clean lrn
echo 0 > /proc/hsan/cfe/lrn/lrn_flush
echo "$section_id    $ipaddr" > $VOIP_FILE

hi_ipc /home/cmd/voice/adpt/hi_adpt_cfg_wanip -v signalip $ipaddr mediaip $ipaddr ifmname $section_id
