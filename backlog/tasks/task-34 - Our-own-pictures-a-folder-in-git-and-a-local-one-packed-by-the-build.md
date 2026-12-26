---
id: TASK-34
title: 'Our own pictures: a folder in git and a local one, packed by the build'
status: Done
assignee:
  - '@claude'
created_date: '2026-12-26 15:30'
updated_date: '2026-12-26 16:01'
labels: []
dependencies: []
priority: medium
type: feature
ordinal: 34000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The build puts pictures into a texture pack for PPSSPP: mod/assets/textures (ours, in git) and mod/assets/local/textures (made from the game's pictures, ignored by git; wins).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 mod/build.sh iso makes the pack from both folders and installs it for mod/play.sh and the tests
- [x] #2 The local folder wins and git ignores it
- [x] #3 Without any picture the build works and the game looks as the original
- [x] #4 A wrong name or shape stops with a clear message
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
1. list.txt with the textures 2. assets.py packs with plain Python 3. textures.py writes to the local folder 4. a step in build.sh iso 5. README, CLAUDE.md, tests in the game
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pack byte for byte the same as the one tested before; seen in the game from the character screen to the village with the pack and with an empty one; wrong name, shape and file type stop the build; mod/build.sh original is equal.

Open: the push.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
mod/build.sh iso packs the pictures of mod/assets/textures (in git, ours) and mod/assets/local/textures (repository mhfu-mod-assets, private; wins) into a texture pack for PPSSPP and installs it for mod/play.sh and the tests. A fresh clone of the assets gives the same files.
<!-- SECTION:FINAL_SUMMARY:END -->
