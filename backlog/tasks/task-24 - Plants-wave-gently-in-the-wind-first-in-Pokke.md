---
id: TASK-24
title: 'Plants wave gently in the wind, first in Pokke'
status: Done
assignee:
  - '@claude'
created_date: '2026-12-26 13:48'
updated_date: '2026-12-26 16:14'
labels:
  - graphics
milestone: m-4
dependencies: []
priority: medium
type: feature
ordinal: 24000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The user looked at the trees, small flowers and grass of Pokke Village and finds them static. They want a gentle waving as if by wind. Not known yet: how a stage stores its plants, and whether they can be told apart from the ground and the houses. Pokke is the trial; the hunting areas only after the user has seen it.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 In Pokke grass, flowers and small plants sway gently at the top while their roots stay in place, not all in step
- [x] #2 Trees move only where it looks right; trunks, houses, ground and people do not move
- [x] #3 No gaps, flicker or lost pictures per second, measured with and without
- [x] #4 The user has seen it in Pokke and says whether the hunting areas follow
- [x] #5 The switch at 0 gives the original game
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
1. Find the models of the village in memory and on the disc, their parts and textures; which parts are plants
2. Find who draws them, and the cheapest place to move vertices or a matrix for each frame
3. Trial on one plant, film it; then the rest of Pokke behind a switch
4. Speed, original build, show the user
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Works in Pokke: 637 of 1176 corners move, at most 19 units, at most 7.4 in a fifth of a second; 539 (roots, trunks) stay; not in step. wind.py: village, house and back, quest and back. build.sh original equal. 30 pictures a second in PPSSPP as before; the time it costs was not measured with and without. Open: the user looks at it and decides about the hunting areas.

The user: looks amazing, wants the farm and hunting areas. Plan: milestone Wind in all areas. Open here: the time with and without, measured in the task for any area.

Village: the longest tick is 33.4 ms with and without wind; the farm tree and the village have no gaps in pictures one second apart.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The plants are described in mod/wind, wind.c moves them in both models of an area. Verified in the game by mod/tests/wind.py: they move, all have room, the longest tick stays 33.4 ms; the list of areas is mod/wind/README.md.
<!-- SECTION:FINAL_SUMMARY:END -->
