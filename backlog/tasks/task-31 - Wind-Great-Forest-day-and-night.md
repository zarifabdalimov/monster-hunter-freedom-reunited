---
id: TASK-31
title: 'Wind: Great Forest, day and night'
status: Done
assignee: []
created_date: '2026-12-26 14:02'
updated_date: '2026-12-26 16:14'
labels:
  - graphics
milestone: m-4
dependencies:
  - TASK-27
priority: medium
type: feature
ordinal: 31000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The greenest map, in all 10 areas, and the most work: about 90 pictures, ferns, moss, hanging vines, high grass.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Grass, ferns, bushes and crowns sway in day and night
- [x] #2 Hanging vines swing from their upper end
- [x] #3 30 pictures a second stay in the fullest area
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [x] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The plants are described in mod/wind, wind.c moves them in both models of an area. Verified in the game by mod/tests/wind.py: they move, all have room, the longest tick stays 33.4 ms; the list of areas is mod/wind/README.md.
<!-- SECTION:FINAL_SUMMARY:END -->
