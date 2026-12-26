---
id: TASK-21
title: 'Drinking while walking: skills and multiplayer'
status: Done
assignee:
  - '@tools-agent'
created_date: '2026-12-26 07:22'
updated_date: '2026-12-26 08:47'
labels:
  - test
milestone: m-2
dependencies: []
priority: low
type: task
ordinal: 21000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The change was tested alone and without the skills for faster and longer eating (0xAD, 0xAE).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Drinking and eating work with each of the two skills
- [x] #2 What happens for other players in multiplayer is tried or clearly noted as unsupported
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
1. Read what the code does for hunters of other consoles and which messages go out
2. drink_skills.py: potion and food with each skill, original and ours: frames, repeats, effect, walking
3. Let the code take the hunter for a foreign one; note what stays unproven
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
mod/tests/drink_skills.py, all checks pass. Faster (0xAD): 22 frames instead of 37, original potion 61 of 102, food 157 of 189. Longer (0xAE): 4 repeats and 28 frames more, exactly as the original; nothing for potions, as the original. Health, most stamina and number of items end the same as in the original. The skills were set in the hunter's list of active skills, not by armour or kitchen.
Multiplayer: UNSUPPORTED and never played. From the source: actions and places are sent in any action, so others should see the hunter glide while drinking, without walking legs. Tried by changing the own number: a foreign hunter drinks, eats, ends both, stands again, does not follow our stick, uses none of our items. Not proven: real messages between two consoles, a console with the original game, the action 0x75 which lasts less than a frame here.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Both skills work as in the original. Multiplayer is written down as unsupported in mod/README.md and CLAUDE.md, with what the source says and what was tried.
<!-- SECTION:FINAL_SUMMARY:END -->
