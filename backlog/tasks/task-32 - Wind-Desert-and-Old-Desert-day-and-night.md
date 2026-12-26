---
id: TASK-32
title: 'Wind: Desert and Old Desert, day and night'
status: Done
assignee: []
created_date: '2026-12-26 14:02'
updated_date: '2026-12-26 16:14'
labels:
  - graphics
milestone: m-4
dependencies:
  - TASK-27
priority: low
type: feature
ordinal: 32000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Dry bushes, grass and palms, 8 and 14 pictures; cacti are drawn in the same pictures and must not bend.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Dry grass, bushes and palms sway in all three maps
- [x] #2 Cacti and dead wood stay still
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
