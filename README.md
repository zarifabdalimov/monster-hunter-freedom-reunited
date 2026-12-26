# Monster Hunter Freedom Reunited

**An unofficial gameplay mod for Monster Hunter Freedom Unite (MHFU, PSP), played in the PPSSPP emulator.**

Freedom Unite is still one of the best Monster Hunter games, but parts of it have aged: you stand still to drink a potion, you run out of
pickaxes in front of the ore, and your weapon has fewer moves than in the games that came after.

Freedom Reunited modernizes it without turning it into another game:

- **Remove what annoys.** Less waiting, fewer chores.
- **Add what later games did better.** New moves, and a new weapon.
- **Keep the game itself.** The same monsters, maps, music and slow, weighty hunts. New features come from the Monster Hunter series or fit its style.

> [!NOTE]
> This is a work in progress and there is no ready-made download. You build it from your own copy of the game, see [Build it](#build-it).

## What is new

### Less annoying

- **Walk while you drink or eat**, with no flexing pose afterwards.
- **Gather without tools.** Ore, bug and fishing spots show a label, and circle starts. No pickaxes, nets or bait needed.
- **Faster mining.** Press the button quickly to swing the pickaxe faster.
- **Take everything at once.** One press empties a plant, honey or bone spot, and a list shows what you got.
- **Free vertical camera.** Up and down on the D-pad tilt it smoothly instead of switching between five fixed heights.

### New moves

Every weapon type gets moves from Monster Hunter Portable 3rd, with its motions and timing.

| Weapon | Some of what is new |
|---|---|
| Great sword | Side blow that stuns, strong charge after it |
| Long sword | Spirit roundslash, three spirit levels, side fade slash |
| Sword and shield | Shield bashes, new jump slash, items with the sword drawn |
| Dual blades | Demon gauge, archdemon mode, dash |
| Hammer | Charges out of combos, side blow, new follow-ups |
| Hunting horn | Attacks play the notes, no recital mode, songs can be repeated |
| Lance | Sweep, counter thrust, guard advance |
| Gunlance | Quick reload, charged shells, slam, full burst |
| Bowguns | Roll and sidestep with the gun drawn, quick shot, crouched fire for the heavy bowgun |
| Bow | Arc shot, faster coatings |

### A new weapon: the Switch Axe

All 71 Switch Axes of Portable 3rd, with both modes, phials, sounds and effects. You can buy, craft and upgrade them in the village, and there is
a lesson for the weapon in the training school.

### A livelier world

Grass, flowers and branches sway in the wind, in the village and in the hunting areas.

The buttons for all moves are in [`mod/README.md`](mod/README.md).

## Good to know

- **Made for PPSSPP.** It has never been tried on a real PSP or Vita. It would need custom firmware there, and may crash or run slowly.
- **European version only**: ULES01213, v1.01.
- **Multiplayer is not supported** and has never been tried.
- **Do not use DATA INSTALL** in the game's menu: the mod does not work with installed data.
- **Back up your save** before you play.

## Build it

The build is only set up for a Mac with Apple silicon so far. The first one takes about half an hour, later ones seconds to minutes.

You need:

- [Docker](https://www.docker.com/), [uv](https://docs.astral.sh/uv/), Python from [Homebrew](https://brew.sh/) and [PPSSPP](https://www.ppsspp.org/)
- your own ISO of Monster Hunter Freedom Unite, ULES01213 (SHA-1 `b67f57e2ea0d5a31d3c58eb0c7e54c4ef47ea838`)
- for the new moves and the Switch Axe: your own ISO of Monster Hunter Portable 3rd, ULJM05800

Clone the repository with its submodules:

```sh
git clone --recursive https://github.com/zarifabdalimov/monster-hunter-freedom-reunited.git
cd monster-hunter-freedom-reunited
```

Put the ISOs into this folder. For Portable 3rd, also run that game in PPSSPP and save its memory from `0x08800000` to `0x0A000000` as
`build/p3rd/ram.bin`. Then:

```sh
docker build --platform linux/amd64 -t mhfu-build mod
mod/build.sh setup                 # once: compiler and game files
mod/build.sh                       # once: the original game, to compare with
uv run mod/tools/switch_axe.py     # the Switch Axe, from Portable 3rd
uv run mod/tools/new_moves.py      # the new moves, from Portable 3rd
mod/build.sh iso                   # writes build/mhfu-mod.iso
```

Open `build/mhfu-mod.iso` in PPSSPP.

Without Portable 3rd, skip the two `uv` commands and set `MOD_SWITCH_AXE` in [`include/mod_axe.h`](include/mod_axe.h) and all switches in
[`include/mod_moves.h`](include/mod_moves.h) to 0.

Each change has a switch like these, so you can turn off what you do not like. With all of them off, the build is the original game, byte by byte.

## How it works

Freedom Reunited is built on top of [**mhfu-decomp**](https://github.com/YggdrasziI/mhfu-decomp) by YggdrasziI, a decompilation that turns the game back into
readable C code. That project aims to reproduce the original game exactly. This one starts from there and changes how the game plays. Without that work, this mod
would not exist.

| Folder | What it is |
|---|---|
| [`mod/`](mod) | our code, tools and tests |
| [`include/`](include)`mod*.h` | the switches |
| [`backlog/`](backlog) | what is planned, in progress and done |
| the rest | the decompilation; its introduction is [in its own repository](https://github.com/YggdrasziI/mhfu-decomp#readme) |

Mod-specific bugs and ideas belong in this repository's issues, not in those of mhfu-decomp.

**Use of AI:** nearly all of the mod's code is written with Claude Code. Changes are tested in the running game, and the ported moves are compared with
Portable 3rd. The notes in [`CLAUDE.md`](CLAUDE.md) are for the AI, but they are also the best technical reference for modders.

## Credits and legal

- [YggdrasziI/mhfu-decomp](https://github.com/YggdrasziI/mhfu-decomp), the base of this project
- [pggkun](https://github.com/pggkun), whose [damage numbers](https://github.com/pggkun/mhfu_damage_numbers) and
  [target camera](https://github.com/pggkun/mhfu_target_camera) mods served as examples

This is an unofficial fan project, not affiliated with or endorsed by Capcom. Monster Hunter is a trademark of Capcom. The repository contains no ISOs, models,
textures, music or sound recordings of the games: you need your own copies. Please do not ask for ISOs or share built ones here.

Like mhfu-decomp, the repository is under [CC0 1.0](LICENSE). That does not cover the games themselves.
