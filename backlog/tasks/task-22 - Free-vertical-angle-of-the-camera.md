---
id: TASK-22
title: Free vertical angle of the camera
status: Done
assignee:
  - '@claude'
created_date: '2026-12-26 12:57'
updated_date: '2026-12-26 13:09'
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
- [x] #1 Holding up or down moves the camera smoothly and it stays at any height where the button is released
- [x] #2 The five old views can still be reached, and the range is not smaller than before
- [x] #3 Inverted camera setting, aiming with bow and bowguns, village and changing areas still work
- [x] #4 A switch at 0 gives the original camera
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [x] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Hook the quest camera func_08886E50: a height that is a fraction, rows of its table blended for it
2. A little more range at both ends if it looks right
3. Test camera.py with angles, inversion, village, area; pictures; original build
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
mod/tests/camera.py passes: held and let go, 66 degrees down to 28 up, the five old views at 43, 36, 11.5, -3.4 and -18.4 degrees, inverted option, area change. bow (aim up and down), heavy bowgun, long sword, hammer and bow hit tests pass; build.sh original equal. Village: this camera never runs there, nothing changes. Not tried: narrow caves, arenas, multiplayer, playing by hand.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Up and down on the D-pad tilt the quest camera freely instead of through five views (MOD_FREE_CAMERA). Verified by camera.py, weapon tests, pictures of every view and the original build.
<!-- SECTION:FINAL_SUMMARY:END -->
