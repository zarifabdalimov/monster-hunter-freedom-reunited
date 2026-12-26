---
id: TASK-1
title: 'Hammer: the moves of Portable 3rd'
status: To Do
assignee: []
created_date: '2026-12-26 07:21'
labels:
  - weapon
milestone: m-0
dependencies: []
references:
  - mod/src/combo.h
  - mod/src/dual_blades.c
priority: high
type: feature
ordinal: 1000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 14 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done. Its actions, step tables and lists of what follows are already read (module we02, addresses in CLAUDE.md, "Hammer started"); no code yet. Its charge is separate code, unlike the other weapons.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every move and combo that Portable 3rd adds to this weapon can be done with the same buttons
- [ ] #2 Motions, frames, travel and repeats are measured in both games with the same buttons and agree, loops included
- [ ] #3 The new attacks hit a monster, with powers in proportion to those of Portable 3rd
- [ ] #4 The sounds of the new moves play
- [ ] #5 The old moves that Portable 3rd keeps still work
- [ ] #6 A switch turns the weapon back to the original
- [ ] #7 The charge has the levels of Portable 3rd and each level its own attack
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->
