---
id: TASK-12
title: Check the attack numbers of the Switch Axe
status: In Progress
assignee:
  - '@agent-axe'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 09:43'
labels:
  - axe
milestone: m-1
dependencies: []
priority: low
type: bug
ordinal: 12000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The menus multiply the raw attack with a number for each weapon type (display only): ours shows 4.8, Portable 3rd uses 5.4. It is not checked whether the damage is affected.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 It is known whether damage or only the display differs
- [ ] #2 The number in the menus fits that of Portable 3rd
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
1. See what Portable 3rd shows in its menus. 2. Follow the multiplier (D_0893ABBC) to its users. 3. Give the axe its own number. 4. Measure damage with the number changed.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Display only: D_0893ABBC is read in five places of menus; with 480, 540 and 5400 in it a chop does 32 to the same Popo and +0x420 stays 70. The menus now use 5.4 for the axe (status 378 for raw 70, was 336; equipment 486 for raw 90). AC 2 is left open: Portable 3rd shows the raw attack with no factor for any weapon (50 for the first axe and for the first great sword, seen in its status and equipment pages), so the 5.4 of the task is the factor of the series, not a number on P3's screen. A bare 50 next to a long sword's 336 would mislead in this game. Needs a decision.
<!-- SECTION:NOTES:END -->
