---
id: TASK-4
title: 'Gunlance: the moves of Portable 3rd'
status: In Progress
assignee:
  - '@agent-gunlance'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 08:52'
labels:
  - weapon
milestone: m-0
dependencies: []
priority: medium
type: feature
ordinal: 4000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 13 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done.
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
1. Read P3 module we09: actions, blows, links, sounds, ammunition. 2. Find FU's gunlance code (type 9): shells, reload, wyvern fire. 3. Film/measure P3. 4. Motions through new_moves.py, tables in mod/src/gunlance.c on combo.h. 5. Tests gunlance.py, gunlance_hits.py, switch at 0. 6. CLAUDE.md, README, notes.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Evidence. Same presses in both games, compared tick by tick (over 45 cases: combos, mashed buttons, stick and R held during moves, charge again and again, draws out of a run): motions, frames (+-4), travel (+-12) and shells agree; pictures of each new motion in both games looked at. gunlance.py (school): 21 checks of combos and magazine, 7 of sounds, all ok. gunlance_hits.py (popo): slam 1.32 of the down slash (43/30 set, other hit zone), charged shells 1.14/1.37/1.14 of a shell (P3's table 1.2/1.45/1.2, rounded down), full burst of 5, 3, 1: all shells hit, 0.97-1.00 of what P3's table gives; three times the weapon's attack leaves a shell the same. MOD_GUNLANCE 0: FU's own actions and combos again. Powers are from P3's tables, not measured on a monster of P3. Gaps: P3's own effects (ours are FU's, larger for a charged shell; FU's muzzle glow stays longer), P3's voice 98 and sounds 68 and 71 have no recording in FU; multiplayer and large monsters not tried; not every line of the follow lists was pressed.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
All moves of P3's gunlance: quick reload, charged shells, slam, full burst, wyvern fire after the slam, the new follow-ups and hops (mod/src/gunlance.c, MOD_GUNLANCE). Verified next to Portable 3rd and with mod/tests/gunlance.py and gunlance_hits.py. Open: push and merge of branch agent/gunlance by the coordinator.
<!-- SECTION:FINAL_SUMMARY:END -->
