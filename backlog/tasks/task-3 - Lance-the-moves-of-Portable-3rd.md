---
id: TASK-3
title: 'Lance: the moves of Portable 3rd'
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 10:28'
labels:
  - weapon
milestone: m-0
dependencies: []
priority: medium
type: feature
ordinal: 3000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 15 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done.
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
1. Read we03 of P3 (actions, blows, links, sounds, state machines). 2. Film P3. 3. Motions into the lance's file. 4. mod/src/lance.c. 5. Compare, tests in the school and with a Popo. 6. Switch at 0, CLAUDE.md, README.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Evidence. #1, #2: the same presses in both games (combos, mashing, guard, steps, charge, blows of strength 10 to 60 written into the hunter): same motions, frames within 2-6 (the time of a press), travel within about 8 of 100-370; 24 pictures of the 14 new motions agree. Motion 1:13 of Portable 3rd is used by no code there. #3: lance_hits.py against a Popo: thrust 16, high 19, sweep 15, strong counter 39 (2.4 times a thrust, 2.5 in P3), shield strike 5; a real blow of a Popo starts the counter. The old attacks keep the powers of FU, the new ones are raised by the same 1.1. #5: old thrusts, poke, charge, steps, draw attack, sheathing. #6: MOD_LANCE 0 built and measured: both buttons charge, circle pokes in the guard, the old push back (239). dual_blades.py and long_sword.py pass after the change of combo.c.
#4 is open: every new move plays sounds (lance.py sounds), but four of them (shield 64, 66, 10, sweep 6) are the nearest of FU, not the recordings of Portable 3rd. Also missing: the effects (glow of the strong counter, ring at the shield). Multiplayer and large monsters not tried.

Criterion 4: P3's own sounds (mod/src/more_sounds.h, sounds.c). By correlation of the decoded recordings, P3's 6 and 10 are number 6 of FU in the lances both games have; 64, 66 and the hunters' sound 8 are not in FU and come from the ISO now. lance.py sounds: each move plays exactly the recording of P3's disc; pitch and volume read at the sound driver (LANCE_64 and 66 at 20000 Hz as recorded). more_sounds.py: the bank is right after a change of weapon and for hunters 1 to 4. switch_axe_sound.py passes as before. The same for gunlance (68, 71, hunters' 8, 15, 98) and sword and shield (4, 61, hunters' 8, 13).

Running draw attack against a held monster, running straight at it: ours 8 of 8, FU's own (MOD_LANCE 0) 8 of 8 from the same places; P3 5 of 8 (all 5 from 300 and more; smaller monster). Always in the short motion (1010 / 1130). The move was right, the test ran past the Popo: it now taps L first. lance_hits.py charge, five fresh starts: see commit.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The lance has the moves and buttons of Portable 3rd (mod/src/lance.c, MOD_LANCE): sweep, counter stance with its answers, guard advance, shield strike, steps out of guard and into attacks, charge on SELECT. Verified next to Portable 3rd and by mod/tests/lance.py and lance_hits.py. Open: P3's own recordings for four sounds, effects, push.
<!-- SECTION:FINAL_SUMMARY:END -->
