#!/bin/sh

wgw_prefix=$(uci show arplist 2>/dev/null | grep =arprule | awk -F'=' '{print $1}')

nft delete table arp arplist 2>/dev/null

if [ -z "${wgw_prefix}" ]; then
    logger "No arp rules exist"
    exit 0
fi

nft add table arp arplist
nft 'add chain arp arplist ipt { type filter hook input priority 0 ; policy accept; }'
nft 'add chain arp arplist opt { type filter hook output priority 0 ; policy accept; }'

for element in ${wgw_prefix}
do
    wgw_ip=$(uci show ${element}.ip | awk -F'=' '{print $2}' | sed "s/'//g")
    wgw_mac=$(uci show ${element}.mac | awk -F'=' '{print $2}' | sed "s/'//g")

    nft add rule arp arplist ipt arp saddr ip != ${wgw_ip} arp saddr ether ${wgw_mac} counter drop\;
    nft add rule arp arplist ipt arp saddr ip ${wgw_ip} arp saddr ether != ${wgw_mac} counter drop\;

    nft add rule arp arplist opt arp daddr ip != ${wgw_ip} arp daddr ether ${wgw_mac} counter drop\;
    nft add rule arp arplist opt arp daddr ip ${wgw_ip} arp daddr ether != ${wgw_mac} counter drop\;

    logger "Add arp rules to nftables: ip:${wgw_ip} mac:${wgw_mac}"
done 

exit 0
