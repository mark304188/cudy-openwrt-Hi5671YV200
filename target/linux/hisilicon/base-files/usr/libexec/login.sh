#!/bin/sh

if [ "$(uci -q get system.@system[0].ttylogin)" = 1 ]; then
    exec /bin/login
fi
