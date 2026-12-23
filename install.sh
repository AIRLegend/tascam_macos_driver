#!/bin/sh
# One-step install: builds from source, installs the background USB service and the Core Audio plug-in.
# Run as your normal user (NOT with sudo); it asks for your password once.
set -e
cd "$(dirname "$0")"
[ "$(id -u)" -ne 0 ] || { echo "Run without sudo: sh install.sh"; exit 1; }
APP="/Library/Application Support/US1800"
PLIST="$HOME/Library/LaunchAgents/local.us1800d.plist"
LOG="$HOME/Library/Logs/us1800d.log"

echo "1/3 Building..."
mkdir -p build
clang -O2 -o build/us1800d src/us1800d.c -framework IOKit -framework CoreFoundation -lpthread
sh plugin/build.sh

echo "2/3 Installing the USB service (password needed)..."
sudo -v
launchctl bootout "gui/$(id -u)/local.us1800d" 2>/dev/null || true
pkill -x us1800d 2>/dev/null || true
sudo mkdir -p "$APP"
sudo install -o root -g wheel -m 755 build/us1800d "$APP/us1800d"
mkdir -p "$HOME/Library/LaunchAgents" "$HOME/Library/Logs"
sed -e "s|__REPO__/build/us1800d|$APP/us1800d|g" -e "s|__HOME__|$HOME|g" launchd/local.us1800d.plist > "$PLIST"
plutil -lint -s "$PLIST"
sleep 2
launchctl bootstrap "gui/$(id -u)" "$PLIST"

echo "3/3 Installing the audio device (sound on this Mac cuts out for a second)..."
sudo sh plugin/install.sh
sleep 4
sh check.sh
