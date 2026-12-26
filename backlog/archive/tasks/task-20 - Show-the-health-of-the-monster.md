---
id: TASK-20
title: Show the health of the monster
status: To Do
assignee: []
created_date: '2026-12-26 07:22'
labels:
  - idea
milestone: m-2
dependencies: []
priority: low
type: spike
ordinal: 20000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
An idea, not decided: the newer games hint at how a monster is doing. The health is at 0x2E4 of the monster (seen on a Popo), large monsters were never looked at.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The health of a large monster can be read in memory during a hunt
- [ ] #2 The player has seen a proposal and decided whether and how it is shown
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
