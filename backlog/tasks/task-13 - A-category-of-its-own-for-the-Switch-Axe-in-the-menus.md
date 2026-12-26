---
id: TASK-13
title: A category of its own for the Switch Axe in the menus
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 10:43'
labels:
  - axe
milestone: m-1
dependencies: []
priority: low
type: enhancement
ordinal: 13000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In shop, box and lists the axes stand among the long swords, which makes them hard to find.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Shop, smith, box and equipment list show the axes under their own name
- [x] #2 The lists of the other weapons are unchanged
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Write down the lists of shop, smith and box. 2. Add a sixth category to the tables, wrap the two functions that fill the lists. 3. Own place in the sort order of the box, own type name. 4. Compare the lists.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
menus.py: all checks ok. Shop and smith: 5 old categories each hold the same other weapons as before (34 entries), axes only in the sixth. Box: axes together behind the gunlance, other types in the order seen before the change. Bought an axe through the new category (300z, it is in the equipment). Status says Weapon: Switch Axe. build original ok. Not tested: crafting and improving at the smith by buttons, lists at a later progress of the village, an empty category, other languages (the name is English), the guild hall. Weapon usage counts (func_0887E320) still count the axe as a long sword.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Shop and smith have a category Switch Axe, the box sorts the axes as a type of their own, the status names the type. Verified by buttons with mod/tests/menus.py against the lists of the build before, and by pictures. Push is left to the coordinator.
<!-- SECTION:FINAL_SUMMARY:END -->
