---
name: try-weapon
description: Open the modded game with a chosen weapon, ready to fight, or refresh the save states of all weapons after a build. Use when the user wants to try, test or see a weapon or a move ("let me try the axe", "open the game with dual blades"), and after a change to a weapon.
---

# Try a weapon

There is a save state for each of the 12 weapons: in its quest of the training school, the lesson closed, the hunter ready to draw.

    mod/play.sh axe              # opens the game with this weapon; the user can type /load-save unite axe
    mod/play.sh 3rd axe          # the same in Portable 3rd: /load-save 3rd axe
    mod/play.sh saves            # makes all 12 saves again, two at a time, 2-3 minutes: run it in the background
    mod/play.sh saves axe great  # only these

Weapons: `sword` (sword and shield), `dual`, `great`, `long`, `hammer`, `horn`, `lance`, `gunlance`, `lightbow`, `heavybow` (bowguns), `bow`, `axe`.

## After a change

1. `mod/build.sh iso`; check the exit code.
2. One quick check of the changed move: its test in `mod/tests`, only the part that matters.
3. `mod/play.sh <weapon>`, so the user can play at once. Tell them the buttons for what changed, and that the full tests still run.
4. The full tests of that weapon in the background. Commit when they pass. Tell the user if one fails.

## Rules

- A save state holds the code of its build. `play.sh` makes the save again when `build/mhfu-mod.iso` is newer (about 25 seconds), so never
  open an old one by hand. Restarting the emulator alone does not help if an old state is loaded.
- Never build while the user's game is open: the ISO is written in place. Ask the user to close it; do not end their process.
  `play.sh` stops with a message if a weapon save is open already.
- F2 in the game writes the user's own slot in `build/ppsspp-axe`. That slot is theirs: do not overwrite it.
- Real progress belongs in a save of the game (the bed): it works with every build.
- Docker is not needed for this, only for a build. The saves are game data and stay in `build/saves`, never in git.
- The picture `build/saves/<weapon>.png` shows what a save looks like. Look at it if a weapon seems wrong.

## Portable 3rd, to compare

`mod/play.sh 3rd <weapon>` opens the original in a quest with the first weapon of that kind, on the back. Its code never changes, so its
saves (`build/saves/3rd`, `mod/play.sh 3rd saves`) are made only once. Both games can be open at once.

For a script: `mod/ppsspp-test.sh <iso of P3> build/saves/3rd/<weapon>.ppst` prints pid and port. The hunter is the object 0x9541310: +0x62 weapon
type, +0x80 position, +0x18E motion, +0xF74 frame (float), +0x510 stamina (float, 600 is full). Triangle draws the weapon.
Before a move is ported: measure motion and frames in both games with the same buttons, as `mod/tests/wild_swing.py` does.

## Speed of the emulator

PPSSPP can run the game faster or slower, which often saves more time than anything else.

- In a script: `await g.ask('game.speed.set', percent=300)`, and `percent=100` again before anything is measured. The user holds Tab.
- **Faster** for waiting: loading, the title, menus, lessons, walking, a gauge that fills, stamina that comes back, a quest that must end.
- **Normal** for what depends on timing: combos, presses at a frame, damage. At high speed presses are lost and frames are missed between two looks.
- **Slower** (20-50) for films next to Portable 3rd, and for many quick presses in a row (wild swings, discharge).
- Waits in seconds (`asyncio.sleep`) do not follow the speed: at 50 the hunter needs twice as long to land. Wait for a state of the game
  (a motion, a frame, an address) where possible, or change the speed only after the wait.

## Keys of the user's game

I J K L stick, S triangle, X circle, Z cross, A square, W is R, Q is L, Tab fast forward, F2 save state, F4 load it.

## If a save fails

`mod/tests/make_saves.py` (Portable 3rd: `make_saves_p3.py`, from the state `p3_gate_axe`) says which weapon type and quest it found. It starts from the state `school` of the test profile, turns to the page of
the weapon and answers YES. A lost button press is the usual reason; `play.sh` tries a second time by itself.
