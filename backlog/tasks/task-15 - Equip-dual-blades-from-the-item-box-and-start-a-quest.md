---
id: TASK-15
title: Equip dual blades from the item box and start a quest
status: Done
assignee:
  - '@tools-agent'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 08:47'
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
- [x] #1 Dual blades, sword and shield and lance taken from the box in the house start a quest of the village chief
- [x] #2 The same after wearing the Switch Axe before, and back to it
- [x] #3 No freeze; if there was one, its reason is written down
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
1. mod/tests/item_box.py: from the village by buttons into the house, weapon from the box, chief, gate, quest, draw, attack, give up, back
2. Dual blades, sword, lance after the axe and back to it; then the other types, the largest models, the equipment sets
3. Reproduce the old freeze and find where it stops
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
All by buttons in the real menus (only the ways are shortened by writing the position), with a copy of the game save of the test profile, whose hunter owns one weapon of each type. In each quest: right type and model, drawn, attacks, put away.
axe > dual > axe, axe > sword > axe, axe > lance > axe: no freeze. Also great, long, hammer, horn, gunlance, bow, both bowguns (drawn only, no ammunition), dual > sword > gunlance > dual, the largest models of dual blades and lance (records 555, 754, written into the box), and axe / dual by the equipment sets.
The old freeze comes back only when a test writes the worn weapon into memory: the village keeps the model of the axe, the second blade has no bones (+0x1094 is 0), func_09A96638 reads through it and the game jumps to a wrong address. The menus load the new model, so a player cannot get there this way.
Not tried: changing weapons in the guild hall, the weapon that the smith upgrades while it is worn.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
No freeze through the item box: every weapon type starts a quest of the chief, also after the Switch Axe and back. The old freeze was made by the test itself; its place and reason are in CLAUDE.md. Test: mod/tests/item_box.py. No change of the game was needed.
<!-- SECTION:FINAL_SUMMARY:END -->
