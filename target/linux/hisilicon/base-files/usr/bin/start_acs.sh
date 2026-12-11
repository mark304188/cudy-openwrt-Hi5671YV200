#!/bin/sh

if ! pgrep -f "app_nlc" > /dev/null; then
    logger "start app_nlc"
    app_nlc &
fi

if ! pgrep -f "app_acs" > /dev/null; then
    board_name=$(cat /proc/device-tree/board_name)
    logger "start app_acs"
    if [ "$board_name" = "g5" ]; then
        app_acs -t -d 0 -P 3412 &
    else
        app_acs -g -u -H 0 -w &
    fi
fi