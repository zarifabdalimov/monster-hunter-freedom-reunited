---
id: TASK-35
title: 'README: a before and after clip for each feature'
status: Done
assignee:
  - '@claude'
created_date: '2026-12-26 16:33'
updated_date: '2026-12-26 16:53'
labels:
  - docs
dependencies: []
priority: medium
ordinal: 35000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Visitors of the public repository read a list of features but cannot see one of them, and nobody can try the mod without building it. The user asked for a screenshot or a short video of each change, original next to mod.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Each feature of README.md has a clip or picture, original next to mod where the original has something to compare
- [x] #2 Both sides get the same buttons at the same time and are labelled
- [x] #3 One command records a clip again
- [x] #4 All clips together stay below 30 MB, and each was looked at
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
1. Recorder that stops the game at each tick, sets the buttons by tick and takes a picture. 2. A scene for each feature, run with the original code and with ours. 3. ffmpeg puts both side by side with labels. 4. Look at every clip, put them into README.md.
<!-- SECTION:PLAN:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
18 clips in docs/media (28.4 MB), shown in README.md, made by mod/tests/film.py; pictures out of every clip were looked at. Wind measured: 8.8 percent of the pixels move in ours, 1.3 in the original (a villager, the sky). Mining is the one clip where the buttons differ: square in the original, circle in ours (TASK-36).
<!-- SECTION:FINAL_SUMMARY:END -->
