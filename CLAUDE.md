# MHFU mod: notes for development

Goal: add new mechanics to Monster Hunter Freedom Unite (PSP, Europe, ULES01213 v1.01) in C.
This is a fork of `YggdrasziI/mhfu-decomp` (remote `upstream`), a matching decompilation of this exact release.

- `main` follows upstream without changes of ours. Our work is on `mod`; update with `git merge upstream/main`.
- `mod/`: our tools, container and `mod/README.md` (setup, commands, memory layout). Read it first.
- `include/mod.h`: one switch per change, `#define MOD_<NAME> 0|1`. All at 0 must give the original game.
- `src/`, `include/`, `config/`, `notes/`: upstream. Change them only for a mod, inside `#if MOD_<NAME>`.

## Daily commands

    mod/build.sh iso                     # compile, link what changed, write build/mhfu-mod.iso
    mod/build.sh ninja <object>          # compile one file: build/ULES01213/src/<unit>.c.o
    uv run mod/tools/ppsspp.py <port> …  # live memory, buttons, screenshots

- Docker Desktop must be running. `build/ULES01213` is the verified unmodified build: do not relink it with our
  changes (plain `mod/build.sh` does, and takes over 10 minutes per large module). Use `iso`.
- For a test, run a second PPSSPP with its own `HOME` and `XDG_CONFIG_HOME`, `RemoteDebuggerOnStartup = True` in its
  `PSP/SYSTEM/ppsspp.ini`, and the ISO as argument. Find the port with `lsof -a -p <pid> -iTCP -sTCP:LISTEN`.
  Never touch the user's own PPSSPP process, settings or saves.
- PPSSPP gives a screenshot only while the CPU is paused (`shot` does it). `cpu.resume` has no reply.

## Hard rules

- **A changed function keeps its exact size.** BOOT.BIN and the overlays call each other at fixed addresses. One
  extra instruction moves everything after it. `mod/tools/make_iso.py` refuses such a build. Compare sizes with
  `build/host-binutils/mips-ps2-decompals-size` before and after.
  Longer code must go in unused memory and be called from the original place: **not solved yet**, see below.
- Small edits can change instruction count: `c & 0xFFFF00` is one more instruction than `(c >> 8) << 8`.
- Never commit game data: ISO, `orig/`, `extracted/`, `ghidra/`, `build/`, models, textures, sound.
- No absolute home paths in files (upstream's `tools/common/check_traces.py` refuses them).

## Finding things

- Names are mostly `func_<address>`, `D_<address>` and `Unk…` structures. The address is the one in memory, so
  Ghidra, PPSSPP and the source agree. A unit is `src/unit_<start address>.c`; overlays: `src/overlays/<name>/`.
- `include/unk_*.h` describe the known structures by topic (player, monsters, text, pad, camera, quest...).
- `notes/OVERLAYS.md`: overlay format. `notes/SPLITS.md`: map of BOOT.BIN. `notes/MATCHING.md`: how mwccpsp
  turns C into instructions, useful for keeping a size.
- Ghidra projects: `ghidra/quest.gpr` (BOOT + game_task + game_sub), `ghidra/village.gpr` (BOOT + lobby_task).
- REA (rea.tools) does not accept PSP files on this Mac; Ghidra is used directly.

## What we know

| What | Where |
|---|---|
| Text on the screen: object | `D_08A631A8`, `include/unk_text.h` |
| Text: draw a printf-like string at x, y | `func_08891474(D_08A631A8, x, y, format, ...)` |
| Text: size of the characters | `func_08890DE8(D_08A631A8, w, h)` |
| Text: draws one character, chooses its color | `func_08893894` (`MOD_CYAN_TEXT`) |
| Buttons and stick | `D_08A62C64`, `include/unk_pad.h` |
| Game state (large, role partly known) | `D_089CC438`, `include/unk_game.h` |
| `DATA.BIN` cipher | `func_0884EA1C`, `func_0884EC3C`, `func_0884ECAC`; ours in `mod/tools/mhdata.py` |

Some menus are images (language choice, title), not text.

Assets in `DATA.BIN` (6657 files): 4552 `pmo` models, 4352 `.TMH` texture files (all decode, 10036 images), 280 sounds.
Of 4238 model packages, 3912 convert with the public `mhff` parser; most of the rest are large models, probably
monsters with their mesh in a second part. Animations and skeletons: not studied.

## Open questions

1. Unused memory for new code: where, and how to load it (end of an overlay's slot, a new file, a PPSSPP-only area).
2. Monster structure: health, state, position. First feature proposed: show the health of the monster.
3. Real PSP: a plain executable in `EBOOT.BIN` works in PPSSPP; on hardware not tested.

Add to this file what costs time to find: addresses, structure members, traps.
