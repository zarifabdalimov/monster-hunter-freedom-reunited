---
id: TASK-16
title: With all switches off the build equals the original game
status: Done
assignee:
  - '@tools-agent'
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 08:47'
labels:
  - test
milestone: m-3
dependencies: []
priority: medium
type: task
ordinal: 16000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The rule of the project is that every change can be turned off. That was never checked as a whole since the weapons, icons and files were added.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 With all switches 0 the code in the ISO equals the original byte by byte, or each difference is listed with its reason
- [x] #2 One command checks it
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
1. One command, mod/build.sh original: a clone of the project in build/original with every MOD_ switch (0|1) of every header at 0, found by pattern, so the real headers are never touched
2. The usual build there (compile, native link, make_iso.py), then compare every linked module and the whole ISO with the original
3. Explain or remove each difference; test that the command fails when something is changed outside a switch
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
mod/build.sh original (mod/tools/check_original.py). Result: BOOT.BIN, game_task, lobby_task (the three modules with changes in src/) and the whole ISO equal the original, SHA-1 b67f57e2ea0d5a31d3c58eb0c7e54c4ef47ea838, the number in mod/README.md. No allowed differences are needed.
Proof that it can fail: one constant changed outside a switch in unit_0884D878.c -> DIFFERENT BOOT.BIN 1 bytes, exit 1. A new switch put into mod_moves.h was found without a list. Killed in the middle of a link: the project's headers are as before, the next run finishes and passes. A switch that is not written as 0|1 stops the check with a message.
DoD 1: the ISO is identical to the original, so there is nothing else to try in the game.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
One command, mod/build.sh original, builds in a clone with every switch at 0 and compares each linked module and the ISO with the original. Everything is equal, byte by byte.
<!-- SECTION:FINAL_SUMMARY:END -->
