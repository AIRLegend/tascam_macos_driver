#!/bin/sh
# Removes everything install.sh installed. Run without sudo.
[ "$(id -u)" -ne 0 ] || { echo "Run without sudo: sh uninstall.sh"; exit 1; }
launchctl bootout "gui/$(id -u)/local.us1800d" 2>/dev/null
rm -f "$HOME/Library/LaunchAgents/local.us1800d.plist" "$HOME/Library/Logs/us1800d.log"
sudo rm -rf "/Library/Application Support/US1800" /Library/Audio/Plug-Ins/HAL/US1800.driver
sudo killall coreaudiod
echo "Removed."
