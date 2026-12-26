---
id: TASK-19
title: Renew the old test states
status: Done
assignee:
  - '@tools-agent'
created_date: '2026-12-26 07:22'
updated_date: '2026-12-26 08:47'
labels:
  - test
milestone: m-3
dependencies: []
references:
  - mod/tests/drive.py
priority: medium
type: chore
ordinal: 19000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The states popo and axe_quest hold code and motions from before. That already caused false failures (wild swings, discharge) which cost more time than the fix.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 popo and axe_quest are made on the current build by a script that can run again
- [x] #2 The hit tests of all weapons pass from the new states without writing old parts over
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
1. Explore the way from the start of the game (Continue) to a quest with Popo, by buttons
2. mod/tests/make_states.py makes popo and axe_quest on the current build, called by mod/play.sh states
3. The hit tests check that the state holds the current build (no loops() needed) and run from the new states
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
mod/play.sh states (mod/tests/make_states.py, village.py): from the title by buttons to the village, the chief, area 99; writes axe_village, popo, axe_quest in 54 s. Run 3 times, same result.
mod/tests/hits.sh runs all *_hits.py from popo, two at a time, makes the states first when the ISO is newer. After a rebuild of the states: dual_blades, great_sword, long_sword, switch_axe passed two rounds in a row. They no longer patch: current() in drive.py compares code and motions with the build, writes nothing, and fails for an old state. loops() is gone.
great_sword, long_sword and dual_blades still get their weapon type and motion file by other_weapon(), since the hunter of popo wears the axe.
Changed in switch_axe_hits: the Popo is moved away before the last part (one run lost the R button there; its push is the probable cause, not proven), and the discharge runs at half speed as the wild swings do (one run lost presses).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
popo, axe_quest and axe_village are made by a script on the current build; the hit tests of all four weapons pass from them without writing old parts over.
<!-- SECTION:FINAL_SUMMARY:END -->
