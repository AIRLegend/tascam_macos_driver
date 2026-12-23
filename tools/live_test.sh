#!/bin/sh
# Try the real unit: sh tools/live_test.sh meter [seconds]   or   sh tools/live_test.sh tone
set -e
cd "$(dirname "$0")/.."
mkdir -p build
clang -O2 -Wall -o build/live_test tools/live_test.c -framework CoreAudio -framework CoreFoundation
exec build/live_test "$@"
