#!/bin/sh
# The hit tests of all weapons (mod/tests/*_hits.py) from the save state `popo` of the current build, two at a time. About 5 minutes.
#   mod/tests/hits.sh [weapon ..]     for example dual_blades; the output of each: build/hits/<weapon>.txt
# The states are made again first when the ISO is newer.
cd "$(dirname "$0")/../.." || exit 1
iso="$PWD/build/mhfu-mod.iso"; state="$PWD/build/ppsspp-test/states/popo.ppst"; mkdir -p build/hits
[ "$state" -nt "$iso" ] || mod/play.sh states || exit 1
[ $# = 0 ] && set -- $(ls mod/tests/*_hits.py | sed 's/.*\///; s/_hits.py//')
some() {
    r=0
    for w in "$@"; do
        set -- $(mod/ppsspp-test.sh "$iso" "$state"); sleep 4
        if PYTHONUNBUFFERED=1 perl -e 'alarm 280; exec @ARGV' uv run -q "mod/tests/${w}_hits.py" "$2" > "build/hits/$w.txt" 2>&1; then echo "ok   $w"; else echo "FAIL $w: build/hits/$w.txt"; r=1; fi
        kill "$1"; ( sleep 3; kill -9 "$1" ) 2>/dev/null & # one that hangs ignores the first
    done
    return $r
}
a=; b=; while [ $# -gt 0 ]; do a="$a $1"; b="$b $2"; shift; [ $# -gt 0 ] && shift; done
some $a & p=$!; sleep 1.5; some $b; r=$?; wait $p && exit $r; exit 1
