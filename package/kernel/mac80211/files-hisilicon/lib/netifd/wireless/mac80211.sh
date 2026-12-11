#!/bin/sh
. /lib/netifd/netifd-wireless.sh
. /lib/netifd/hostapd.sh

#init_wireless_driver "$@"

MP_CONFIG_INT="mesh_retry_timeout mesh_confirm_timeout mesh_holding_timeout mesh_max_peer_links
	       mesh_max_retries mesh_ttl mesh_element_ttl mesh_hwmp_max_preq_retries
	       mesh_path_refresh_time mesh_min_discovery_timeout mesh_hwmp_active_path_timeout
	       mesh_hwmp_preq_min_interval mesh_hwmp_net_diameter_traversal_time mesh_hwmp_rootmode
	       mesh_hwmp_rann_interval mesh_gate_announcements mesh_sync_offset_max_neighor
	       mesh_rssi_threshold mesh_hwmp_active_path_to_root_timeout mesh_hwmp_root_interval
	       mesh_hwmp_confirmation_interval mesh_awake_window mesh_plink_timeout"
MP_CONFIG_BOOL="mesh_auto_open_plinks mesh_fwding"
MP_CONFIG_STRING="mesh_power_mode"

NEWAPLIST=
OLDAPLIST=
NEWSPLIST=
OLDSPLIST=
NEWUMLIST=
OLDUMLIST=

drv_mac80211_init_device_config() {
	hostapd_common_add_device_config

	config_add_string path phy 'macaddr:macaddr'
	config_add_string tx_burst
	config_add_string distance
	config_add_int beacon_int chanbw frag rts
	config_add_int rxantenna txantenna antenna_gain txpower
	config_add_boolean noscan ht_coex acs_exclude_dfs
	config_add_array ht_capab
	config_add_array channels
	config_add_array scan_list
	config_add_boolean \
		rxldpc \
		short_gi_80 \
		short_gi_160 \
		tx_stbc_2by1 \
		su_beamformer \
		su_beamformee \
		mu_beamformer \
		mu_beamformee \
		he_su_beamformer \
		he_su_beamformee \
		he_mu_beamformer \
		vht_txop_ps \
		htc_vht \
		rx_antenna_pattern \
		tx_antenna_pattern \
		he_spr_sr_control \
		he_twt_required
	config_add_int \
		beamformer_antennas \
		beamformee_antennas \
		vht_max_a_mpdu_len_exp \
		vht_max_mpdu \
		vht_link_adapt \
		vht160 \
		rx_stbc \
		tx_stbc \
		he_bss_color \
		he_spr_non_srg_obss_pd_max_offset
	config_add_boolean \
		ldpc \
		greenfield \
		short_gi_20 \
		short_gi_40 \
		max_amsdu \
		dsss_cck_40
}

drv_mac80211_init_iface_config() {
	hostapd_common_add_bss_config

	config_add_string 'macaddr:macaddr' ifname

	config_add_boolean wds powersave enable
	config_add_string wds_bridge
	config_add_int maxassoc
	config_add_int max_listen_int
	config_add_int dtim_period
	config_add_int start_disabled
	config_add_int duration_time

	# mesh
	config_add_string mesh_id
	config_add_int $MP_CONFIG_INT
	config_add_boolean $MP_CONFIG_BOOL
	config_add_string $MP_CONFIG_STRING
}

mac80211_add_capabilities() {
	local __var="$1"; shift
	local __mask="$1"; shift
	local __out= oifs

	oifs="$IFS"
	IFS=:
	for capab in "$@"; do
		set -- $capab

		[ "$(($4))" -gt 0 ] || continue
		[ "$(($__mask & $2))" -eq "$((${3:-$2}))" ] || continue
		__out="$__out[$1]"
	done
	IFS="$oifs"

	export -n -- "$__var=$__out"
}

mac80211_add_he_capabilities() {
	local __out= oifs

	oifs="$IFS"
	IFS=:
	for capab in "$@"; do
		set -- $capab
		[ "$(($4))" -gt 0 ] || continue
		[ "$(((0x$2) & $3))" -gt 0 ] || {
			eval "$1=0"
			continue
		}
		append base_cfg "$1=1" "$N"
	done
	IFS="$oifs"
}

mac80211_hostapd_setup_base() {
	local phy="$1"
	local dev="$2"
	local country

	config_get country "$dev" country
	[ "$auto_channel" -gt 0 ] && {
		#channel=acs_survey
		if [ "$band" = "2g" ]; then
			channel=6;
		else
			channel=36;
			[ "$country" = "BZ" ] && channel=149
		fi
	}

	[ "$auto_channel" -gt 0 ] && acs_exclude_dfs=1
	[ -n "$acs_exclude_dfs" ] && [ "$acs_exclude_dfs" -gt 0 ] && [ "$band" = "5g" ] &&
		append base_cfg "acs_exclude_dfs=1" "$N"

	local ht_coex legacy_rates
	local channel_list ht20=0 ht80=0 ht160=0

	config_get legacy_rates "$dev" legacy_rates 0
	config_set "$dev" legacy_rates "$legacy_rates"
	
	[ "$auto_channel" = 0 ] && [ -z "$channel_list" ] && \
		channel_list="$channel"

	config_get noscan "$dev" noscan 0
	config_set "$dev" noscan "$noscan"

	[ "$noscan" -gt 0 ] && hostapd_noscan=1
	[ "$tx_burst" = 0 ] && tx_burst=

	chan_ofs=0
	[ "$band" = "6g" ] && chan_ofs=1

	ieee80211n=1
	ht_capab=
	case "$htmode" in
		VHT20|HT20|HE20) 
			ht20=1
		;;
		HT40*|VHT40|VHT80|VHT160|HE40|HE80|HE160)
			case "$hwmode" in
				a)
					case "$(( (($channel / 4) + $chan_ofs) % 2 ))" in
						1) ht_capab="[HT40+]";;
						0) ht_capab="[HT40-]";;
					esac
				;;
				*)
					case "$htmode" in
						HT40+) ht_capab="[HT40+]";;
						HT40-) ht_capab="[HT40-]";;
						*)
							if [ "$channel" -lt 6 ]; then
								ht_capab="[HT40+]"
							else
								ht_capab="[HT40-]"
							fi
						;;
					esac
				;;
			esac
			[ "$auto_channel" -gt 0 ] && ht_capab="[HT40+]"
		;;
		*) ieee80211n= ;;
	esac

	echo "hostapd_setup: channel=$channel, htmode=$htmode, hwmode=$hwmode, ht_capab=$ht_capab."  > /dev/kmsg
	[ -n "$ieee80211n" ] && {
		append base_cfg "ieee80211n=1" "$N"

		config_get ht_coex "$dev" ht_coex 0
		config_set "$dev" ht_coex "$ht_coex"
		append base_cfg "ht_coex=$ht_coex" "$N"

		config_get ldpc "$dev" ldpc 1
		config_set "$dev" ldpc "$ldpc"
		config_get greenfield "$dev" greenfield 0
		config_set "$dev" greenfield "$greenfield"
		config_get short_gi_20 "$dev" short_gi_20 1
		config_set "$dev" short_gi_20 "$short_gi_20"
		[ "$ht20" -eq 0 ] && {
			config_get short_gi_40 "$dev" short_gi_40 1
			config_set "$dev" short_gi_40 "$short_gi_40"
		}
		config_get tx_stbc "$dev" tx_stbc 1
		config_set "$dev" tx_stbc "$tx_stbc"
		config_get rx_stbc "$dev" rx_stbc 3
		config_set "$dev" rx_stbc "$rx_stbc"
		config_get max_amsdu "$dev" max_amsdu 1
		config_set "$dev" max_amsdu "$max_amsdu"
		config_get dsss_cck_40 "$dev" dsss_cck_40 1
		config_set "$dev" dsss_cck_40 "$dsss_cck_40"

		ht_cap_mask=0
		for cap in $(iw phy "$phy" info | grep 'Capabilities:' | cut -d: -f2); do
			ht_cap_mask="$(($ht_cap_mask | $cap))"
		done

		cap_rx_stbc=$((($ht_cap_mask >> 8) & 3))
		[ "$rx_stbc" -lt "$cap_rx_stbc" ] && cap_rx_stbc="$rx_stbc"
		ht_cap_mask="$(( ($ht_cap_mask & ~(0x300)) | ($cap_rx_stbc << 8) ))"

		mac80211_add_capabilities ht_capab_flags $ht_cap_mask \
			LDPC:0x1::$ldpc \
			GF:0x10::$greenfield \
			SHORT-GI-20:0x20::$short_gi_20 \
			SHORT-GI-40:0x40::$short_gi_40 \
			TX-STBC:0x80::$tx_stbc \
			RX-STBC1:0x300:0x100:1 \
			RX-STBC12:0x300:0x200:1 \
			RX-STBC123:0x300:0x300:1 \
			MAX-AMSDU-7935:0x800::$max_amsdu \
			DSSS_CCK-40:0x1000::$dsss_cck_40

		ht_capab="$ht_capab$ht_capab_flags"
		[ -n "$ht_capab" ] && append base_cfg "ht_capab=$ht_capab" "$N"
	}

	# 802.11ac
	enable_ac=0
	vht_oper_chwidth=0
	vht_center_seg0=
	vht_capab_enable_vht=0

	idx="$channel"
	case "$htmode" in
		HT20|HT40*)
			if [ "$legacy_rates" -eq 1 ]; then
				enable_ac=1
			fi
		;;
		VHT20|HE20) enable_ac=1;;
		VHT40|HE40)
			case "$(( (($channel / 4) + $chan_ofs) % 2 ))" in
				1) idx=$(($channel + 2));;
				0) idx=$(($channel - 2));;
			esac
			enable_ac=1
			vht_center_seg0=$idx
			vht_capab_enable_vht=1
		;;
		VHT80|HE80)
			case "$(( (($channel / 4) + $chan_ofs) % 4 ))" in
				1) idx=$(($channel + 6));;
				2) idx=$(($channel + 2));;
				3) idx=$(($channel - 2));;
				0) idx=$(($channel - 6));;
			esac
			enable_ac=1
			vht_oper_chwidth=1
			vht_center_seg0=$idx
			ht80=1
		;;
		VHT160|HE160)
			if [ "$band" = "6g" ]; then
				case "$channel" in
					1|5|9|13|17|21|25|29) idx=15;;
					33|37|41|45|49|53|57|61) idx=47;;
					65|69|73|77|81|85|89|93) idx=79;;
					97|101|105|109|113|117|121|125) idx=111;;
					129|133|137|141|145|149|153|157) idx=143;;
					161|165|169|173|177|181|185|189) idx=175;;
					193|197|201|205|209|213|217|221) idx=207;;
				esac
			else
				case "$channel" in
					36|40|44|48|52|56|60|64) idx=50;;
					100|104|108|112|116|120|124|128) idx=114;;
					149|153|157|161|165|169|173|177) idx=163;;
				esac
			fi
			enable_ac=1
			vht_oper_chwidth=2
			vht_center_seg0=$idx
			ht80=1
			ht160=1
		;;
	esac
	[ "$band" = "6g" ] && {
		op_class=
		case "$htmode" in
			HE20) op_class=131;;
			HE*) op_class=$((132 + $vht_oper_chwidth))
		esac
		[ -n "$op_class" ] && append base_cfg "op_class=$op_class" "$N"
	}

	if [ "$hwmode" = "g" -a "$enable_ac" != "0" ]; then
		append base_cfg "ieee80211ac=1" "$N"
		[ "$auto_channel" -gt 0 ] && vht_capab_enable_vht=1
		[ "$vht_capab_enable_vht" = "1" ] && {
			vht_capab="[VHT20]"
			if [ "$ht20" -eq 0 ]; then
				if [ "$channel" -lt 6 ]; then
					vht_capab="$vht_capab[VHT40+]"
				else
					vht_capab="$vht_capab[VHT40-]"
				fi
			fi
			append base_cfg "vht_capab=$vht_capab" "$N"
		}
	fi

	if [ "$hwmode" = "a" -a "$enable_ac" != "0" ]; then
		config_get tx_burst "$dev" tx_burst 2.0
		config_set "$dev" tx_burst "$tx_burst"
		config_get rxldpc "$dev" rxldpc 1
		config_set "$dev" rxldpc "$rxldpc"
		[ "$ht80" -eq 1 ] && {
			config_get short_gi_80 "$dev" short_gi_80 1
			config_set "$dev" short_gi_80 "$short_gi_80"
		}

		[ "$ht160" -eq 1 ] && {
			config_get short_gi_160 "$dev" short_gi_160 1
			config_set "$dev" short_gi_160 "$short_gi_160"
		}
		
		config_get tx_stbc_2by1 "$dev" tx_stbc_2by1 1
		config_set "$dev" tx_stbc_2by1 "$tx_stbc_2by1"
		config_get su_beamformer "$dev" su_beamformer 1
		config_set "$dev" su_beamformer "$su_beamformer"
		config_get su_beamformee "$dev" su_beamformee 1
		config_set "$dev" su_beamformee "$su_beamformee"
		config_get mu_beamformer "$dev" mu_beamformer 1
		config_set "$dev" mu_beamformer "$mu_beamformer"
		config_get mu_beamformee "$dev" mu_beamformee 1
		config_set "$dev" mu_beamformee "$mu_beamformee"
		config_get vht_txop_ps "$dev" vht_txop_ps 1
		config_set "$dev" vht_txop_ps "$vht_txop_ps"
		config_get htc_vht "$dev" htc_vht 1
		config_set "$dev" htc_vht "$htc_vht"
		config_get beamformee_antennas "$dev" beamformee_antennas 4
		config_set "$dev" beamformee_antennas "$beamformee_antennas"
		config_get beamformer_antennas "$dev" beamformer_antennas 4
		config_set "$dev" beamformer_antennas "$beamformer_antennas"
		config_get rx_antenna_pattern "$dev" rx_antenna_pattern 1
		config_set "$dev" rx_antenna_pattern "$rx_antenna_pattern"
		config_get tx_antenna_pattern "$dev" tx_antenna_pattern 1
		config_set "$dev" tx_antenna_pattern "$tx_antenna_pattern"
		config_get vht_max_a_mpdu_len_exp "$dev" vht_max_a_mpdu_len_exp 7
		config_set "$dev" vht_max_a_mpdu_len_exp "$vht_max_a_mpdu_len_exp"
		config_get vht_max_mpdu "$dev" vht_max_mpdu 11454
		config_set "$dev" vht_max_mpdu "$vht_max_mpdu"
		config_get rx_stbc "$dev" rx_stbc 4
		config_set "$dev" rx_stbc "$rx_stbc"
		config_get vht_link_adapt "$dev" vht_link_adapt 3
		config_set "$dev" vht_link_adapt "$vht_link_adapt"
		[ "$ht160" -eq 1 ] && {
			config_get vht160 "$dev" vht160 2
			config_set "$dev" vht160 "$vht160"
		}

		append base_cfg "ieee80211ac=1" "$N"
		vht_cap=0
		for cap in $(iw phy "$phy" info | awk -F "[()]" '/VHT Capabilities/ { print $2 }'); do
			vht_cap="$(($vht_cap | $cap))"
		done

		append base_cfg "vht_oper_chwidth=$vht_oper_chwidth" "$N"
		append base_cfg "vht_oper_centr_freq_seg0_idx=$vht_center_seg0" "$N"

		cap_rx_stbc=$((($vht_cap >> 8) & 7))
		[ "$rx_stbc" -lt "$cap_rx_stbc" ] && cap_rx_stbc="$rx_stbc"
		vht_cap="$(( ($vht_cap & ~(0x700)) | ($cap_rx_stbc << 8) ))"

		mac80211_add_capabilities vht_capab $vht_cap \
			RXLDPC:0x10::$rxldpc \
			SHORT-GI-80:0x20::$short_gi_80 \
			SHORT-GI-160:0x40::$short_gi_160 \
			TX-STBC-2BY1:0x80::$tx_stbc_2by1 \
			SU-BEAMFORMER:0x800::$su_beamformer \
			SU-BEAMFORMEE:0x1000::$su_beamformee \
			MU-BEAMFORMER:0x80000::$mu_beamformer \
			MU-BEAMFORMEE:0x100000::$mu_beamformee \
			VHT-TXOP-PS:0x200000::$vht_txop_ps \
			HTC-VHT:0x400000::$htc_vht \
			RX-ANTENNA-PATTERN:0x10000000::$rx_antenna_pattern \
			TX-ANTENNA-PATTERN:0x20000000::$tx_antenna_pattern \
			RX-STBC-1:0x700:0x100:1 \
			RX-STBC-12:0x700:0x200:1 \
			RX-STBC-123:0x700:0x300:1 \
			RX-STBC-1234:0x700:0x400:1 \

		# supported Channel widths
		vht160_hw=0
		[ "$(($vht_cap & 12))" -eq 4 -a 1 -le "$vht160" ] && \
			vht160_hw=1
		[ "$(($vht_cap & 12))" -eq 8 -a 2 -le "$vht160" ] && \
			vht160_hw=2
		[ "$vht160_hw" = 1 ] && vht_capab="$vht_capab[VHT160]"
		[ "$vht160_hw" = 2 ] && vht_capab="$vht_capab[VHT160-80PLUS80]"

		[ -n "$vht_capab" ] && append base_cfg "vht_capab=$vht_capab" "$N"
	fi

	# 802.11ax
	enable_ax=0
	case "$htmode" in
		HE*) enable_ax=1 ;;
	esac

	if [ "$enable_ax" != "0" ]; then
		append base_cfg "ieee80211ax=1" "$N"
		[ "$hwmode" = "g" ] && {
			append base_cfg "he_oper_chwidth=$vht_oper_chwidth" "$N"
		}
		[ "$hwmode" = "a" ] && {
			append base_cfg "he_oper_chwidth=$vht_oper_chwidth" "$N"
			append base_cfg "he_oper_centr_freq_seg0_idx=$vht_center_seg0" "$N"
		}

	fi

	hostapd_prepare_device_config "$hostapd_conf_file" nl80211 "$dev"
	cat >> "$hostapd_conf_file" <<EOF
${channel:+channel=$channel}
${channel_list:+chanlist=$channel_list}
${hostapd_noscan:+noscan=1}
${tx_burst:+tx_queue_data2_burst=$tx_burst}
$base_cfg

EOF

	radio_md5sum=$(md5sum $hostapd_conf_file | cut -d" " -f1)
	echo "radio_config_id=${radio_md5sum}" >> $hostapd_conf_file
}

mac80211_hostapd_setup_bss() {
	local phy="$1"
	local vif="$2" ifname
	local macaddr="$3"
	local type="$4"
	local wds wds_bridge dtim_period max_listen_int start_disabled

	config_get ifname "$vif" ifname
	hostapd_cfg=
	append hostapd_cfg "$type=$ifname" "$N"

	hostapd_set_bss_options hostapd_cfg "$phy" "$vif" || return 1
	
	config_get wds "$vif" addr4 0
	config_get start_disabled "$vif" start_disabled 0
	
	config_get wds_bridge "$vif" wds_bridge
	config_get dtim_period "$vif" dtim_period
	config_get max_listen_int "$vif" max_listen_int

	[ "$wds" -gt 0 ] && {
		append hostapd_cfg "wds_sta=1" "$N"
		[ -n "$wds_bridge" ] && append hostapd_cfg "wds_bridge=$wds_bridge" "$N"
	}
	[ "$start_disabled" -eq 1 ] && append hostapd_cfg "start_disabled=1" "$N"

	cat >> /var/run/hostapd-$ifname.conf <<EOF
$hostapd_cfg
bssid=$macaddr
${dtim_period:+dtim_period=$dtim_period}
${max_listen_int:+max_listen_interval=$max_listen_int}
EOF
}

mac80211_get_addr() {
	local phy="$1"
	local idx="$(($2 + 1))"

	head -n $idx /sys/class/ieee80211/${phy}/addresses | tail -n1
}

mac80211_generate_mac() {
	local phy="$1"
	local id="${macidx:-0}"

	local ref="$(cat /sys/class/ieee80211/${phy}/macaddress)"
	local mask="$(cat /sys/class/ieee80211/${phy}/address_mask)"

	[ "$mask" = "00:00:00:00:00:00" ] && {
		mask="ff:ff:ff:ff:ff:ff";

		[ "$(wc -l < /sys/class/ieee80211/${phy}/addresses)" -gt $id ] && {
			addr="$(mac80211_get_addr "$phy" "$id")"
			[ -n "$addr" ] && {
				echo "$addr"
				return
			}
		}
	}

	local oIFS="$IFS"; IFS=":"; set -- $mask; IFS="$oIFS"

	local mask1=$1
	local mask6=$6

	local oIFS="$IFS"; IFS=":"; set -- $ref; IFS="$oIFS"

	macidx=$(($id + 1))
	[ "$((0x$mask1))" -gt 0 ] && {
		b1="0x$1"
		[ "$id" -gt 0 ] && \
			b1=$(($b1 ^ ((($id - !($b1 & 2)) << 2)) | 0x2))
		printf "%02x:%s:%s:%s:%s:%s" $b1 $2 $3 $4 $5 $6
		return
	}

	[ "$((0x$mask6))" -lt 255 ] && {
		printf "%s:%s:%s:%s:%s:%02x" $1 $2 $3 $4 $5 $(( 0x$6 ^ $id ))
		return
	}

	off2=$(( (0x$6 + $id) / 0x100 ))
	printf "%s:%s:%s:%s:%02x:%02x" \
		$1 $2 $3 $4 \
		$(( (0x$5 + $off2) % 0x100 )) \
		$(( (0x$6 + $id) % 0x100 ))
}

mac80211_generate_vap_mac() {
	local id="$1"
	local mac=$2

	[ -z "$mac" ] && {
		mac=$(bdinfo mac)
		mac=${mac:0:2}:${mac:2:2}:${mac:4:2}:${mac:6:2}:${mac:8:2}:${mac:10:2}
	}

	if [ -z "$mac" ]; then
		return;
	fi
	
	# generate vap mac by gateway_mac: get the fifth mac number plus mac index
	num_0=`echo $mac | awk -F: '{print $1}'`
	num_0=${num_0:-00}
	num_0="0x$num_0"
	[ "$id" -gt 0 ] && {
		id=$(((id - 1) << 2))
		id=$((id + 2)) #set local admin bit
	}
	res=$(($num_0 + $id))
	if [ $res -gt 255 ]; then
		res=$(($res - 256))
	fi

	echo "$(printf '%02x\n' $res)${mac:2:17}"
}

find_phy() {
	[ -n "$phy" -a -d /sys/class/ieee80211/$phy ] && return 0
	[ -n "$path" ] && {
		phy="$(iwinfo nl80211 phyname "path=$path")"
		[ -n "$phy" ] && return 0
	}
	[ -n "$macaddr" ] && {
		for phy in $(ls /sys/class/ieee80211 2>/dev/null); do
			grep -i -q "$macaddr" "/sys/class/ieee80211/${phy}/macaddress" && return 0
		done
	}
	return 1
}

mac80211_check_ap() {
	has_ap=1
}

mac80211_iw_interface_add() {
	local phy="$1"
	local ifname="$2"
	local type="$3"
	local wds_flag="wds_flag_$ifname"
	local board_name=$(cat /proc/device-tree/board_name)
	local wds
	local rc

	eval wds='$'$wds_flag
	echo "Create VAP: ifname=$ifname, type=$type, band=$band, wds=$wds." > /dev/kmsg

	if [ "$board_name" = "g5" ]; then
		if [ "$band" = "2g" ]; then
			echo "Hisilicon0 create $ifname $type" > /sys/hisys/hipriv
		else
			echo "Hisilicon1 create $ifname $type" > /sys/hisys/hipriv
		fi
	else
		echo "Hisilicon0 create $ifname $type $band" > /sys/hisys/hipriv
	fi
	rc="$?"

	[ "$rc" != 0 ] && {
		echo "mac80211_iw_interface_add: Failed to create interface $ifname" > /dev/kmsg
		return $rc
	}

	[ "$wds" -gt 0 ] && {
		if [ "$type" = "ap" ]; then
			echo "$ifname wds_vap_mode 1" > /sys/hisys/hipriv
		else
			echo "$ifname wds_vap_mode 2" > /sys/hisys/hipriv
		fi
	}
	return 0
}

mac80211_iw_interface_del() {
	local ifname="$1"
	local rc

	echo "Delete VAP: ifname=$ifname." > /dev/kmsg
	echo "$ifname destroy" > /sys/hisys/hipriv
	rc="$?"

	[ "$rc" != 0 ] && echo "Failed to destroy interface $ifname" > /dev/kmsg
	return $rc
}

mac80211_prepare_vif() {
	local vif="$1" mode dev phy enable wpa_psk_file vlan_file
	config_get ifname "$vif" ifname
	config_get dev "$vif" device
	config_get phy "$dev" phy

	[ -n "$ifname" ] && {
		if_idx=${ifname#vap}
		[ "$band" = "5g" ] || if_idx=$((if_idx+1))
	}
	[ "$band" = "5g" ] && if_idx=$(($if_idx - 8))

	config_get wds "$vif" addr4 0
	config_get powersave "$vif" powersave 0
	config_set "$vif" powersave "$powersave"
	config_get enable "$vif" disabled 0
	enable=$((!enable))
	config_get mode "$vif" mode

	# sta mode isn't care.
	[ "$enable" = 0 -a "$mode" == "ap" ] && return

	config_get macaddr "$dev" macaddr
	if [ -z "$macaddr" ]; then
		macidx=$((if_idx + 4))
		macaddr="$(mac80211_generate_vap_mac $macidx)"
		if [ -z "$macaddr" ]; then
			echo "### mac80211_prepare_vif: macidx=$macidx generate vap mac failed, and default mac generate. ###"
			macaddr="$(mac80211_generate_mac $phy)"
		fi
	else
		macaddr="$(mac80211_generate_vap_mac $if_idx $macaddr)"
	fi
	local v_wds_flag="wds_flag_$ifname"
	eval "$v_wds_flag=$wds"

	[ "$mode" == "ap" ] && {
		# Add radio configuration to VAP
		rm -f /var/run/hostapd-$ifname.conf
		cat $hostapd_conf_file > /var/run/hostapd-$ifname.conf

#		[ -z "$wpa_psk_file" ] && hostapd_set_psk "$ifname"
#		[ -z "$vlan_file" ] && hostapd_set_vlan "$ifname"
	}

	# It is far easier to delete and create the desired interface
	case "$mode" in
		ap)
			# Hostapd will handle recreating the interface and
			# subsequent virtual APs belonging to the same PHY
			type=interface

			mac80211_hostapd_setup_bss "$phy" "$vif" "$macaddr" "$type" || return

			NEWAPLIST="${NEWAPLIST}$ifname "
			[ -n "$hostapd_ctrl" ] || {
				ap_ifname="${ifname}"
				hostapd_ctrl="${hostapd_ctrl:-/var/run/hostapd/$ifname}"
			}
		;;
		sta)
			[ "$enable" = 0 ] || staidx="$(($staidx + 1))"
			if [ "$wds" -gt 0 ]; then
				mac80211_iw_interface_add "$phy" "$ifname" sta || return
			else
				mac80211_iw_interface_add "$phy" "$ifname" psta || return
			fi
		;;
	esac

	if [ "$mode" != "ap" ]; then
		# ALL ap functionality will be passed to hostapd
		# All interfaces must have unique mac addresses
		# which can either be explicitly set in the device
		# section, or automatically generated
		ip link set dev "$ifname" address "$macaddr"
		echo "mac80211_prepare_vif: ifname=$ifname, mode=$mode" > /dev/kmsg
	fi
}

mac80211_setup_supplicant() {
	local dev vif="$1"
	local enable=$2
	local add_sp=0
	config_get dev "$vif" device
	config_get ifname "$vif" ifname
	config_get pyh "$dev" phy
	local spobj="$(ubus -S list | grep wpa_supplicant.${ifname})"

	echo "setup_supplicant: dev=$dev, ifname=$ifname, enable=$enable, wds_sta=$wds_sta" > /dev/kmsg
	[ "$enable" = 0 -a "$wds_sta" -ne 1 ] && {
		ubus call wpa_supplicant.${phy} config_remove "{\"iface\":\"$ifname\"}"
		ip link set dev "$ifname" down
		mac80211_iw_interface_del "$ifname"
		return 0
	}

	wpa_supplicant_prepare_interface "$vif" nl80211 || {
		mac80211_iw_interface_del "$ifname"
		return 1
	}
	if [ "$mode" = "sta" ]; then
		wpa_supplicant_add_network "$vif"
	else
		wpa_supplicant_add_network "$vif" "$freq" "$htmode" "$hostapd_noscan"
	fi

	NEWSPLIST="${NEWSPLIST}$ifname "

	if [ "${NEWAPLIST%% *}" != "${OLDAPLIST%% *}" ]; then
		[ "$spobj" ] && ubus call wpa_supplicant config_remove "{\"iface\":\"$ifname\"}"
		add_sp=1
	fi
	[ -z "$spobj" ] && add_sp=1

	NEW_MD5_SP=$(test -e "${_config}" && md5sum ${_config})
	OLD_MD5_SP=$(uci -q -P /var/state get wireless._${dev}.${ifname}_md5)
	echo "NEW_MD5_SP=$NEW_MD5_SP, OLD_MD5_SP=$OLD_MD5_SP, add_sp:$add_sp, hostapd_ctrl:$hostapd_ctrl" > /dev/kmsg
	if [ "$add_sp" = "1" ]; then
		wpa_supplicant_run "$ifname" "$hostapd_ctrl"
	else
		[ "${NEW_MD5_SP}" == "${OLD_MD5_SP}" ] || ubus call $spobj reload
	fi
	uci -q -P /var/state set wireless._${dev}.${ifname}_md5="${NEW_MD5_SP}"
	return 0
}

mac80211_setup_supplicant_noctl() {
	local enable=$1
	local spobj="$(ubus -S list | grep wpa_supplicant.${ifname})"
	wpa_supplicant_prepare_interface "$vif" nl80211 || {
		iw dev "$ifname" del
		return 1
	}

	wpa_supplicant_add_network "$vif" "$freq" "$htmode" "$hostapd_noscan"

	NEWSPLIST="${NEWSPLIST}$ifname "
	[ "$enable" = 0 ] && {
		ubus call wpa_supplicant config_remove "{\"iface\":\"$ifname\"}"
		ip link set dev "$ifname" down
		return 0
	}
	if [ -z "$spobj" ]; then
		wpa_supplicant_run "$ifname"
	else
		ubus call $spobj reload
	fi
}

mac80211_prepare_iw_htmode() {
	case "$htmode" in
		VHT20|HT20|HE20) iw_htmode=HT20;;
		HT40*|VHT40|VHT160|HE40)
			case "$band" in
				2g)
					case "$htmode" in
						HT40+) iw_htmode="HT40+";;
						HT40-) iw_htmode="HT40-";;
						*)
							if [ "$channel" -lt 6 ]; then
								iw_htmode="HT40+"
							else
								iw_htmode="HT40-"
							fi
						;;
					esac
				;;
				*)
					case "$(( ($channel / 4) % 2 ))" in
						1) iw_htmode="HT40+" ;;
						0) iw_htmode="HT40-";;
					esac
				;;
			esac
			[ "$auto_channel" -gt 0 ] && iw_htmode="HT40+"
		;;
		VHT80|HE80)
			iw_htmode="80MHZ"
		;;
		NONE|NOHT)
			iw_htmode="NOHT"
		;;
		*) iw_htmode="" ;;
	esac
}

mac80211_setup_adhoc() {
	local enable=$1
	json_get_vars bssid ssid key mcast_rate

	NEWUMLIST="${NEWUMLIST}$ifname "

	[ "$enable" = 0 ] && {
		ip link set dev "$ifname" down
		return 0
	}

	keyspec=
	[ "$auth_type" = "wep" ] && {
		set_default key 1
		case "$key" in
			[1234])
				local idx
				for idx in 1 2 3 4; do
					json_get_var ikey "key$idx"

					[ -n "$ikey" ] && {
						ikey="$(($idx - 1)):$(prepare_key_wep "$ikey")"
						[ $idx -eq $key ] && ikey="d:$ikey"
						append keyspec "$ikey"
					}
				done
			;;
			*)
				append keyspec "d:0:$(prepare_key_wep "$key")"
			;;
		esac
	}

	brstr=
	for br in $basic_rate_list; do
		wpa_supplicant_add_rate brstr "$br"
	done

	mcval=
	[ -n "$mcast_rate" ] && wpa_supplicant_add_rate mcval "$mcast_rate"

	iw dev "$ifname" set type ibss
	iw dev "$ifname" ibss join "$ssid" $freq $iw_htmode fixed-freq $bssid \
		beacon-interval $beacon_int \
		${brstr:+basic-rates $brstr} \
		${mcval:+mcast-rate $mcval} \
		${keyspec:+keys $keyspec}
}

mac80211_setup_mesh() {
	local enable=$1
	json_get_vars ssid mesh_id mcast_rate

	NEWUMLIST="${NEWUMLIST}$ifname "

	[ "$enable" = 0 ] && {
		ip link set dev "$ifname" down
		return 0
	}

	mcval=
	[ -n "$mcast_rate" ] && wpa_supplicant_add_rate mcval "$mcast_rate"
	[ -n "$mesh_id" ] && ssid="$mesh_id"

	iw dev "$ifname" mesh join "$ssid" freq $freq $iw_htmode \
		${mcval:+mcast-rate $mcval} \
		beacon-interval $beacon_int
}

drv_setup_vif() {
	local ifname="$1"
	local mode="$2"

	[ "$mode" = "ap" ] && {
		iwpriv $ifname car_cfg "car_enable 1"
		if [ "$band" = "2g" ]; then
			iwpriv $ifname car_cfg "multicast 256"
		else
			iwpriv $ifname car_cfg "multicast 512"
		fi
	}
}

mac80211_setup_vif() {
	local vif="$1"
	local failed
	local action=up
	local ifname mode isolate short_preamble ieee80211k bss_transition vif_txpower vif_enable

	config_get ifname "$vif" ifname
	config_get mode "$vif" mode

	config_get vif_enable "$vif" disabled 1
	vif_enable=$((!vif_enable))

	config_get isolate "$vif" isolate 0
	config_get short_preamble "$vif" short_preamble 1
	config_get ieee80211k "$vif" ieee80211k 0
	config_get bss_transition "$vif" bss_transition 0
	config_set "$vif" short_preamble "$short_preamble"

	drv_setup_vif "$ifname" "$mode"

	if [ -n "$txpower" ]; then
		iwpriv "$ifname" txpower "${txpower%%.*}0"
	else
		iwpriv "$ifname" txpower 300
	fi

	[ -n "$frag" ] && iwpriv "$ifname" frag_th "${frag%%.*}"
	[ -n "$rts" ] && iwpriv "$ifname" rts_th "${rts%%.*}"
	[ -n "$short_preamble" ] && iwpriv "$ifname" shpreamble "$short_preamble"

	echo "ifname=$ifname, isolate=$isolate, 802.11k=$ieee80211k, bss_transition=$bss_transition." > /dev/kmsg
	# 802.11k is enabled default by the driver, but it's not enabled default in the web page at AP mode.
	# It's not suppported to change at the web page at STA mode.
	[ "$mode" = "ap" ] && {
		if [ "$isolate" -eq "1" ]; then
			echo "$ifname isolation_mode 4" > /sys/hisys/hipriv
			echo "$ifname isolation_fwd 2" > /sys/hisys/hipriv
			echo "$ifname isolation_type 2 1" > /sys/hisys/hipriv
		else
			echo "$ifname isolation_type 2 0" > /sys/hisys/hipriv
		fi

		if [ "$ieee80211k" -eq "1" ]; then
			echo "$ifname 11k_switch 1" > /sys/hisys/hipriv
		else
			echo "$ifname 11k_switch 0" > /sys/hisys/hipriv
		fi

		iwpriv $ifname alg "atf_mode 2"
		iwpriv $ifname alg "atf_min_prop 1"
		echo "$ifname add_country_ie_switch 1" > /sys/hisys/hipriv
		iwpriv $ifname he_gi 1
	}

	# 802.11v is enabled default by the driver, but bss transition is not enabled default in the web page for all mode.
	if [ "$bss_transition" -eq "1" ]; then
		echo "$ifname 11v_cfg_bsst 1" > /sys/hisys/hipriv
	else
		echo "$ifname 11v_cfg_bsst 0" > /sys/hisys/hipriv
	fi

	[ "$vif_enable" = 1 ] || action=down
	if [ "$mode" != "ap" ] || [ "$ifname" = "$ap_ifname" ]; then
		ip link set dev "$ifname" "$action" || {
			wireless_setup_vif_failed IFUP_ERROR
			return
		}
		[ -z "$vif_txpower" ] || iw dev "$ifname" set txpower fixed "${vif_txpower%%.*}00"
	fi

	case "$mode" in
		sta)
			mac80211_setup_supplicant "$vif" $vif_enable || failed=1
		;;
	esac

	[ -n "$failed" ] || wireless_add_vif "$vif" "$ifname"
}

get_freq() {
	local phy="$1"
	local channel="$2"
	local band="$3"

	case "$band" in
		2g) band="1:";;
		5g) band="2:";;
		60g) band="3:";;
		6g) band="4:";;
	esac

	iw "$phy" info | awk -v band="$band" -v channel="[$channel]" '

$1 ~ /Band/ {
	band_match = band == $2
}

band_match && $3 == "MHz" && $4 == channel {
	print $2
	exit
}
'
}


chan_is_dfs() {
	local phy="$1"
	local chan="$2"
	iw "$phy" info | grep -E -m1 "(\* ${chan:-....} MHz${chan:+|\\[$chan\\]})" | grep -q "MHz.*radar detection"
	return $!
}
mac80211_vap_add() {
	local phy="$1"
	local vaps="$2"

	for wdev in $vaps; do
		mac80211_iw_interface_add "$phy" "$wdev" ap
	done
}

mac80211_vap_cleanup()
{
	local service="$1"
	local vaps="$2"
	local vap_conf_file

	for wdev in $vaps; do
		echo "### VAP cleanup for $wdev ###" > /dev/kmsg
		if [ "$service" != "none" ]; then
			vap_conf_file=/var/run/$service-$wdev.conf
			[ -f "$vap_conf_file" ] && {
				ubus call ${service} config_remove "{\"iface\":\"$wdev\"}" && \
				rm -f "$vap_conf_file"
			}
		else
			ubus call ${service} config_remove "{\"iface\":\"$wdev\"}"
		fi

		ip link set dev "$wdev" down 2>/dev/null
		mac80211_iw_interface_del "$wdev"
	done
}

mac80211_interface_cleanup() {
	local dev="$1"
	local vaps vap mode ifname
	
	config_get vaps "$dev" vifs
	echo "### Interface cleanup for $dev vaps=$vaps ###" > /dev/kmsg

	for vap in $vaps; do
		config_get mode "$vap" mode
		config_get ifname "$vap" ifname
		if [ x"$mode" = x"ap" ]; then
			mac80211_vap_cleanup hostapd "$ifname"
		elif [ x"$mode" = x"sta" ]; then
			mac80211_vap_cleanup wpa_supplicant "$ifname"
		else
			mac80211_vap_cleanup none "$ifname"
		fi
	done
}

mac80211_set_noscan() {
	hostapd_noscan=1
}

drv_mac80211_cleanup() {
	hostapd_common_cleanup
}

mac80211_set_hostapd()
{
	local dev="$1"
	local vaps="$2"
	local first_vap=1

	for wdev in $vaps; do
	    hostapd_vap_conf_file=/var/run/hostapd-$wdev.conf
		NEW_MD5=$(test -e "${hostapd_vap_conf_file}" && md5sum ${hostapd_vap_conf_file})
		OLD_MD5=$(uci -q -P /var/state get wireless._${dev}.${wdev}_md5)
		echo "dev=$dev, VAP=${wdev}, NEW_MD5=$NEW_MD5, OLD_MD5=$OLD_MD5, hostapd_ctrl=$hostapd_ctrl" > /dev/kmsg
		if [ "$auto_channel" -gt 0 ] && [ "$channel" -gt 14 ] && [ "$first_vap" -ne 1 ]; then  #5G自动信道时，两次acs时间间隔要拉长，避免acs不生效
			sleep 2
		fi
		first_vap=0
		#enable obss default
#		if [ "$noscan" -gt 0 ]; then
#			iwpriv "$wdev" set_obss_sw 0
#		else
#			iwpriv "$wdev" set_obss_sw 1
#		fi
		#enable acs before hostapd setup
		if [ "$auto_channel" -gt 0 ]; then
			iwpriv "$wdev" acs "sw 1"
			iwpriv "$wdev" acs "idle_scan 0"
		else
			iwpriv "$wdev" acs "idle_scan 0"
			iwpriv "$wdev" acs "sw 0"
		fi
		[ -n "$hostapd_ctrl" ] && {
			local no_reload=1
			if [ -n "$(ubus list | grep hostapd.$wdev)" ]; then
				no_reload=0
				[ "${NEW_MD5}" = "${OLD_MD5}" ] || {
					ubus call hostapd.$wdev reload
					no_reload=$?
					if [ "$no_reload" != "0" ]; then
						wireless_setup_failed HOSTAPD_RELOAD_FAILED
					fi
				}
			fi
			if [ "$no_reload" != "0" ]; then
				ubus wait_for hostapd
				local hostapd_res="$(ubus call hostapd config_add "{\"iface\":\"$wdev\", \"config\":\"${hostapd_vap_conf_file}\"}")"
				ret="$?"
				[ "$ret" != 0 -o -z "$hostapd_res" ] && {
					wireless_setup_failed HOSTAPD_START_FAILED
					return
				}
				wireless_add_process "$(jsonfilter -s "$hostapd_res" -l 1 -e @.pid)" "/usr/sbin/hostapd" 1 1
				sleep 1
			fi
		}
		uci -q -P /var/state set wireless._${dev}.${wdev}_md5="${NEW_MD5}"
	done
	rm -f "$hostapd_conf_file"
}

send_change_info() {
	if [ $count -gt 0 ]; then
		local send_data="{\"num\": $count, \"list\": ["
		local new_notify_list=$(echo "$notify_list" | grep -o '{[^}]*}' | tr '\n' ',' | sed 's/,$//')
		send_data="${send_data}${new_notify_list}"
		send_data="${send_data%,}"
		send_data="${send_data}]}"
		/bin/ubus call em.wifi_cfg_changed notify "$send_data"
	fi
}

create_wifi_device_info() {
	local notify_list=""
	local count=0
	local dev="$1"
	local channel txpower

	config_get channel "$dev" channel
	config_get txpower "$dev" txpower

	if [ -n "$channel" ]; then
		count=$((count + 1))
		entry_obj="{\"op\":\"set\",\"section\":\"$dev\",\"option\":\"channel\",\"value\":\"$channel\"}"
		notify_list="$notify_list $entry_obj"
	fi

	if [ -n "$txpower" ]; then
		count=$((count + 1))
		entry_obj="{\"op\":\"set\",\"section\":\"$dev\",\"option\":\"txpower\",\"value\":\"$txpower\"}"
		notify_list="$notify_list $entry_obj"
	fi

	send_change_info
}

create_wifi_iface_info() {
	local notify_list=""
	local count=0
	local vif="$1"
	local disabled encryption ssid key

	config_get disabled "$vif" disabled
	config_get encryption "$vif" encryption none
	config_get ssid "$vif" ssid
	config_get key "$vif" key

	section="$vif"
	if [ -n "$disabled" ]; then
		count=$((count + 1))
		entry_obj="{\"op\":\"set\",\"section\":\"$section\",\"option\":\"disabled\",\"value\":\"$disabled\"}"
		notify_list="$notify_list $entry_obj"
	fi

	if [ -n "$encryption" ]; then
		count=$((count + 1))
		entry_obj="{\"op\":\"set\",\"section\":\"$section\",\"option\":\"encryption\",\"value\":\"$encryption\"}"
		notify_list="$notify_list $entry_obj"
	fi

	if [ -n "$ssid" ]; then
		count=$((count + 1))
		entry_obj="{\"op\":\"set\",\"section\":\"$section\",\"option\":\"ssid\",\"value\":\"$ssid\"}"
		notify_list="$notify_list $entry_obj"
	fi

	if [ -n "$key" ]; then
		count=$((count + 1))
		entry_obj="{\"op\":\"set\",\"section\":\"$section\",\"option\":\"key\",\"value\":\"$key\"}"
		notify_list="$notify_list $entry_obj"
	fi

	send_change_info
}

mesh_mode_fixup() {
	local device="$1"
	local hwmodes hwmode max_hwmode=0 config_hwmode=0

	config_get hwmode "$device" hwmode
	config_get hwmodes "$device" hwmodes
	case "$hwmodes" in
		*g) max_hwmode=1
		;;
		*n) max_hwmode=2
		;;
		*ac) max_hwmode=3
		;;
		*ax) max_hwmode=4
		;;
		*be) max_hwmode=5
		;;
	esac
	case "$hwmode" in
		*g) config_hwmode=1
		;;
		*n) config_hwmode=2
		;;
		*ac) config_hwmode=3
		;;
		*ax) config_hwmode=4
		;;
		*be) config_hwmode=5
		;;
	esac

	if [ "$config_hwmode" -gt "$max_hwmode" ]; then
		return 0
	fi

	return 1
}

mac80211_mode_translate() {
	local dev="$1"
	local channel country

	config_get htbw "$dev" htbw
	config_get channel "$dev" channel
	config_get country "$dev" country

	# in mesh to fixup hwmode
	mesh_mode_fixup "$dev"
	if [ "$?" -eq 0 ]; then
		config_get htmode "$dev" hwmodes
	else
		config_get htmode "$dev" hwmode
	fi

	# translate the cudy htbw to mac80211 htmode 
	case "$htmode:$htbw" in
		*gn:ht20|*an:ht20)
			htmode="HT20"
			;;
		*gn:ht40|*gn:auto|*gn:*|*an:ht40|*an:auto|*an:*)
			htmode="HT40"
			[ "$channel" -eq 165 ] && htmode="HT20"
			if [ "$country" = "DE"  -o "$country" = "LU" -o "$country" = "BZ" ]; then
				[ "$channel" -eq 140 ] && htmode="HT20"
			fi
			;;
		*ac:ht20)
			htmode="VHT20"
			;;
		*ac:ht40+|*ac:ht40-|*ac:ht40)
			htmode="VHT40"
			[ "$channel" -eq 165 ] && htmode="VHT20"
			if [ "$country" = "DE"  -o "$country" = "LU" -o "$country" = "BZ" ]; then
				[ "$channel" -eq 140 ] && htmode="VHT20"
			fi
			;;
		*ac:ht80)
			htmode="VHT80"
			[ "$channel" -eq 165 ] && htmode="VHT20"
			[ "$country" = "DE" -o "$country" = "LU" -o "$country" = "BZ" ] && {
				[ "$channel" -eq 140 ] && htmode="VHT20"
				[ "$channel" -eq 132 -o "$channel" -eq 136 ] && htmode="VHT40"
			}
			;;
		*ac:ht160|*ac:auto|*ac:*)
			htmode="VHT160"
			if [ "$channel" != "auto" ] && [ "$channel" -ne 0 ]; then
				[ "$channel" -ge 149 ] && htmode="VHT80"
				[ "$channel" -eq 165 ] && htmode="VHT20"
				[ "$country" = "DE" -o "$country" = "LU" -o "$country" = "BZ" ] && {
					[ "$channel" -eq 140 ] && htmode="VHT20"
					[ "$channel" -eq 132 -o "$channel" -eq 136 ] && htmode="VHT40"
				}
				[ "$country" == "US" ] && { \
					case "$channel" in
						132|136|140|144) htmode="VHT80" ;;
						*) ;;
					esac
				}
			fi

			# BZ 在自动信道时需选择band4信道，因此将带宽更改为80M
			if [ "$channel" = "auto" ] || [ "$channel" -eq 0 ]; then
				[ "$country" = "BZ" ] && htmode="VHT80"
			fi

			;;
		*gnax:ht20|*anacax:ht20)
			htmode="HE20"
			;;
		*gnax:ht40|*gnax:auto|*gnax:*|*anacax:ht40+|*ax:ht40-|*ax:ht40)
			htmode="HE40"
			[ "$channel" -eq 165 ] && htmode="HE20"
			if [ "$country" = "DE"  -o "$country" = "LU" -o "$country" = "BZ" ]; then
				[ "$channel" -eq 140 ] && htmode="HE20"
			fi
			;;
		*anacax:ht80)
			htmode="HE80"
			[ "$channel" -eq 165 ] && htmode="HE20"
			[ "$country" = "DE" -o "$country" = "LU" -o "$country" = "BZ" ] && {
				[ "$channel" -eq 140 ] && htmode="HE20"
				[ "$channel" -eq 132 -o "$channel" -eq 136 ] && htmode="HE40"
			}
			;;
		*anacax:ht160|*anacax:auto|*anacax:*)
			htmode="HE160"
			if [ "$channel" != "auto" ] && [ "$channel" -ne 0 ]; then
				[ "$channel" -ge 149 ] && htmode="HE80"
				[ "$channel" -eq 165 ] && htmode="HE20"
				[ "$country" = "DE" -o "$country" = "LU" -o "$country" = "BZ" ] && {
					[ "$channel" -eq 140 ] && htmode="HE20"
					[ "$channel" -eq 132 -o "$channel" -eq 136 ] && htmode="HE40"
				}
				[ "$country" = "US" ] && {
					case "$channel" in
						132|136|140|144) htmode="HE80" ;;
						*) ;;
					esac
				}
			fi

			# BZ 在自动信道时需选择band4信道，因此将带宽更改为80M
			if [ "$channel" = "auto" ] || [ "$channel" -eq 0 ]; then
				[ "$country" = "BZ" ] && htmode="HE80"
			fi
			;;
		*bg:*|*g:*|*a:*|*b:*)
			htmode=""
			;;
	esac
}

drv_mac80211_setup() {
	local dev=$1
	local vap
	local path chanbw def_txpower distance antenna_gain rxantenna txantenna frag rts beacon_int=100
	local basic_rate_list
	local found_wds_vif
	local net_cfg ifname wds hwmodes

	config_get phy "$dev" phy
	config_get macaddr "$dev" macaddr

	find_phy || {
		echo "Could not find PHY for device '$1'" > /dev/kmsg
		wireless_set_retry 0
		return 1
	}

	# power translate
	config_get txpower "$dev" txpower
	config_get def_txpower "$dev" def_txpower
	[ -n "$def_txpower" ] && { \
		if [ "$txpower" -ge 100 ]; then
			txpower="$def_txpower"
		elif [ "$txpower" -ge 20 ]; then
			txpower=$(($def_txpower - 3))
		else
			txpower=$(($def_txpower - 6))
		fi
	}
	echo "drv_mac80211_setup: dev=$dev phy=$phy" > /dev/kmsg
	wireless_set_data phy="$phy"
	[ -z "$(uci -q -P /var/state show wireless._${dev})" ] && uci -q -P /var/state set wireless._${dev}=phy

	OLDAPLIST=$(uci -q -P /var/state get wireless._${dev}.aplist)
	OLDSPLIST=$(uci -q -P /var/state get wireless._${dev}.splist)
	OLDUMLIST=$(uci -q -P /var/state get wireless._${dev}.umlist)

	local wdev
	local cwdev
	local found

	# zzx: hisilicon "list_phy_interfaces" is null
	for wdev in $(list_phy_interfaces "$phy"); do
		found=0
		for cwdev in $OLDAPLIST $OLDSPLIST $OLDUMLIST; do
			if [ "$wdev" = "$cwdev" ]; then
				found=1
				break
			fi
		done
		if [ "$found" = "0" ]; then
			echo "delete $wdev"
			ip link set dev "$wdev" down
			iw dev "$wdev" del
		fi
	done

	# convert channel to frequency
	[ "$auto_channel" -gt 0 ] || freq="$(get_freq "$phy" "$channel" "$band")"

	config_get country "$dev" country
	[ -n "$country" ] && {
		iw reg get | grep -q "^country $country:" || {
			iw reg set "$country"
			sleep 1
		}
	}

	echo "drv_mac80211_setup: auto_channel=$auto_channel channel=$channel, band=$band, freq=$freq, country=$country, dev=$dev" > /dev/kmsg
	hostapd_conf_file="/var/run/hostapd-$dev.conf"

	no_ap=1
	macidx=0
	staidx=0

	has_ap=
	hostapd_ctrl=
	ap_ifname=
	hostapd_noscan=
	local mode disabled
	
	config_get vifs "$dev" vifs
	for vif in $vifs; do
		config_get mode "$vif" mode
		config_get disabled "$vif" disabled 0
		if [ "$disabled" -eq 0 ]; then
			[ "$mode" = ap ] && mac80211_check_ap
			[ "$mode" = sta ] && mac80211_set_noscan
		fi
	done

	rm -f "$hostapd_conf_file"

	mac80211_mode_translate "$dev"
	[ -n "$has_ap" ] && mac80211_hostapd_setup_base "$phy" "$dev"
	mac80211_prepare_iw_htmode

	for vif in $vifs; do
		config_get mode "$vif" mode
		config_get disabled "$vif" disabled 0
		if [ "$mode" = sta ]; then
			mac80211_prepare_vif "$vif"
		fi
	done

	NEWAPLIST=
	for vif in $vifs; do
		config_get mode "$vif" mode
		config_get disabled "$vif" disabled 0
		if [ "$disabled" -eq 0 -a "$mode" = ap ]; then
			mac80211_prepare_vif "$vif"
		fi
	done

	if [ "${NEWAPLIST}" != "${OLDAPLIST}" ]; then
		echo "OLDAPLIST=${OLDAPLIST}, NEWAPLIST=${NEWAPLIST}" > /dev/kmsg
		[ -n "${OLDAPLIST}" ] && mac80211_vap_cleanup hostapd "${OLDAPLIST}"
		[ -n "${NEWAPLIST}" ] && mac80211_vap_add "$phy" "$NEWAPLIST"
	fi

    # Add hostapd configuration file for VAP
    mac80211_set_hostapd $dev "${NEWAPLIST}"

	uci -q -P /var/state set wireless._${dev}.aplist="${NEWAPLIST}"

	for vif in $vifs; do
		config_get mode "$vif" mode
		config_get disabled "$vif" disabled 0
		if [ "$disabled" -eq 0 -a "$mode" = ap ]; then
			mac80211_setup_vif "$vif"
		fi
	done

	NEWSPLIST=
	NEWUMLIST=

	radio=$dev
	for vif in $vifs; do
		config_get mode "$vif" mode
		config_get disabled "$vif" disabled 0
		wds_sta=0
		if [ "$mode" = sta ]; then
			if [ "$disabled" -eq 0 ]; then
				mac80211_setup_vif "$vif"
				config_get hwmodes "$dev" hwmodes
				case "$hwmodes" in
					11an*)
						config_get ifname "$vif" ifname
						echo "$ifname radartool dfsenable 0" >/sys/hisys/hipriv
						echo "$ifname radartool cacenable 0" >/sys/hisys/hipriv
					;;
				esac
			else # wisp & client mode
				config_get wds_disabled wds disabled 0
				config_get wds_ssid wds ssid
				if [ "$wds_disabled" -eq 0 ] && [ -n "$wds_ssid" ]; then
					config_get wds_iface wds iface
					# no specific iface, all band should bring up
					if [ -n "$wds_iface" ]; then
						wds_vif="${wds_iface%?}1"
					else
						wds_vif="$vif"
					fi

					if [ "$wds_vif" == "$vif" ]; then
						wds_sta=1
						found_wds_vif="$wds_vif"
						mac80211_setup_vif "$wds_vif"
						config_get hwmodes "$dev" hwmodes
						case "$hwmodes" in
							11an*)
								config_get ifname "$vif" ifname
								echo "$ifname radartool dfsenable 0" >/sys/hisys/hipriv
								echo "$ifname radartool cacenable 0" >/sys/hisys/hipriv
							;;
						esac
					fi
				fi
			fi
		fi
	done

	uci -q -P /var/state set wireless._${dev}.splist="${NEWSPLIST}"
	uci -q -P /var/state set wireless._${dev}.umlist="${NEWUMLIST}"

	local foundvap
	local dropvap=""
	for oldvap in $OLDSPLIST; do
		foundvap=0
		for newvap in $NEWSPLIST; do
			[ "$oldvap" = "$newvap" ] && foundvap=1
		done
		[ "$foundvap" = "0" ] && dropvap="$dropvap $oldvap"
	done
	[ -n "$dropvap" ] && mac80211_vap_cleanup wpa_supplicant "$dropvap"

	wireless_set_up

	local easymesh_state=$(uci -q -P /var/state get easymesh.easymesh_default.mesh_switch)
	if [ "${easymesh_state}" == "1" ]; then
		create_wifi_device_info "$dev"
		for vif in $vifs; do
			config_get disabled "$vif" disabled 0
			if [ "$disabled" -eq 0 ]; then
				create_wifi_iface_info "$vif"
			fi
		done
	fi

	for vif in $vifs; do
		config_get disabled "$vif" disabled 0
		if [ "$disabled" -eq 0 ]; then
			config_get ifname "$vif" ifname
			ifconfig "$ifname" up
		fi
	done

	[ -n "$found_wds_vif" ] && {
		config_get ifname "$found_wds_vif" ifname
		ifconfig "$ifname" up
	}

	sleep 1 #wait vap to up
	for vif in $vifs; do
		config_get disabled "$vif" disabled 0
		config_get mode "$vif" mode

		if [ "$disabled" -eq 0 ]; then
			config_get ifname "$vif" ifname

			# when sta vap links up, setup_interface will be done in /etc/wireless/iface/10-iface.sh.
			if [ "$mode" = ap ]; then
				net_cfg="$(find_net_config "$vif")"
				[ -z "$net_cfg" ] || start_net "$ifname" "$net_cfg"
			fi

			# add by chamber @cudy for cudy mesh
			config_get wds "$vif" addr4
			config_get hwmodes "$dev" hwmodes
			case "$hwmodes" in
				11bg*)
					if [ "$wds" -eq 1 ]; then
						iwpriv "$ifname" ie_rpt_en 1
						iwpriv "$ifname" set_oui_filter "180 75 214" # cudy oui: b4-4b-d6
					fi
					;;
				11a*)
					#fix #4931: dfs to channel 36
					if [ x"$htmode" = x"HE160" -o x"$htmode" = x"VHT160" ]; then
						iwinfo "$ifname" freq | grep -q "Channel 36"
						if [ $? -eq 0 ]; then
							echo "$ifname radartool set_next_chan 36 80++" >/sys/hisys/hipriv
						fi
					fi
					;;
			esac
		fi
	done
}

_list_phy_interfaces() {
	local phy="$1"
	if [ -d "/sys/class/ieee80211/${phy}/device/net" ]; then
		ls "/sys/class/ieee80211/${phy}/device/net" 2>/dev/null;
	else
		ls "/sys/class/ieee80211/${phy}/device" 2>/dev/null | grep net: | sed -e 's,net:,,g'
	fi
}

list_phy_interfaces() {
	local phy="$1"

	for dev in $(_list_phy_interfaces "$phy"); do
		readlink "/sys/class/net/${dev}/phy80211" | grep -q "/${phy}\$" || continue
		echo "$dev"
	done
}

drv_mac80211_teardown() {
	local dev=$1 phy

	config_get phy "$dev" phy
	[ -n "$phy" ] || {
		echo "Bug: PHY is undefined for device '$dev'" > /dev/kmsg
		return 1
	}

	mac80211_interface_cleanup "$dev"
	uci -q -P /var/state revert wireless._${dev}
	
	return 0
}

drv_mac80211_vap_start() {
	local vif="$1"
	local dev ifname phy
	local mode disabled
	
	config_get dev "$vif" device
	config_get phy "$dev" phy
	hostapd_conf_file="/var/run/hostapd-$dev.conf"
	rm -f "$hostapd_conf_file"

	config_get mode "$vif" mode
	config_get disabled "$vif" disabled 0
	if [ "$disabled" -eq 0 ]; then
		[ "$mode" = ap ] && mac80211_check_ap
		[ "$mode" = sta ] && mac80211_set_noscan
	fi

	mac80211_mode_translate "$dev"
	[ -n "$has_ap" ] && mac80211_hostapd_setup_base "$phy" "$dev"
	mac80211_prepare_iw_htmode

	if [ "$disabled" -eq 0 -a "$mode" = ap ]; then
		mac80211_prepare_vif "$vif"
		config_get ifname "$vif" ifname
		mac80211_vap_add "$phy" "$ifname"	
		mac80211_set_hostapd "$dev" "${ifname}"
		mac80211_setup_vif "$vif"

		local easymesh_state=$(uci -q -P /var/state get easymesh.easymesh_default.mesh_switch)
		if [ "${easymesh_state}" == "1" ]; then
			create_wifi_iface_info "$vif"
		fi
		ifconfig "$ifname" up
		sleep 1
		net_cfg="$(find_net_config "$vif")"
		[ -z "$net_cfg" ] || start_net "$ifname" "$net_cfg"
	fi
	
	# sta mode
}

#add_driver mac80211
