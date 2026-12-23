#!/bin/sh
# Builds everything and runs the hardware-free test. Needs no US-1800 and installs nothing.
set -e
cd "$(dirname "$0")/.."
if pgrep -x us1800d >/dev/null; then echo "us1800d is running and would share memory with this test; stop it first:"; echo "  launchctl bootout gui/$(id -u)/local.us1800d"; exit 1; fi
if ioreg -p IOUSB -l -w0 | grep -qE '"idProduct" = 32816$'; then echo "Unplug the US-1800 first."; exit 1; fi
mkdir -p build
clang -O2 -o build/us1800d src/us1800d.c -framework IOKit -framework CoreFoundation -lpthread
sh plugin/build.sh
clang -O2 -w -o build/sim_test tools/sim_test.c -framework CoreFoundation -framework CoreAudio
build/us1800d 2>/dev/null & D=$!
trap 'kill $D 2>/dev/null' EXIT
sleep 2
build/sim_test build/US1800.driver
