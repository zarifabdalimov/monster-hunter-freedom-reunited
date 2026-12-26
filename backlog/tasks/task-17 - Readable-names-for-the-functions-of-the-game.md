---
id: TASK-17
title: Readable names for the functions of the game
status: To Do
assignee: []
created_date: '2026-12-26 07:22'
labels:
  - cleanup
milestone: m-3
dependencies: []
references:
  - mod/src/moves.h
priority: low
type: chore
ordinal: 17000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The code calls about 80 functions by address (func_088673CC). Each new session has to look up what they do. A full rename was estimated at 30-45 minutes and is not decided; the small way is one header with names that new code uses.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 One header names the functions that the weapons share, each with its address
- [ ] #2 New weapon code uses the names
- [ ] #3 The compiled code is the same as before
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
