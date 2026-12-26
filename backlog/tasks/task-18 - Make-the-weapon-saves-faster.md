---
id: TASK-18
title: Make the weapon saves faster
status: Done
assignee:
  - '@tools-agent'
created_date: '2026-12-26 07:22'
updated_date: '2026-12-26 08:47'
labels:
  - test
milestone: m-3
dependencies: []
references:
  - mod/tests/make_saves.py
priority: low
type: enhancement
ordinal: 18000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
All 12 saves of our build take about 2.5 minutes after each build, mostly loading at normal speed. Those of Portable 3rd already use fast-forward for that.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 make_saves.py runs loading and menus faster
- [x] #2 All 12 saves still hold the right weapon and quest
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
1. One emulator makes several saves: it loads the school state again
2. Loading, menus and lesson at speed 300, waits for states of the game instead of times
3. Load all 12 saves again and check weapon, quest and control
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
mod/play.sh saves: 72 s for all 12 (about 150 s before, by this task's description), one save 13 s. Each of the 12 loaded again: right weapon type and quest 20008-20019, the hunter runs, draws and walks. The pictures show the right weapon. Saves of Portable 3rd go the old way, tried with the axe.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
make_saves.py makes several saves in one emulator at speed 300; all 12 in 72 seconds, each checked by loading it.
<!-- SECTION:FINAL_SUMMARY:END -->
