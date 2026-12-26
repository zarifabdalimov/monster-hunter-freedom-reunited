---
id: TASK-26
title: 'Wind: Pokke Farm, the other Pokke and the Town'
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-26 14:02'
updated_date: '2026-12-26 15:21'
labels:
  - graphics
milestone: m-4
dependencies:
  - TASK-25
priority: high
type: feature
ordinal: 26000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The farm is the user's own wish and small: 316 triangles of grass and flowers in one group, some conifers. It has 16 further files, probably one for each upgrade.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Grass, flowers and trees of the farm sway, in every state of its upgrades
- [ ] #2 Village 66 and the areas of the map Town sway or are named as not needed, with the reason
- [ ] #3 Crops, tools and buildings stay still
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [ ] #2 The tests of what changed pass
- [ ] #3 What was hard to find is in CLAUDE.md
- [ ] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Describe the pictures of the farm, 2. a way into the closed farm for the test, 3. all 16 files
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Farm: all 16 upgrade files load and blow, 471 of 942 corners, 0.27 ms. Their landscape is byte for byte the same; the upgrades are the second model (crops, tools, bug tree) and stay still. Area 66 is the inside of the house.

Open: the big tree of the farm (second model, 9ad22fa0 and d3c95015) stays still, it should sway.
<!-- SECTION:NOTES:END -->
