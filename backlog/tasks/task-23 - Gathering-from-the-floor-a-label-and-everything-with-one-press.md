---
id: TASK-23
title: 'Gathering from the floor: a label, and everything with one press'
status: Done
assignee:
  - '@claude'
created_date: '2026-12-26 13:15'
updated_date: '2026-12-26 13:37'
labels:
  - gathering
dependencies: []
priority: medium
type: feature
ordinal: 23000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Plants, honey, mushrooms and so on give one item for each press, without a sign on the screen that something is there. The user wants the same label as for ore, bugs and fish, and to press once: everything the spot has, then a list such as Honey x2. Newer games of the series (World, Rise) gather a spot at once, too.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 At a spot on the floor with something left a label with circle appears above the hunter; it goes away when the spot is empty
- [x] #2 One press takes everything that is left, with the odds and skills of the game
- [x] #3 A list shows each item with its number
- [x] #4 Full bag, full stack, things that are carried in both hands and spots without end do not lose more than before or hang
- [x] #5 The switch at 0 gives the original game
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [x] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Hook func_09AAA720: repeat the draw while the spot of kind 0 has something left; collect the messages
2. Label and list drawn with the item box of the quest
3. Test gather.py with spots under the hunter: normal, full stack, full bag, egg, endless, nothing; pictures; original build
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
gather.py: 5 draws of two kinds, full stack, draws of nothing, endless spot (one for each press), ore as before, something carried in both hands (only one), full bag (the game asks, the rest stays), label on and off. Two real spots of area 92: Honey x4, Insect Husk, Mountain Herbs; Ice Crystal x2, Stone. free_tools.py passes; build.sh original equal. A full stack: what does not fit is lost, as in the game when one presses on. Not tried: multiplayer, the gathering skills, gathering out of a crouch.

The user found it: endless spots (honey nests of the bow's training quest, 0xFF) still gave one item for each press. Now one press fills the stack there; gather.py has two checks for it (3 + 7 = 10 of 10; already full).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
One press takes everything from a spot on the floor, with a label before and a list after (MOD_GATHER_ALL). Verified by gather.py, at real spots, and by the original build.
<!-- SECTION:FINAL_SUMMARY:END -->
