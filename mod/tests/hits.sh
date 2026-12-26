#!/bin/sh
# The hit tests of all weapons (mod/tests/*_hits.py) from the save state `popo` of the current build, three at a time. About 5 minutes.
#   mod/tests/hits.sh [weapon ..]     for example dual_blades; the output of each: build/hits/<weapon>.txt
# The states are made again first when the ISO is newer. A test with parts (`<port> a|b` in its text) runs each in a game of its own.
cd "$(dirname "$0")/../.." || exit 1
export iso="$PWD/build/mhfu-mod.iso" state="$PWD/build/ppsspp-test/states/popo.ppst"; mkdir -p build/hits
[ "$state" -nt "$iso" ] || mod/play.sh states || exit 1
[ $# = 0 ] && set -- $(ls mod/tests/*_hits.py | sed 's/.*\///; s/_hits.py//')
for w in "$@"; do
    parts=$(sed -n 's/.*_hits.py <port> \[*\([a-z0-9]*|[a-z0-9|]*\).*/\1/p' "mod/tests/${w}_hits.py" | tr '|' ' ')
    for part in ${parts:-all}; do echo "$w $part"; done
done | xargs -n 2 -P 3 sh -c '
    w=$0; part=$1; [ $part = all ] && { part=; out=$w; } || out=${w}_$part
    set -- $(mod/ppsspp-test.sh "$iso" "$state"); sleep 4
    PYTHONUNBUFFERED=1 perl -e "alarm 280; exec @ARGV" uv run -q "mod/tests/${w}_hits.py" "$2" $part > "build/hits/$out.txt" 2>&1; r=$?
    if [ $r = 0 ]; then echo "ok   $w $part"; else echo "FAIL $w $part: build/hits/$out.txt"; fi
    kill "$1"; sleep 2; kill -9 "$1" 2>/dev/null # one that hangs ignores the first
    exit $r'
