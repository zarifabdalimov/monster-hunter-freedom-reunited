---
id: TASK-28
title: 'Wind: Forest and Hills, day and night'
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
ordinal: 28000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Meadows with bushes, trees and ivy, 12 of 13 areas, about 35 pictures. Trees here are large round crowns, which Pokke does not have.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Grass, bushes and crowns sway in day and night
- [x] #2 Ivy on walls and hanging plants move less than free ones or not at all
- [x] #3 No gaps between crowns and trunks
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
