#!/bin/sh
# Read-only status report: which link of the chain works?
echo "USB:      $(ioreg -p IOUSB -l -w0 | grep -qE '"idProduct" = 32816$' && echo 'US-1800 detected' || echo 'US-1800 NOT detected (power on? connected directly?)')"
echo "Service:  $(pgrep -x us1800d >/dev/null && echo running || echo 'NOT running')"
echo "Plug-in:  $([ -d /Library/Audio/Plug-Ins/HAL/US1800.driver ] && echo installed || echo 'NOT installed')"
echo "macOS:    $(system_profiler SPAudioDataType | grep -q 'TASCAM US-1800' && echo 'sees the TASCAM US-1800 audio device' || echo 'does NOT list the audio device')"
echo "--- plug-in messages (last 10 min)"
/usr/bin/log show --last 10m --style compact --predicate 'subsystem == "local.us1800"' 2>/dev/null | tail -5
echo "--- service log"
tail -5 "$HOME/Library/Logs/us1800d.log" 2>/dev/null
