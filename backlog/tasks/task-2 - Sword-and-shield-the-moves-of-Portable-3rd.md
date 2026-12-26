---
id: TASK-2
title: 'Sword and shield: the moves of Portable 3rd'
status: In Progress
assignee: []
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 09:11'
labels:
  - weapon
milestone: m-0
dependencies: []
priority: medium
type: feature
ordinal: 2000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 8 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done. The smallest list of the melee weapons.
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
1. Read we01 (file 1426): actions, attack rows, what follows, sounds. 2. Measure P3 with build/saves/3rd/sword.ppst. 3. Motions into 3401, sword_shield.c on the engine of combo.h. 4. Compare with P3, tests in the school and against a Popo. 5. CLAUDE.md, README, switch at 0.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Evidence. 1, 2: about 50 combos and press windows pressed in both games at once from open-field states: same motions, travel within a few units, frames within one tick (2 frames), up to two ticks for a lunge out of a side hop when the button comes at the last moment. No move of this weapon loops. Pictures of 8 moves at the same frames in both games: same poses. 3: sword_shield_hits.py: 11 blows do 0.70-0.88 of the power of P3 in damage, the first attack repeated four times hits each time. Stun: the game adds 10, 15, 15 for the three blows of the shield and 0 for the blade (seen with a breakpoint, percent of the zone set to 100: a Popo has 0). 4: sword_shield_sound.py reads what reaches the sound chip; the sounds are those of the bank of FU that do the same job, not the recordings of P3; not listened to. 5: sword_shield.py: draw, guard, roll, hop, sheathe, bounce, items. 6: with MOD_SWORD_SHIELD 0 the same buttons give the same motions and travel as the unmodified code. combo.c changed: dual_blades.py, dual_blades_hits.py and long_sword.py pass. Not tested: large monsters (stun in play), multiplayer. Pushing is left to the coordinator (DoD 4).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The sword and shield has all moves of Portable 3rd (mod/src/sword_shield.c, switch MOD_SWORD_SHIELD), measured next to the original and tested in the game: sword_shield.py, sword_shield_hits.py, sword_shield_sound.py pass. Committed on agent/sword, not pushed.
<!-- SECTION:FINAL_SUMMARY:END -->
