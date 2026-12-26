---
id: TASK-16
title: With all switches off the build equals the original game
status: To Do
assignee: []
created_date: '2026-12-26 07:21'
labels:
  - test
milestone: m-3
dependencies: []
priority: medium
type: task
ordinal: 16000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The rule of the project is that every change can be turned off. That was never checked as a whole since the weapons, icons and files were added.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 With all switches 0 the code in the ISO equals the original byte by byte, or each difference is listed with its reason
- [ ] #2 One command checks it
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
