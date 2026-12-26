---
id: TASK-14
title: 'Draw attack while running: the axe leaves the back too early'
status: To Do
assignee: []
created_date: '2026-12-26 07:21'
labels:
  - axe
milestone: m-1
dependencies: []
priority: low
type: bug
ordinal: 14000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In the running draw attack the axe is in the hand up to 4 frames before Portable 3rd does it. Seen in films side by side.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The axe changes from back to hand at the same frame in both games
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
