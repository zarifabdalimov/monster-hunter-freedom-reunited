---
id: TASK-27
title: 'Wind: Snowy Mountains, day and night'
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-26 14:02'
updated_date: '2026-12-26 16:15'
labels:
  - graphics
milestone: m-4
dependencies:
  - TASK-25
priority: high
type: feature
ordinal: 27000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The first hunting area: only 4 of its 10 areas have plants (day 98, 95, 99, 6), 8 pictures, and all test states are there. A fight shows whether moving grass disturbs.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Grass, flowers and trees sway in day and night
- [x] #2 Snow, ice, caves and gathering spots stay as they are
- [x] #3 A hunt with the wind keeps 30 pictures a second
- [ ] #4 The user has seen it and says how strong the wind of hunting areas should be
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [x] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Areas 98, 99, 6, 95, 104, 107 checked in the game: longest tick 33.4-33.7 ms with and without wind, at most 1.86 ms a tick (98, 107). 15 (night of 6) has no way that the test finds. Open: a hunt, the user's opinion.

Hunts: Popo in 99 and the states axe_quest, popo: 33.5 ms with and without; large monsters: Kut-Ku (26), Daimyo Hermitaur (149) the same. Open: what the user says about the strength.

2026-12-26: the user will look at the strength later, during own tests, and come back with feedback. Nothing else is open here.
<!-- SECTION:NOTES:END -->
