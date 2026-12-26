---
id: TASK-5
title: 'Hunting horn: the moves of Portable 3rd'
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 09:34'
labels:
  - weapon
milestone: m-0
dependencies: []
priority: medium
type: feature
ordinal: 5000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 23 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done. The largest step: Portable 3rd changed how its notes and songs work, so moves and songs belong together. Split it when the songs turn out to be work of their own.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every move and combo that Portable 3rd adds to this weapon can be done with the same buttons
- [x] #2 Motions, frames, travel and repeats are measured in both games with the same buttons and agree, loops included
- [x] #3 The new attacks hit a monster, with powers in proportion to those of Portable 3rd
- [x] #4 The sounds of the new moves play
- [x] #5 The old moves that Portable 3rd keeps still work
- [x] #6 A switch turns the weapon back to the original
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Decode the actions, combos, attacks and sounds of P3's module we12 (static).
2. Learn how FU keeps notes and songs (0x1102-0x110A, song table, func_09BB11B0) and how the screen shows them.
3. new_moves.py: motions of P3's file 1421 into FU's horn file; MOD_HORN.
4. mod/src/horn.c on the combo engine; attacks give notes, R plays the songs, playing again strengthens.
5. Film and measure P3 and ours with the same presses; hits on a Popo; sounds; old moves; switch at 0.
6. CLAUDE.md, mod/README.md, notes.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Compared with P3 with the same presses: all 36 pairs of attacks, 5 swings before a song, 18 ways to play again (3 places, stick none/left/right, short and long song), rolls, draw attack, R from the sheath, mashed buttons: same actions, motions, frames (+-1 tick for each change of action), travel; the stick at 32 angles; pictures of the new motions side by side.
Tests pass: horn.py 1-4, horn_hits.py 1-3 (damage for a point of power 0.68-0.87, depends on the part of the body), horn_sound.py (17 motions), dual_blades(_hits).py, long_sword(_hits).py. MOD_HORN 0: same motions as the original disc, file 3405 is the original one.
Not done: effects of P3 (coloured rings of the notes, waves while playing), its own sound for each note (we use the note sound of FU), songs that only P3 has, large monsters, multiplayer.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The horn plays as in Portable 3rd: mod/src/horn.c on the combo engine, 21 new motions, notes from attacks, R plays, R again strengthens; songs and their list are those of FU. Open: push (left to the coordinator).
<!-- SECTION:FINAL_SUMMARY:END -->
