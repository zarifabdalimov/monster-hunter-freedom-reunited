---
id: TASK-17
title: Readable names for the functions of the game
status: Done
assignee:
  - '@claude'
created_date: '2026-12-26 07:22'
updated_date: '2026-12-26 07:27'
labels:
  - cleanup
milestone: m-3
dependencies: []
references:
  - mod/src/moves.h
priority: low
type: chore
ordinal: 17000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The code calls about 80 functions by address (func_088673CC). Each new session has to look up what they do. A full rename was estimated at 30-45 minutes and is not decided; the small way is one header with names that new code uses.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 One header names the functions that the weapons share, each with its address
- [x] #2 New weapon code uses the names
- [x] #3 The compiled code is the same as before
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
1. mod/src/names.h: prototypes of the shared functions, each with a #define of a readable name to its func_<address>.
2. Replace the calls in mod/src (HOOK/ORIG keep the address: they paste the name).
3. Compare build/mod/hooked/extra.bin and the objects before and after.
<!-- SECTION:PLAN:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
mod/src/names.h names 43 shared functions; all of mod/src calls them by name. extra.bin (204816 bytes) is byte-identical to the build before, so nothing had to be tried again in the game.
<!-- SECTION:FINAL_SUMMARY:END -->
