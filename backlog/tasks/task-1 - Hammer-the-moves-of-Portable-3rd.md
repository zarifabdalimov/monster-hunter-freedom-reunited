---
id: TASK-1
title: 'Hammer: the moves of Portable 3rd'
status: In Progress
assignee:
  - '@agent-hammer'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 09:02'
labels:
  - weapon
milestone: m-0
dependencies: []
references:
  - mod/src/combo.h
  - mod/src/dual_blades.c
priority: high
type: feature
ordinal: 1000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 14 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done. Its actions, step tables and lists of what follows are already read (module we02, addresses in CLAUDE.md, "Hammer started"); no code yet. Its charge is separate code, unlike the other weapons.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every move and combo that Portable 3rd adds to this weapon can be done with the same buttons
- [x] #2 Motions, frames, travel and repeats are measured in both games with the same buttons and agree, loops included
- [x] #3 The new attacks hit a monster, with powers in proportion to those of Portable 3rd
- [x] #4 The sounds of the new moves play
- [x] #5 The old moves that Portable 3rd keeps still work
- [x] #6 A switch turns the weapon back to the original
- [x] #7 The charge has the levels of Portable 3rd and each level its own attack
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
1. Read we02 (actions, rows, lists, charge, spin, sounds) and measure P3. 2. Combo engine: turn limit, held R, firm moves. 3. hammer.c: tables for the combos, code for spin and charge out of a combo; the game's charge stays. 4. Port 15 motions into file 3399. 5. Same presses in both games, pictures, tests with a monster, switch at 0.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Compared with P3, same presses (about 50 sequences, mashed ones too): same motions in the same order, frames within the sampling (1-3 ticks), travel, turn and stamina share equal; per frame at 20 % speed for the combos and charges. Spin: same number of turns, same steering in both stick settings. Pictures of the new moves in both games looked at.
Tests: hammer.py 1, 2, 3 pass; hammer_hits.py 1, 2 pass; dual_blades(.py, _hits), long_sword(.py, _hits) pass with the changed engine.
MOD_HAMMER 0: circle 124 frames, R tap 4:05 -> 4:07, no charge out of a combo, old motion file: as measured before.
Bounce checked by setting the result of the blow in memory, not on a hard monster. Sounds checked as voices given to the sound chip, not by ear. Not tested: large monsters, multiplayer, the charge skills. Effects are those of FU.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The hammer has all moves of Portable 3rd (mod/src/hammer.c, MOD_HAMMER): 15 motions, combos, charge out of a combo, attacks after each charge, side blow, spin with upswings. Verified next to P3 with the same presses, against a Popo, and with the switch at 0. Left: push.
<!-- SECTION:FINAL_SUMMARY:END -->
