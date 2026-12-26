#!/bin/sh
# Try a weapon at once: opens the game in its quest of the training school. The saves are made again when the build is newer.
#   mod/play.sh <weapon>          sword dual great long hammer horn lance gunlance lightbow heavybow bow axe
#   mod/play.sh saves [weapon..]  only makes the saves (all of them), two at a time
cd "$(dirname "$0")/.." || exit 1
iso="$PWD/build/mhfu-mod.iso"; dir="$PWD/build/saves"; mkdir -p "$dir"
all="sword dual great long hammer horn lance gunlance lightbow heavybow bow axe"

make_one() {
    set -- "$1" $(mod/ppsspp-test.sh "$iso" "$PWD/build/ppsspp-test/states/school.ppst"); sleep 3
    PYTHONUNBUFFERED=1 perl -e 'alarm 60; exec @ARGV' uv run -q mod/tests/make_saves.py "$3" "$1" "$dir/$1.new" "$dir/$1.png"; r=$?
    kill "$2"; ( sleep 3; kill -9 "$2" ) 2>/dev/null &
    [ $r = 0 ] && mv "$dir/$1.new" "$dir/$1.ppst"
}
make_some() { r=0; for w in "$@"; do make_one "$w" || { echo "$w: again"; make_one "$w"; } || r=1; done; return $r; }

[ "$1" = saves ] && { shift; [ $# = 0 ] && set -- $all; a=; b=
    while [ $# -gt 0 ]; do a="$a $1"; b="$b $2"; shift; [ $# -gt 0 ] && shift; done
    make_some $a & p=$!; sleep 1.5; make_some $b; r=$?; wait $p && exit $r; exit 1; }

case " $all " in *" ${1:-?} "*) ;; *) echo "weapons: $all"; exit 1 ;; esac
home="$PWD/build/ppsspp-axe"
pgrep -f "PPSSPPSDL --state=$dir/" > /dev/null && { echo "the game is open already: close it first"; exit 1; }
[ "$dir/$1.ppst" -nt "$iso" ] || { echo "the build is newer: making the save again"; make_one "$1" || exit 1; }
HOME="$home" XDG_CONFIG_HOME="$home/.config" nohup "${PPSSPP:-/Applications/PPSSPPSDL.app/Contents/MacOS/PPSSPPSDL}" --state="$dir/$1.ppst" "$iso" > "$home/log.txt" 2>&1 &
sleep 4; osascript -e "tell application \"System Events\" to set frontmost of (first process whose unix id is $!) to true"
