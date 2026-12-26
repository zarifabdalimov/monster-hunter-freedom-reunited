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

**Want to actually play it? Please star this project** ⭐ It keeps me motivated to keep working on it and to come up with new ideas ❤️

Have an idea of your own? [Drop me a message](https://github.com/zarifabdalimov/monster-hunter-freedom-reunited/issues/new) or open a pull request, both are very welcome.

## What is new

In the clips the original game is on the left and the mod on the right. Both get the same buttons at the same moment, shown in the upper right corner.

### Less annoying

**Walk while you drink or eat**, with no flexing pose afterwards.

<img src="docs/media/drink.webp" alt="Walk while you drink or eat: original and mod">

**Gather without tools.** Ore, bug and fishing spots show a label, and circle starts. No pickaxes, nets or bait needed. Here the bag is empty:

<img src="docs/media/tools.webp" alt="Gather without tools: original and mod">

**Faster mining.** Press the button quickly to swing the pickaxe faster. (Mining is on square in the original and on circle in the mod.)

<img src="docs/media/mining.webp" alt="Faster mining: original and mod">

**Take everything at once.** One press empties a plant, honey or bone spot, and a list shows what you got.

<img src="docs/media/gather.webp" alt="Take everything at once: original and mod">

**Free vertical camera.** Up and down on the D-pad tilt it smoothly instead of switching between five fixed heights.

<img src="docs/media/camera.webp" alt="Free vertical camera: original and mod">

### New moves

Every weapon type gets moves from Monster Hunter Portable 3rd, with its motions and timing. Click a weapon to see one of its new combos.

<details>
<summary><b>Great sword</b>: side blow that stuns, strong charge after it</summary>
<br>

<img src="docs/media/great.webp" alt="Great sword: original and mod">

</details>

<details>
<summary><b>Long sword</b>: spirit roundslash, three spirit levels, side fade slash</summary>
<br>

<img src="docs/media/long.webp" alt="Long sword: original and mod">

</details>

<details>
<summary><b>Sword and shield</b>: shield bashes, new jump slash, items with the sword drawn</summary>
<br>

<img src="docs/media/sword.webp" alt="Sword and shield: original and mod">

</details>

<details>
<summary><b>Dual blades</b>: demon gauge, archdemon mode, dash</summary>
<br>

<img src="docs/media/dual.webp" alt="Dual blades: original and mod">

</details>

<details>
<summary><b>Hammer</b>: charges out of combos, side blow, new follow-ups</summary>
<br>

<img src="docs/media/hammer.webp" alt="Hammer: original and mod">

</details>

<details>
<summary><b>Hunting horn</b>: attacks play the notes, no recital mode, songs can be repeated</summary>
<br>

<img src="docs/media/horn.webp" alt="Hunting horn: original and mod">

</details>

<details>
<summary><b>Lance</b>: sweep, counter thrust, guard advance</summary>
<br>

<img src="docs/media/lance.webp" alt="Lance: original and mod">

</details>

<details>
<summary><b>Gunlance</b>: quick reload, charged shells, slam, full burst</summary>
<br>

<img src="docs/media/gunlance.webp" alt="Gunlance: original and mod">

</details>

<details>
<summary><b>Light bowgun</b>: roll and sidestep with the gun drawn, quick shot</summary>
<br>

<img src="docs/media/lightbow.webp" alt="Light bowgun: original and mod">

</details>

<details>
<summary><b>Heavy bowgun</b>: roll with the gun drawn, quick shot, crouched fire</summary>
<br>

<img src="docs/media/heavybow.webp" alt="Heavy bowgun: original and mod">

</details>

<details>
<summary><b>Bow</b>: arc shot, faster coatings</summary>
<br>

<img src="docs/media/bow.webp" alt="Bow: original and mod">

</details>

### A new weapon: the Switch Axe

<img src="docs/media/axe.webp" alt="The Switch Axe: axe mode, sword mode and elemental discharge">

All 71 Switch Axes of Portable 3rd, with both modes, phials, sounds and effects. You can buy, craft and upgrade them in the village, and there is
a lesson for the weapon in the training school.

### A livelier world

Grass, flowers and branches sway in the wind, in the village and in the hunting areas.

<img src="docs/media/wind.webp" alt="Pokke village: plants stand still in the original and sway in the mod">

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
textures, music or sound recordings of the games, only short silent clips that show the changes: you need your own copies. Please do not ask for ISOs or share built ones here.

Like mhfu-decomp, the repository is under [CC0 1.0](LICENSE). That does not cover the games themselves.
