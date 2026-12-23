#!/bin/sh
# Removes everything install.sh or the .pkg installed. Run without sudo.
[ "$(id -u)" -ne 0 ] || { echo "Run without sudo: sh uninstall.sh"; exit 1; }
launchctl bootout "gui/$(id -u)/local.us1800d" 2>/dev/null
rm -f "$HOME/Library/LaunchAgents/local.us1800d.plist" "$HOME/Library/Logs/us1800d.log"
sudo rm -rf "/Library/Application Support/US1800" /Library/Audio/Plug-Ins/HAL/US1800.driver
sudo pkgutil --forget local.us1800.pkg >/dev/null 2>&1
sudo killall coreaudiod
echo "Removed."
