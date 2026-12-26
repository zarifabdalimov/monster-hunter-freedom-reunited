---
id: TASK-15
title: Equip dual blades from the item box and start a quest
status: To Do
assignee: []
created_date: '2026-12-26 07:21'
labels:
  - test
milestone: m-3
dependencies: []
priority: high
type: bug
ordinal: 15000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A quest froze while loading when a test changed the weapon by writing memory. That was explained by the test itself (the model of the old weapon stayed loaded), but the real way through the box was never tried. If it freezes there, a player can lose progress.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Dual blades, sword and shield and lance taken from the box in the house start a quest of the village chief
- [ ] #2 The same after wearing the Switch Axe before, and back to it
- [ ] #3 No freeze; if there was one, its reason is written down
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
