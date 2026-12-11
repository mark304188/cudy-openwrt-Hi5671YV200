#!/bin/sh
. /lib/netifd/wireless/mac80211.sh

append DRIVERS "mac80211"

lookup_phy() {
	[ -n "$phy" ] && {
		[ -d /sys/class/ieee80211/$phy ] && return
	}

	local devpath
	config_get devpath "$device" path
	[ -n "$devpath" ] && {
		phy="$(iwinfo nl80211 phyname "path=$devpath")"
		[ -n "$phy" ] && return
	}

	local macaddr="$(config_get "$device" macaddr | tr 'A-Z' 'a-z')"
	[ -n "$macaddr" ] && {
		for _phy in /sys/class/ieee80211/*; do
			[ -e "$_phy" ] || continue

			[ "$macaddr" = "$(cat ${_phy}/macaddress)" ] || continue
			phy="${_phy##*/}"
			return
		done
	}
	phy=
	return
}

find_mac80211_phy() {
	local device="$1"

	config_get phy "$device" phy
	lookup_phy
	[ -n "$phy" -a -d "/sys/class/ieee80211/$phy" ] || {
		echo "PHY for wifi device $1 not found"
		return 1
	}
	config_set "$device" phy "$phy"

	config_get macaddr "$device" macaddr
	[ -z "$macaddr" ] && {
		config_set "$device" macaddr "$(cat /sys/class/ieee80211/${phy}/macaddress)"
	}

	return 0
}

check_mac80211_device() {
	config_get phy "$1" phy
	[ -z "$phy" ] && {
		find_mac80211_phy "$1" >/dev/null || return 0
		config_get phy "$1" phy
	}
	[ "$phy" = "$dev" ] && found=1
}


__get_band_defaults() {
	local phy="$1"

	( iw phy "$phy" info; echo ) | awk '
BEGIN {
        bands = ""
}

($1 == "Band" || $1 == "") && band {
        if (channel) {
		mode="NOHT"
		if (ht) mode="HT20"
		if (vht && band != "1:") mode="VHT80"
		if (he) mode="HE80"
		if (he && band == "1:") mode="HE20"
                sub("\\[", "", channel)
                sub("\\]", "", channel)
                bands = bands band channel ":" mode " "
        }
        band=""
}

$1 == "Band" {
        band = $2
        channel = ""
	vht = ""
	ht = ""
	he = ""
}

$0 ~ "Capabilities:" {
	ht=1
}

$0 ~ "VHT Capabilities" {
	vht=1
}

$0 ~ "HE Iftypes" {
	he=1
}

$1 == "*" && $3 == "MHz" && $0 !~ /disabled/ && band && !channel {
        channel = $4
}

END {
        print bands
}'
}

get_band_defaults() {
	local phy="$1"

	for c in $(__get_band_defaults "$phy"); do
		local band="${c%%:*}"
		c="${c#*:}"
		local chan="${c%%:*}"
		c="${c#*:}"
		local mode="${c%%:*}"

		case "$band" in
			1) band=2g;;
			2) band=5g;;
			3) band=60g;;
			4) band=6g;;
			*) band="";;
		esac

		[ -n "$band" ] || continue
		[ -n "$mode_band" -a "$band" = "6g" ] && return

		mode_band="$band"
		channel="$chan"
		htmode="$mode"
	done
}

detect_mac80211() {
	devidx=0
	local ssid_suffix="" mac_suffix macaddr
	config_load wireless
	while :; do
		config_get type "radio$devidx" type
		[ -n "$type" ] || break
		devidx=$(($devidx + 1))
	done

	iw reg reload

#	mac_suffix=$(ifconfig "$ifname" | grep HWaddr | awk '{ print $5 }' | awk -F: '{printf $5$6}')

	for _dev in /sys/class/ieee80211/*; do
		[ -e "$_dev" ] || continue

		dev="${_dev##*/}"

		found=0
		config_foreach check_mac80211_device wifi-device
		[ "$found" -gt 0 ] && continue

		mode_band=""
		channel=""
		htmode=""
		ht_capab=""

		get_band_defaults "$dev"

		path="$(iwinfo nl80211 path "$dev")"
		if [ -n "$path" ]; then
			dev_id="set wireless.radio${devidx}.path='$path'"
		else
			dev_id="set wireless.radio${devidx}.macaddr=$(cat /sys/class/ieee80211/${dev}/macaddress)"
		fi

		macaddr=$(cat /sys/class/ieee80211/${dev}/macaddress)
		uci set wireless.radio${devidx}=wifi-device
		uci set wireless.radio${devidx}.type=mac80211
		uci	set wireless.radio${devidx}.country='CN'
		uci	set wireless.radio${devidx}.channel='0'
		uci	set wireless.radio${devidx}.band=${mode_band}
#		uci	set wireless.radio${devidx}.htmode=$htmode
		uci set wireless.radio${devidx}.macaddr="$macaddr"
		uci set wireless.radio${devidx}.txpower='100'
		uci set wireless.radio${devidx}.htbw='auto'
		uci set wireless.radio${devidx}.phy=${dev}
		uci	set wireless.radio${devidx}.maxstanum='64'
		if [ "$devidx" -eq 0 ]; then
			uci set wireless.radio${devidx}.hwmodes='11bgnax'
			uci	set wireless.radio${devidx}.hwmode='11bgnax'
		else
			uci set wireless.radio${devidx}.hwmodes='11anacax'
			uci	set wireless.radio${devidx}.hwmode='11anacax'
		fi

		uci	set wireless.wlan${devidx}0=wifi-iface
		uci	set wireless.wlan${devidx}0.device=radio${devidx}
		uci	set wireless.wlan${devidx}0.network=lan
		uci	set wireless.wlan${devidx}0.mode=ap
		uci	set wireless.wlan${devidx}0.encryption=none
		uci	set wireless.wlan${devidx}0.macfilter=deny
		uci	set wireless.wlan${devidx}0.wps_pbc='1'
		uci	set wireless.wlan${devidx}0.ieee80211k=1
		uci	set wireless.wlan${devidx}0.bss_transition=1
		if [ "$devidx" -eq 0 ]; then
			uci	set wireless.wlan${devidx}0.i18name='2.4G'
			uci	set wireless.wlan${devidx}0.ifname='vap0'
			uci	set wireless.wlan${devidx}0.ssid=Cudy-${mac_suffix}${ssid_suffix}
		else
			uci	set wireless.wlan${devidx}0.i18name='5G'
			uci	set wireless.wlan${devidx}0.ifname='vap8'
			uci	set wireless.wlan${devidx}0.ssid=Cudy-5G-${mac_suffix}${ssid_suffix}
		fi

		uci	set wireless.wlan${devidx}1=wifi-iface
		uci	set wireless.wlan${devidx}1.device=radio${devidx}
		uci	set wireless.wlan${devidx}1.network=lan
		uci	set wireless.wlan${devidx}1.mode=sta
		uci	set wireless.wlan${devidx}1.encryption=none
		uci	set wireless.wlan${devidx}1.disabled='1'
		if [ "$devidx" -eq 0 ]; then
			uci	set wireless.wlan${devidx}1.i18name='2.4G'
			uci	set wireless.wlan${devidx}1.ifname='vap1'
			uci	set wireless.wlan${devidx}1.ssid=Cudy-${mac_suffix}
		else
			uci	set wireless.wlan${devidx}1.i18name='5G'
			uci	set wireless.wlan${devidx}1.ifname='vap9'
			uci	set wireless.wlan${devidx}1.ssid=Cudy-5G-${mac_suffix}
		fi

		uci	set wireless.wlan${devidx}2=wifi-iface
		uci	set wireless.wlan${devidx}2.device=radio${devidx}
		uci	set wireless.wlan${devidx}2.network=lan
		uci	set wireless.wlan${devidx}2.mode=ap
		uci	set wireless.wlan${devidx}2.encryption=none
		uci	set wireless.wlan${devidx}2.multissid='1'
		uci	set wireless.wlan${devidx}2.disabled='1'
		if [ "$devidx" -eq 0 ]; then
			uci	set wireless.wlan${devidx}2.i18name='2.4G'
			uci	set wireless.wlan${devidx}2.ifname='vap2'
			uci	set wireless.wlan${devidx}2.ssid=-Cudy-Guest-${mac_suffix}
		else
			uci	set wireless.wlan${devidx}2.i18name='5G'
			uci	set wireless.wlan${devidx}2.ifname='vap10'
			uci	set wireless.wlan${devidx}2.ssid=-Cudy-5G-Guest-${mac_suffix}
		fi

		uci	set wireless.wlan${devidx}3=wifi-iface
		uci	set wireless.wlan${devidx}3.device=radio${devidx}
		uci	set wireless.wlan${devidx}3.network=lan
		uci	set wireless.wlan${devidx}3.mode=ap
		uci	set wireless.wlan${devidx}3.encryption=psk2
		uci	set wireless.wlan${devidx}3.multissid='1'
		uci	set wireless.wlan${devidx}3.disabled='0'
		uci	set wireless.wlan${devidx}3.ssid=$(bdinfo mac | md5sum | awk '{ print $1 }')
		uci	set wireless.wlan${devidx}3.key=$(bdinfo hmac | md5sum | awk '{ print $1 }')
		uci	set wireless.wlan${devidx}3.macfilter=deny
		uci	set wireless.wlan${devidx}3.hidden='1'
		uci	set wireless.wlan${devidx}3.addr4='1'
		if [ "$devidx" -eq 0 ]; then
			uci	set wireless.wlan${devidx}3.i18name='2.4G'
			uci	set wireless.wlan${devidx}3.ifname='vap3'
		else
			uci	set wireless.wlan${devidx}3.i18name='5G'
			uci	set wireless.wlan${devidx}3.ifname='vap11'
		fi

		uci -q commit wireless

		devidx=$(($devidx + 1))
	done
}

scan_mac80211() {
	echo "scan_mac80211" > /dev/kmsg
}

start_mac80211() {
	local vif="$1"
	local device disabled

	stop_mac80211 "$vif"
	config_get_bool disabled "$vif" disabled 0
	[ $disabled -eq 0 ] || continue

	echo "$(date '+%F %X') start $1" > /dev/kmsg
	
	# add start vap
	config_get device "$vif" device
	wdev_prepare_channel "$device"
	drv_mac80211_vap_start "$vif"
	
	return 0
}

stop_mac80211() {
	local vif="$1"
	local ifname mode dev

	echo "$(date '+%F %X') stop $1" > /dev/kmsg

	config_get ifname "$vif" ifname
	config_get mode "$vif" mode
	config_get dev "$vif" device
	
	# add stop vap
	if [ x"$mode" = x"ap" ]; then
		mac80211_vap_cleanup hostapd "$ifname"
	elif [ x"$mode" = x"sta" ]; then
		mac80211_vap_cleanup wpa_supplicant "$ifname"
	else
		mac80211_vap_cleanup none "$ifname"
	fi
	uci -q -P /var/state revert wireless._${dev}

	return 0
}

enable_mac80211() {
	local device="$1"
	local dev
	echo "$(date '+%F %X') enable $1" > /dev/kmsg

	for dev in $DEVICES; do (
		if [ -n "$device" ]; then 
			[ x"$dev" = x"$device" ] && _wdev_handler "mac80211" "setup" "$dev"
		else
			_wdev_handler "mac80211" "setup" "$dev"
		fi
	); done
	
	return 0
}

disable_mac80211() {
	local device="$1"
	local dev
	echo "$(date '+%F %X') disable $1" > /dev/kmsg
	for dev in $DEVICES; do (
		if [ -n "$device" ]; then 
			[ x"$dev" = x"$device" ] && _wdev_handler "mac80211" "teardown" "$dev"
		else
			_wdev_handler "mac80211" "teardown" "$dev"
		fi
	); done
	
	return 0
}

# $1: radio
wdev_prepare_channel() {
	local dev="$1"
	
	config_get channel "$dev" channel
	config_get hwmode "$dev" hwmode

	auto_channel=0
	enable_ht=0
	htmode=
	hwmode="${hwmode##11}"

	case "$channel" in
		""|0|auto)
			channel=0
			auto_channel=1
		;;
		[0-9]*) ;;
		*)
			wireless_setup_failed "INVALID_CHANNEL"
		;;
	esac

	case "$hwmode" in
		a*)
			hwmode=a
		;;
		b)
			hwmode=b
		;;
		bg*|g*)
			hwmode=g
			if [ "$channel" -eq 14 ]; then
				hwmode=b
			fi
		;;
		ad*)
			hwmode=ad
		;;
		*)
			if [ "$channel" -gt 14 ]; then
				hwmode=a
			elif [ "$channel" -eq 14 ]; then
				hwmode=b
			else
				hwmode=g
			fi
		;;
	esac

	case "$hwmode" in
		*a) band=5g;;
		*ad) band=60g;;
		*b|*g) band=2g;;
	esac
}

# $1: mac80211, $2: cmd, $3: radio, $4: vif
_wdev_handler() {
	wdev_prepare_channel "$3"

	eval "drv_$1_$2 \"$3\" \"$4\""
}