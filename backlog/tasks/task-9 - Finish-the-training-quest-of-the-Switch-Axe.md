---
id: TASK-9
title: Finish the training quest of the Switch Axe
status: To Do
assignee: []
created_date: '2026-12-26 07:21'
labels:
  - axe
milestone: m-1
dependencies: []
references:
  - mod/src/school.c
  - mod/tests/school.py
priority: medium
type: task
ordinal: 9000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Page 12 of "Weapon Usage" starts and can be played, but nobody has finished it. Other weapons begin with a lesson of the instructor, this one does not.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Killing the five Giaprey ends the quest and leads back to the school
- [ ] #2 Failing and giving up lead back, too
- [ ] #3 It is decided whether it gets a lesson and a mark for "completed", and that is done
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
