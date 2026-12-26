---
id: TASK-7
title: 'Light and heavy bowgun: the moves of Portable 3rd'
status: In Progress
assignee: []
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 12:33'
labels:
  - weapon
milestone: m-0
dependencies: []
priority: low
type: feature
ordinal: 7000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 28 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done. The number is for both together. What changed in shooting itself is not studied.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every move and combo that Portable 3rd adds to this weapon can be done with the same buttons
- [ ] #2 Motions, frames, travel and repeats are measured in both games with the same buttons and agree, loops included
- [ ] #3 The new attacks hit a monster, with powers in proportion to those of Portable 3rd
- [ ] #4 The sounds of the new moves play
- [ ] #5 The old moves that Portable 3rd keeps still work
- [ ] #6 A switch turns the weapon back to the original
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
1. Both guns: roll with the gun, side moves after shot and blow, quick shot out of the blow, blow on SELECT; switches MOD_LIGHT_BOWGUN, MOD_HEAVY_BOWGUN. 2. Light gun: steps back, chain, step out of the blow. 3. Heavy gun: crouched fire (motions 1:24-1:31) and which ammunition it takes. Each part: compare with P3, own tests (moves, hits, sound), switch at 0, commit.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Parts 1 and 2 done (both guns: roll, side moves out of a shot and the blow, quick shot, blow on SELECT; light: steps back, second step). Evidence: bowgun.py light 30 / heavy 27 checks, bowgun_sound.py and bowgun_hits.py pass for both; ways and windows measured in P3 with the same presses, films compared frame by frame. Switches at 0: both guns as before in the game, build.sh original equal. Open: part 3, the crouched fire of the heavy gun. Not verified: P3's way out of rapid fire (read only), multiplayer, large monsters.
<!-- SECTION:NOTES:END -->
