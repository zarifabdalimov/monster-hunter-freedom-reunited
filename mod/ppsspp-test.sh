#!/bin/sh
# Start a second PPSSPP for tests, with its own settings and saves (build/ppsspp-test), and print its pid and port.
#   mod/ppsspp-test.sh [iso] [state file]
# PROFILE=<name>: another profile, build/<name>, made as a copy with its own save data the first time
cd "$(dirname "$0")/.." || exit 1
home="$PWD/build/${PROFILE:-ppsspp-test}"; [ -d "$home" ] || { mkdir -p "$home"; cp -Rp build/ppsspp-test/.config "$home/"; }; iso="${1:-$PWD/build/mhfu-mod.iso}"
HOME="$home" XDG_CONFIG_HOME="$home/.config" nohup "${PPSSPP:-/Applications/PPSSPPSDL.app/Contents/MacOS/PPSSPPSDL}" \
    ${2:+--state="$2"} "$iso" > "$home/log.txt" 2>&1 &
pid=$!
for _ in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
    port=$(lsof -nP -a -p $pid -iTCP -sTCP:LISTEN 2>/dev/null | awk 'NR>1{print $9}' | sed 's/.*://' | head -1)
    [ -n "$port" ] && break; sleep 0.5
done
echo "$pid $port"
