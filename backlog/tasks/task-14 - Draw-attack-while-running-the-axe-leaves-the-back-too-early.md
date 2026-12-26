---
id: TASK-14
title: 'Draw attack while running: the axe leaves the back too early'
status: Done
assignee:
  - '@agent-axe'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 10:40'
labels:
  - axe
milestone: m-1
dependencies: []
priority: low
type: bug
ordinal: 14000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In the running draw attack the axe is in the hand up to 4 frames before Portable 3rd does it. Seen in films side by side.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The axe changes from back to hand at the same frame in both games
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
1. Film the running draw attack in both games frame by frame. 2. Compare hand and frame. 3. Fix h_hand, film again.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Both games filmed frame by frame while running (one picture for each game frame, frame number read from memory). The number of the hand was already equal (back 0, left 2, right 30), but this engine draws the pose one game frame later than that number, so the axe sat in a hand still running. Now 4 and 32: back to left and left to right happen in the same pose as in Portable 3rd. Tests switch_axe.py axe, switch_axe_hits.py pass. The standing draw and sheathing keep P3's frames; not filmed for the same offset.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
h_hand switches one game frame later in the running draw attack; the drawn axe changes hands in the same pose as in Portable 3rd.
<!-- SECTION:FINAL_SUMMARY:END -->
