---
id: TASK-10
title: Effects of the Switch Axe
status: In Progress
assignee:
  - '@effects'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 09:51'
labels:
  - axe
  - effects
milestone: m-1
dependencies: []
priority: medium
type: feature
ordinal: 10000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The blast, the glow of the sword and the sparks of the discharge are missing, so the strongest move looks weak. The format of the effects of Portable 3rd is studied (CLAUDE.md, "Effects of Portable 3rd"), nothing is ported. The dual blades and the long sword miss effects as well and can use the same way.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Discharge and blast show an effect like that of Portable 3rd
- [x] #2 The sword mode shows its glow
- [x] #3 No slowdown and no freeze with several effects at once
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
1. Tool mod/tools/axe_effects.py: from the ISO of P3 the axe's set of effects (file 5128) as it is, and of the banks 5103-5108, 5127 only the groups and pictures it uses, as triangles for our own drawing: build/new_files/axe_effects.raw.
2. mod/src/effects.c: a small player of P3's effect format (emitters, particles, curves), read from its code; each particle is an element of FU's own transparent layer (7), which sorts by depth. FU's own effects are hard-coded and cannot read sets.
3. Switch MOD_AXE_EFFECTS in include/mod_axe.h; one function takes the phial and gives colours and effect numbers.
4. Triggers at P3's frames (we08): cuts, morphs, stab, shaking, blast; small hook in axe.c.
5. Film both games at the same frames, compare; test with several effects, leaving the area, frame time with and without.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Filmed both games tick by tick at the same frames: stab 36-80, blast 12-28, sparks 102-116, cuts 1120/1121/1129, mode changes 1140/1141: same shapes, colors and ticks. P3 has no glow while standing with the sword, only in cuts and the discharge; ours neither.
Speed (emulated clock): every tick of the discharge 33.4 ms with and without effects; 20 blasts at once, 80 particles: longest tick 33.5 ms.
Endless effects running while the hunter goes to another area and while the quest is abandoned: cleared, the game goes on.
Tests: switch_axe_effects moves 10 ok, area 6 ok; switch_axe axe 13, sword 19; switch_axe_hits 12; switch_axe_sound 7; dual_blades 23; long_sword 10. mod/build.sh original: equal to the original game.
Phials 1-5 (for TASK-11): phial_of() in mod/src/axe_effects.c; all rows play in our game, not compared with P3.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The axe shows P3's own effects: sparks when the parts lock, glow in cuts, stab, shaking, blast, smoke. mod/src/effects.c plays P3's format from data that mod/tools/axe_effects.py takes from the ISO; mod/src/axe_effects.c starts them at P3's frames. Verified side by side with P3 and by mod/tests/switch_axe_effects.py. Open: the push.
<!-- SECTION:FINAL_SUMMARY:END -->
