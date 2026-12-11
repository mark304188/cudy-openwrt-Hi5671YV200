#!/bin/sh

USB_NUM=2
ROOT_HUBS_NUM=2
ROOT_PORT_NUM=1

if [ $# -ne 1 ]; then
    echo "Usage: $0 <device>"
    exit 1
fi

DEVICE=${1//\/dev\//}

DEV_PATH=`readlink -f /sys/block/${DEVICE}/device`
if [ -z "${DEV_PATH}" ]; then
    echo "Device ${DEVICE} not found."
    exit 1
fi

BUS_NUM=`echo "${DEV_PATH}" | sed -n 's/^.*\/usb\([0-9]*\)\/.*$/\1/p'`

DEV_STAT_PATH=/sys/bus/usb/devices/${BUS_NUM}-0:1.0/usb${BUS_NUM}-port1/link_transfer_status
DEV_CONN_STAT=`cat ${DEV_STAT_PATH} | awk '{print substr($0, 1, 1)}'`

if [ ${DEV_CONN_STAT} = 0 ]; then
    echo "BUS connect status error."
    exit 1
fi

DEV_USB=$(((${BUS_NUM}-1)/${ROOT_HUBS_NUM}))

echo ${DEV_USB}

DEV_SPEED=`cat /sys/bus/usb/devices/usb${BUS_NUM}/speed`
echo ${DEV_SPEED}
