---
id: TASK-36
title: Square with a pickaxe or bug net selected does nothing at a spot
status: To Do
assignee: []
created_date: '2026-12-26 16:47'
labels: []
dependencies: []
priority: low
type: bug
ordinal: 36000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Found while filming the clips of README.md: in the original, square with a selected pickaxe mines at ore. In ours nothing happens, because MOD_FREE_TOOLS leaves that branch of func_09AA6D70 out (#if !MOD_FREE_TOOLS). Circle mines, so nobody is stuck, but whoever is used to square presses it in vain, and our notes say that square always uses the item.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Square with a pickaxe selected mines at ore, square with a bug net catches bugs
- [ ] #2 Circle without tools works as before, a potion on square is still drunk
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
