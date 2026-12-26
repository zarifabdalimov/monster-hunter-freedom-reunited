---
id: TASK-9
title: Finish the training quest of the Switch Axe
status: Done
assignee:
  - '@agent-axe'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 11:01'
labels:
  - axe
milestone: m-1
dependencies: []
references:
  - mod/src/school.c
  - mod/tests/school.py
priority: medium
type: task
ordinal: 9000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Page 12 of "Weapon Usage" starts and can be played, but nobody has finished it. Other weapons begin with a lesson of the instructor, this one does not.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Killing the five Giaprey ends the quest and leads back to the school
- [x] #2 Failing and giving up lead back, too
- [x] #3 It is decided whether it gets a lesson and a mark for "completed", and that is done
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
1. Play 20019 to its end: kill five Giaprey, fail, give up. 2. Find where the completed mark of the weapon quests is kept and drawn, and what starts the lesson. 3. Do what the other pages do if saves stay whole. 4. Extend school.py.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Decision: do as the other weapons do. Lesson: three as for each weapon (merits, the common one for blades, discharge), shown once at the first start and kept in Advice. Completed: CLEAR!! on the page. Both are bits 504 and 505 of the game's array of finished quests (512 bits, 504 used, nothing touches the rest), so the layout of the save does not change; both bits were 0 in the old save of the tests. school_end.py: clear (five Giaprey by blows, their health lowered), fail (reward zero at the second faint) and giveup all pass and lead back to the school. Not tried: writing the save to the memory stick and loading it again (a save state has no stick).

Correction: the quest is lost at the third faint, not the second. The test counted wrongly (it could make one faint count twice, or miss one) and passed by chance. It now counts until the game ends the quest: 3 of 3 runs, equal to the result page.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The quest ends, fails and can be given up, always back to the school; it has the instructor's lessons and the CLEAR!! mark. school_end.py and school.py pass.
<!-- SECTION:FINAL_SUMMARY:END -->
