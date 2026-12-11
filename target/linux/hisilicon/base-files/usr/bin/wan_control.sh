#!/bin/sh
source /lib/functions/network.sh

function setup_wan_control {
    nft add table inet filter
    nft add chain inet filter FORWARD '{ type filter hook forward priority filter; policy accept; }'
    nft insert rule inet filter FORWARD oifname "$1" counter drop
    nft insert rule inet filter FORWARD iifname "$1" counter drop
    nft add table bridge filter
    nft add chain bridge filter FORWARD '{ type filter hook forward priority filter; policy accept; }'
    nft insert rule bridge filter FORWARD oifname "$1" counter drop
    nft insert rule bridge filter FORWARD iifname "$1" counter drop
}

function cleanup_wan_control {
    Ret=$(nft list ruleset | grep FORWARD)
    if [ -z "$Ret" ]; then
        return 0
    fi
    for DEV in $(nft list chain inet filter FORWARD | grep oifname | cut -d'"' -f2); do
        HANDLE1=$(nft -a list chain inet filter FORWARD | grep -E "oifname \"$DEV\" counter.*drop" | head -n 1 | awk '{print $NF}')
        nft delete rule inet filter FORWARD handle "$HANDLE1"
        HANDLE2=$(nft -a list chain inet filter FORWARD | grep -E "iifname \"$DEV\" counter.*drop" | head -n 1 | awk '{print $NF}')
        nft delete rule inet filter FORWARD handle "$HANDLE2"
        HANDLE3=$(nft -a list chain bridge filter FORWARD | grep -E "oifname \"$DEV\" counter.*drop" | head -n 1 | awk '{print $NF}')
        nft delete rule bridge filter FORWARD handle "$HANDLE3"
        HANDLE4=$(nft -a list chain bridge filter FORWARD | grep -E "iifname \"$DEV\" counter.*drop" | head -n 1 | awk '{print $NF}')
        nft delete rule bridge filter FORWARD handle "$HANDLE4"
    done
}

function wan_control {
    for WAN_IFACE in $(uci show network | grep "br_enable='0'" | cut -d'.' -f2); do
        network_get_physdev WAN_DEVICE $WAN_IFACE
        setup_wan_control $WAN_DEVICE
    done
}

function wan_control {
    for WAN_IFACE in $(uci show network | grep "br_enable='0'" | cut -d'.' -f2); do
        network_get_physdev WAN_DEVICE $WAN_IFACE
        setup_wan_control $WAN_DEVICE
    done
}

cleanup_wan_control

wan_control
