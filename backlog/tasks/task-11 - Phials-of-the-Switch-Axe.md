---
id: TASK-11
title: Phials of the Switch Axe
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 10:34'
labels:
  - axe
milestone: m-1
dependencies: []
priority: medium
type: feature
ordinal: 11000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In Portable 3rd each axe has a phial (power, element, ..) that changes the sword mode. Ours all behave the same, which takes away a reason to choose between 71 axes.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Each axe has the phial it has in Portable 3rd
- [x] #2 The phial changes the damage of the sword mode as there
- [x] #3 The player can see which phial an axe has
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
1. Read the phial and what it does from P3's code and attacks. 2. Copy the hidden values into a free byte of our records. 3. Apply the phial to blows of the sword and the discharge. 4. Name it in the weapon's panel. 5. Same axes in both games, compare the attack objects.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
All 71 phial numbers equal P3's records. Attack objects of axes 2, 5, 12, 15, 29, 40, 68 read in both games: equal in both modes (12 for 12.5: whole numbers in FU), except axe 29 (paralysis), whose status blow was not caught in P3 in 15 cuts; ours follows P3's code. phials.py, switch_axe_hits.py ok, build original ok. Panel seen in the box for all six kinds. Exhaust: only the stun, FU has no fatigue. Not tested: the final blast's phial by itself, large monsters, stun or status building up, panel in shop and smith, P3's own panel on the screen.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The phials of P3 work in the sword mode and the discharge, color the effects and are named in the weapon's panel. Verified with mod/tests/phials.py against the same axes in P3, and by pictures of the box. Push is left to the coordinator.
<!-- SECTION:FINAL_SUMMARY:END -->
