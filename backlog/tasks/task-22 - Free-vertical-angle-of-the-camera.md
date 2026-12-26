---
id: TASK-22
title: Free vertical angle of the camera
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-26 12:57'
labels:
  - camera
dependencies: []
priority: medium
type: feature
ordinal: 22000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Up and down on the D-pad only step through five fixed positions of the camera; between the second and the third it jumps by 25 degrees. The user wants any angle. Later games of the series (from Tri on, with a second stick or pad) let the player tilt freely.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Holding up or down moves the camera smoothly and it stays at any height where the button is released
- [ ] #2 The five old views can still be reached, and the range is not smaller than before
- [ ] #3 Inverted camera setting, aiming with bow and bowguns, village and changing areas still work
- [ ] #4 A switch at 0 gives the original camera
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Hook the quest camera func_08886E50: a height that is a fraction, rows of its table blended for it
2. A little more range at both ends if it looks right
3. Test camera.py with angles, inversion, village, area; pictures; original build
<!-- SECTION:PLAN:END -->
