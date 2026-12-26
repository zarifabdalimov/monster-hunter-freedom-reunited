---
id: TASK-19
title: Renew the old test states
status: To Do
assignee: []
created_date: '2026-12-26 07:22'
labels:
  - test
milestone: m-3
dependencies: []
references:
  - mod/tests/drive.py
priority: medium
type: chore
ordinal: 19000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The states popo and axe_quest hold code and motions from before. That already caused false failures (wild swings, discharge) which cost more time than the fix.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 popo and axe_quest are made on the current build by a script that can run again
- [ ] #2 The hit tests of all weapons pass from the new states without writing old parts over
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
