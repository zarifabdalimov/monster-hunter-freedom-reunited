---
id: TASK-18
title: Make the weapon saves faster
status: To Do
assignee: []
created_date: '2026-12-26 07:22'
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
- [ ] #1 make_saves.py runs loading and menus faster
- [ ] #2 All 12 saves still hold the right weapon and quest
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
