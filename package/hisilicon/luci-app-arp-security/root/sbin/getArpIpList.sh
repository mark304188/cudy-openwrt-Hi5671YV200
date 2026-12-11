#!/bin/sh
uci show arplist 2>/dev/null | grep ip | awk -F'=' '{print $2}' | sed "s/'//g"
