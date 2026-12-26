---
id: TASK-12
title: Check the attack numbers of the Switch Axe
status: To Do
assignee: []
created_date: '2026-12-26 07:21'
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
- [ ] #1 It is known whether damage or only the display differs
- [ ] #2 The number in the menus fits that of Portable 3rd
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
