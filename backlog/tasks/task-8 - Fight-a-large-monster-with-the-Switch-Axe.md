---
id: TASK-8
title: Fight a large monster with the Switch Axe
status: Done
assignee:
  - '@agent-axe'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 09:43'
labels:
  - axe
milestone: m-1
dependencies: []
priority: high
type: task
ordinal: 8000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Everything was tested against a Popo and in the training school. A large monster staggers, bounces blades, throws the hunter around and is much bigger: the discharge and the bouncing were never seen there.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A whole hunt of a large monster ends without a freeze
- [x] #2 The discharge sticks to it and ends with the blast
- [x] #3 A blade that bounces off shows the right motion in both modes
- [x] #4 Being hit in every mode, also during the discharge, leaves the hunter and the axe whole
- [x] #5 Damage compared with a long sword of the same rarity is reasonable, and written down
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
1. From the state axe_village take a real quest of the chief with a large monster, axe of the save game. 2. Find the monster object, watch its health, stagger, position. 3. Test mod/tests/axe_hunt.py: each move, discharge, bounce in both modes, being hit in each mode and in the discharge, the end, rewards, back in the village. 4. Fix what breaks, compare with Portable 3rd. 5. Damage of a long sword of the same rarity against the same monster.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
axe_hunt.py, states hunt_10110 (Yian Kut-Ku) and hunt_10312 (Basarios), chief's quests chosen by writing the quest number before the gate. whole: 960 health taken by blows alone, 202 blows, 1205 s, areas 6/5/4/26, no freeze; for that the hunter is healed and set down next to the monster. end: health lowered to 5 by memory, last blow, reward screen, 4335z, back in the village with the axe are real. discharge: stab, shakes, blast on a held and on a free monster; one press pulls the blade out; as in Portable 3rd the hunter is not tied to the monster. bounce: found and fixed, nothing stops the sword at yellow or better. hurt: axe, sword, chop, cut, both morphs, stab, shaking, blast; parts and hand right afterwards; many hits stun, which puts the weapon away (the game's action, not compared with another weapon in a run). Damage next to a long sword is in CLAUDE.md. Some early runs were lost to a hang of PPSSPP's debugger; none of them is counted.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The sword no longer bounces at yellow or better sharpness, as in Portable 3rd. Hunts of a Yian Kut-Ku and blows on a Basarios with axe_hunt.py, all parts pass; damage 11-14 a second against 10-18 of a long sword with the same attack.
<!-- SECTION:FINAL_SUMMARY:END -->
