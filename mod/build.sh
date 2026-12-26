#!/bin/sh
# Run the decompilation's build in the container of mod/Dockerfile. See mod/README.md.
set -eu
cd "$(dirname "$0")/.."
run() { docker run --rm --platform linux/amd64 -v mhfu-home:/root -v "$PWD":/work mhfu-build "$@"; }
case "${1:-build}" in
  setup)
    run sh tools/build_gcc404.sh
    iso=$(python3 -c 'import sys; sys.path.insert(0, "mod/tools"); import build_mod; print("./" + build_mod.game_iso().name)')
    run python tools/extract.py --iso "$iso"
    run python tools/overlays.py
    run python tools/configure.py
    # Docker on Apple silicon cannot run the x86_64 wibo ("invalid gdt selector"): use the 32-bit build
    run sh -c 'ninja tools/wibo && wget -q -O tools/wibo.tmp https://github.com/decompals/wibo/releases/download/1.3.0/wibo-i686 &&
      echo "0c84510f18d3236771d31865900b3cf99911541f1c2cda2895f9be287cabe191  tools/wibo.tmp" | sha256sum -c - &&
      chmod +x tools/wibo.tmp && mv tools/wibo.tmp tools/wibo' ;;
  build) shift || true; run ninja -j "${JOBS:-10}" "$@" ;;
  iso) /opt/homebrew/bin/python3 mod/tools/build_mod.py && exec /opt/homebrew/bin/python3 mod/tools/assets.py ;; # the game, then our pictures as a texture pack
  original) exec /opt/homebrew/bin/python3 mod/tools/check_original.py ;; # all switches at 0: is it the original game?
  *) run "$@" ;;
esac
