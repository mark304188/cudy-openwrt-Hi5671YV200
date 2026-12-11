#!/bin/sh
source /lib/functions/network.sh

function ip6tables_setup_nptv6 {
    local LAN_PFX=$1
    local WAN_PFX=$2
    local WAN_DEVIVE=$3
    
    ip6tables -w -t mangle -A NPTv6_OUT_$WAN_DEVIVE -s $LAN_PFX -o $WAN_DEVIVE -j SNPT --src-pfx $LAN_PFX --dst-pfx $WAN_PFX
    ip6tables -w -t mangle -A NPTv6_IN_$WAN_DEVIVE  -d $WAN_PFX -i $WAN_DEVIVE -j DNPT --src-pfx $WAN_PFX --dst-pfx $LAN_PFX
    ip6tables -w -A NPTv6_DOWN_$WAN_DEVIVE -d $LAN_PFX -i $WAN_DEVIVE -j ACCEPT
}

function ip6tables_create_nptv6 {
    local WAN_DEVIVE=$1
    
    ip6tables -w -t mangle -N NPTv6_IN_$WAN_DEVIVE
    ip6tables -w -t mangle -A PREROUTING -i $WAN_DEVIVE -j NPTv6_IN_$WAN_DEVIVE
    
    ip6tables -w -t mangle -N NPTv6_OUT_$WAN_DEVIVE
    ip6tables -w -t mangle -A POSTROUTING -o $WAN_DEVIVE -j NPTv6_OUT_$WAN_DEVIVE
    
    ip6tables -w -N NPTv6_DOWN_$WAN_DEVIVE
    ip6tables -w -A FORWARD -i $WAN_DEVIVE -j NPTv6_DOWN_$WAN_DEVIVE
}

function ip6tables_clear_nptv6 {

    for WAN_DEVIVE in  $(nft list chains | grep 'NPTv6_OUT_' | awk '{print $2}'|  sed 's/.*NPTv6_OUT_\(.*\)/\1/'); do
      ip6tables -w -t mangle -F NPTv6_IN_$WAN_DEVIVE
      ip6tables -w -t mangle -D PREROUTING -i $WAN_DEVIVE -j NPTv6_IN_$WAN_DEVIVE
      ip6tables -w -t mangle -X NPTv6_IN_$WAN_DEVIVE
      
      ip6tables -w -t mangle -F NPTv6_OUT_$WAN_DEVIVE
      ip6tables -w -t mangle -D POSTROUTING -o $WAN_DEVIVE -j NPTv6_OUT_$WAN_DEVIVE
      ip6tables -w -t mangle -X NPTv6_OUT_$WAN_DEVIVE
      
      ip6tables -w -D FORWARD -i $WAN_DEVIVE -j NPTv6_DOWN_$WAN_DEVIVE
      ip6tables -w -X NPTv6_DOWN_$WAN_DEVIVE
      
      nft delete chain ip6 filter NPTv6_DOWN_$WAN_DEVIVE
    done
}

function ip6tables_wan_nptv6 {
    local LAN_PFX=$1

    for WAN_IFACE in $(uci show network | grep  'dest_prefix' | awk -F'[.]' '{print $2}'); do
        network_get_prefixes WAN_PFX $WAN_IFACE IDX
        if [ "$IDX" -ne 1 ]; then
            continue
        fi

        if [ "$LAN_PFX" == "$WAN_PFX" ]; then
            continue
        fi

        network_get_device WAN_DEVIVE $WAN_IFACE
        ip6tables_create_nptv6 $WAN_DEVIVE
        ip6tables_setup_nptv6 $LAN_PFX $WAN_PFX $WAN_DEVIVE

    done
}

ip6tables_clear_nptv6

for LAN_IFACE in $(uci show network | grep  'src_prefix' | awk -F'[.]' '{print $2}'); do
    network_get_prefixassignment LAN_PFX $LAN_IFACE IDX
    if [ "$IDX" -ne 1 ]; then
        continue
    fi
    ip6tables_wan_nptv6 $LAN_PFX
done