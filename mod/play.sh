#!/bin/sh
# Try a weapon at once: opens the game with a save state for it. Command for Claude: /load-save
#   mod/play.sh [unite] <weapon>   our build, in the weapon's quest of the training school; the save is made again when the build is newer
#   mod/play.sh 3rd <weapon>       Portable 3rd, in a quest, to compare; its saves stay good for ever
#   mod/play.sh [unite|3rd] saves [weapon..]   only makes the saves (all of them), two at a time
#   mod/play.sh states             makes the save states of the tests again with this build (popo, axe_quest, axe_village), a minute
# weapons: sword dual great long hammer horn lance gunlance lightbow heavybow bow axe
cd "$(dirname "$0")/.." || exit 1
all="sword dual great long hammer horn lance gunlance lightbow heavybow bow axe"
case "$1" in
    3rd|p3) shift; iso=$(ls "$PWD"/*3rd*.iso | head -1); dir="$PWD/build/saves/3rd"; from=p3_gate_axe; maker=make_saves_p3.py; home="$PWD/build/ppsspp-p3" ;;
    *) [ "$1" = unite ] && shift
       iso="$PWD/build/mhfu-mod.iso"; dir="$PWD/build/saves"; from=school; maker=make_saves.py; home="$PWD/build/ppsspp-axe" ;;
esac
[ -f "$iso" ] || { echo "no ISO: $iso"; exit 1; }
mkdir -p "$dir"

stop() { kill "$1"; ( sleep 3; kill -9 "$1" ) > /dev/null 2>&1 & } # an emulator that hangs ignores the first
make_ours() { # one emulator for all of them: it loads the state of the school again for each
    set -- "$(mod/ppsspp-test.sh "$iso" "$PWD/build/ppsspp-test/states/$from.ppst")" "$@"; e=$1; shift; sleep 2
    PYTHONUNBUFFERED=1 perl -e 'alarm shift; exec @ARGV' $((40 + 30 * $#)) uv run -q mod/tests/$maker "${e#* }" "$dir" "$@"; r=$?; stop "${e% *}"; return $r
}
make_one() {
    set -- "$1" $(mod/ppsspp-test.sh "$iso" "$PWD/build/ppsspp-test/states/$from.ppst"); sleep 3
    PYTHONUNBUFFERED=1 perl -e 'alarm 70; exec @ARGV' uv run -q mod/tests/$maker "$3" "$1" "$dir/$1.new" "$dir/$1.png"; r=$?
    stop "$2"
    [ $r = 0 ] && mv "$dir/$1.new" "$dir/$1.ppst"
}
make_some() { [ $maker = make_saves.py ] && { make_ours "$@"; return; }; r=0; for w in "$@"; do make_one "$w" || { echo "$w: again"; make_one "$w"; } || r=1; done; return $r; }

if [ "$1" = states ]; then # from the start of the game, with a copy of the test profile: its game save stays as it is
    rm -rf build/ppsspp-states; set -- $(PROFILE=ppsspp-states mod/ppsspp-test.sh "$iso"); sleep 2
    PYTHONUNBUFFERED=1 perl -e 'alarm 150; exec @ARGV' uv run -q mod/tests/make_states.py "$2" "$PWD/build/ppsspp-test/states"; r=$?; stop "$1"; exit $r
fi
if [ "$1" = saves ]; then
    shift; [ $# = 0 ] && set -- $all; a=; b=
    while [ $# -gt 0 ]; do a="$a $1"; b="$b $2"; shift; [ $# -gt 0 ] && shift; done
    make_some $a & p=$!; sleep 1.5; make_some $b; r=$?; wait $p && exit $r; exit 1
fi

case " $all " in *" ${1:-?} "*) ;; *) echo "weapons: $all"; exit 1 ;; esac
pgrep -f "PPSSPPSDL --state=$dir/[a-z]*.ppst" > /dev/null && { echo "this game is open already: close it first"; exit 1; }
[ "$dir/$1.ppst" -nt "$iso" ] || { echo "making the save"; make_some "$1" || exit 1; }
[ -d "$home" ] || { mkdir -p "$home/.config/ppsspp/PSP/SYSTEM"; cp build/ppsspp-axe/.config/ppsspp/PSP/SYSTEM/*.ini "$home/.config/ppsspp/PSP/SYSTEM/"; } # the same keys
HOME="$home" XDG_CONFIG_HOME="$home/.config" nohup "${PPSSPP:-/Applications/PPSSPPSDL.app/Contents/MacOS/PPSSPPSDL}" --state="$dir/$1.ppst" "$iso" > "$home/log.txt" 2>&1 &
sleep 4; kill -0 $! 2>/dev/null || { echo "the emulator did not start: $home/log.txt"; exit 1; }
osascript -e "tell application \"System Events\" to set frontmost of (first process whose unix id is $!) to true"; echo "open: $1"
