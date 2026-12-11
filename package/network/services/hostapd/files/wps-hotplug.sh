#!/bin/sh

. /lib/functions.sh
. /usr/share/libubox/jshn.sh

wps_catch_credentials() {
	local ifname ssid encryption key vif
	local found=0
	local vifs="wlan01 wlan11"
	local enable

	ubus -S -t 120 listen wps_credentials | while read creds; do
		json_init
		json_load "$creds"
		json_select wps_credentials || continue
		json_get_vars ifname ssid key encryption
		local ifcname
		for vif in $vifs; do
			config_get ifcname "$vif" ifname
			[ "$ifname" = "$ifcname" ] && {
				config_get_bool disabled "$vif" disabled 0
				[ $disabled = 0 ] || return

				uci set wireless.$vif.ssid=$ssid
				uci set wireless.$vif.key=$key
				uci set wireless.$vif.encryption=$encryption
				ubus -S call uci commit '{"config": "wireless"}'
				ubus -S call uci apply
			}
		done
	done
}

wps_stop_previous() {
	local ifname=$1
	local pid_file=/var/run/wps-$ifname.pid
	local pid

	if [ -f "$pid_file" ]; then
		rm -rf /var/run/wps_state
		pid=$(cat "$pid_file")
		if kill -0 "$pid" 2>/dev/null; then
			echo "Stopping previous instance (ifname: $1, PID: $pid)..." > /dev/console
			kill "$pid"
		fi
		rm -f "$pid_file"
	fi
}

wps_monitor_status() {
	local count=0 ifname=$1
	local pid_file=/var/run/wps-$ifname.pid
	while [ "$count" -lt 130 ]; do
		json_init
		json_load "$(ubus -S call hostapd.$ifname wps_status)"
		json_get_vars pbc_status last_wps_result
		case "$pbc_status:$last_wps_result" in
			Timed-out:*)
				env -i ACTION="wps-timeout" INTERFACE=$ifname /sbin/hotplug-call iface
				break
				;;
			Disabled:Success)
				env -i ACTION="wps-success" INTERFACE=$ifname /sbin/hotplug-call iface
				break
				;;
			Overlap:*)
				env -i ACTION="wps-overlap" INTERFACE=$ifname /sbin/hotplug-call iface
				break
				;;
			Disabled:*|Active:*|*)
				;;
		esac

		count=$(($count + 1))
		sleep 1
	done

	rm -f "$pid_file"
}

wps_pbc_hostapd_config() {
	local iface=$1
	local disabled ifname
	local pid_file

	config_get_bool disabled "$iface" disabled 0
	[ $disabled = 0 ] || return

	config_get_bool wps_pbc "$iface" wps_pbc 0
	[ "$wps_pbc" -gt 0 ] || return

	config_get enc "$iface" encryption "none"
	case "$enc" in
		psk3|psk) return ;;
		*) ;;
	esac

	config_get ifname "$iface" ifname
	wps_stop_previous $ifname

	#use hsan ubus to call wps start
	ubus -S call hostapd.$ifname wps_start
	env -i ACTION="wps-start" /sbin/hotplug-call iface
	pid_file=/var/run/wps-$ifname.pid
	wps_monitor_status $ifname &
	echo $! > "$pid_file"
}

wps_pbc_wpasupplicant_config() {
	local ifaces=$1 iface
	local disabled ifname wps_done=0

	for iface in $ifaces; do
		config_get_bool disabled "$iface" disabled 0
		[ $disabled = 0 ] || return

		config_get ifname "$iface" ifname
		ubus -S call wpa_supplicant.$ifname wps_start && wps_done=1
	done
	[ $wps_done = 0 ] || wps_catch_credentials &
}

if [ "$ACTION" = "pressed" ] && [ "$BUTTON" = "wps" ]; then
	echo "WPS PUSH BUTTON EVENT DETECTED" > /dev/console

	config_load wireless
	ifstatus wan | grep up | grep -q true
	if [ "$?" -eq 0 ]; then
		config_foreach wps_pbc_hostapd_config wifi-iface
	# 出厂状态下的RE机型
	elif [ x"1" = x"$(uci -q get luci.main.wizard)" -o -z "$(uci -q get cmagent.mqtt.admin)" ]; then
		if [ "$(uci -q get system.board.def_type)" == "re" ]; then
			echo "50-wps: wpa_supplicant wps, to do by chamber" > /dev/console
			wps_pbc_wpasupplicant_config "wlan01 wlan11"
		fi
	else
		if [ "$(uci -q get system.board.type)" == "re" ]; then
			# RE机型
			if [ "$(uci -q get system.board.def_type)" == "re" ]; then
				echo "50-wps: wpa_supplicant wps, to do by chamber" > /dev/console
				wps_pbc_wpasupplicant_config "wlan01 wlan11"
			else
				config_foreach wps_pbc_hostapd_config wifi-iface
			fi
		else
			config_foreach wps_pbc_hostapd_config wifi-iface
		fi
	fi
fi

return 0
