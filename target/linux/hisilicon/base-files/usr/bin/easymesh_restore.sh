#!/bin/sh

function restore_defaults() {
    kill -9 $(ps | grep 'easymesh-controller' | grep -v 'grep' | awk '{print $1}')
    kill -9 $(ps | grep 'easymesh-agent' | grep -v 'grep' | awk '{print $1}')
    kill -9 $(ps | grep 'easymesh_mgtd' | grep -v 'grep' | awk '{print $1}')
    kill -9 $(ps | grep 'easymesh_cssd' | grep -v 'grep' | awk '{print $1}')
    rm -f /etc/easymesh/easymesh.css.db
    uci delete wireless.em_bh_2g_ap
    uci delete wireless.em_bh_2g_sta
    uci delete wireless.em_bh_5g_ap
    uci delete wireless.em_bh_5g_sta
    uci commit wireless
    /sbin/wifi up
    /etc/init.d/hsan_easymesh start
    /sbin/uci set easymesh.easymesh_default.mesh_mode=0
    /sbin/uci set easymesh.easymesh_default.wps_type_select=0
    /sbin/uci set easymesh.easymesh_default.mesh_switch=0
    /sbin/uci set easymesh.easymesh_default.mesh_band=0
    /sbin/uci set easymesh.easymesh_default.should_send_bh=0
    /sbin/uci set easymesh.easymesh_default.bh_hidden=1
    /sbin/uci set easymesh.easymesh_default.low_rssi_2g=-73
    /sbin/uci set easymesh.easymesh_default.low_rssi_5g=-73
    /sbin/uci set easymesh.easymesh_default.roaming_mode=0
    /etc/init.d/hsan_easymesh reload
}

restore_defaults
