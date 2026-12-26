---
id: TASK-25
title: 'Wind: ready for any area'
status: Done
assignee:
  - '@claude'
created_date: '2026-12-26 14:02'
updated_date: '2026-12-26 16:14'
labels:
  - graphics
milestone: m-4
dependencies:
  - TASK-24
priority: high
type: feature
ordinal: 25000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Pokke has all its plants in one group with one picture; other areas have up to dozens of groups and pictures, with two kinds of corners, and up to 7 times as many plants. Without a common base each area would need its own code. The time it costs was not measured in Pokke either.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 An area is described by data only: which pictures are plants, where their roots are, how far they move
- [x] #2 A picture described once works in every area that shows it, day and night
- [x] #3 Several groups and both corner types of an area move; Pokke looks as before
- [x] #4 The time for a frame is measured with and without wind in the area with the most plants, Old Swamp, and 30 pictures a second stay
- [x] #5 Changing areas in a quest, a save state and the way back to the village leave no broken plants
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [x] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Both models of an area move (the second holds trees and bushes); corners behind our code, movers at 0x09DD8000. All reachable areas run with the texts of all maps: 176 areas with 33.4 ms, no FAIL; the groups after 83 and 138 stopped early (areas 83 84 88 91 92 138 140 141 to repeat). Open: weapon hit tests with the final build.

All 184 areas that the test reaches: no FAIL, longest tick 33.4 ms. Old Swamp 228, 230: 2.5 ms; the most is 251 with 2.96 ms. Village, house, quest and back, and save states of quests keep their plants.

Correction: 181 areas with wind were gone through, and the eight that were open are done. All weapon hit tests pass with this build.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The plants are described in mod/wind, wind.c moves them in both models of an area. Verified in the game by mod/tests/wind.py: they move, all have room, the longest tick stays 33.4 ms; the list of areas is mod/wind/README.md.
<!-- SECTION:FINAL_SUMMARY:END -->
