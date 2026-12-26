---
id: TASK-6
title: 'Bow: the moves of Portable 3rd'
status: In Progress
assignee: []
created_date: '2026-12-26 07:21'
updated_date: '2026-12-26 11:01'
labels:
  - weapon
milestone: m-0
dependencies: []
priority: low
type: feature
ordinal: 6000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Portable 3rd has 1 motions for this weapon that Freedom Unite does not have, so it plays older than the four that are done. Little is new in the motions; what else changed (coatings, charge) is not studied.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every move and combo that Portable 3rd adds to this weapon can be done with the same buttons
- [ ] #2 Motions, frames, travel and repeats are measured in both games with the same buttons and agree, loops included
- [x] #3 The new attacks hit a monster, with powers in proportion to those of Portable 3rd
- [x] #4 The sounds of the new moves play
- [x] #5 The old moves that Portable 3rd keeps still work
- [x] #6 A switch turns the weapon back to the original
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tried in the running game (mod/play.sh), next to Portable 3rd when it comes from there
- [x] #2 The tests of what changed pass
- [x] #3 What was hard to find is in CLAUDE.md
- [x] #4 Committed and pushed, no game data in git
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Study we10 and film P3: only the arc shot is new, with a few follow-ups. 2. mod/src/bow.c: a class of shots like the game's arrows, action 0x15, motion 1:16 in slot 0x15. 3. Compare frames, flight, bursts with P3. 4. Tests: school, sound, Popo. 5. Notes, switch at 0.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Measured in both games: motion 1122 (92 frames, arrow at 18, pictures at 9 frames agree), start at the third level (press accepted 2 frames early), too early / mashed circle, flight (about 1300 up, 1900 far, burst at frame 40), walk and coating after a shot, second blow. Tests on the code merged with origin/mod: bow.py, bow_sound.py, bow_hits.py pass. MOD_BOW 0: no arc; mod/build.sh original: ISO equal byte for byte.
Our choice: which arc a bow has. FU has no such data; the bows that both games have keep theirs, the others follow the majority in P3 for the same kind of shots.
Not like P3: the arrow in flight is the normal one (P3 hangs a jar on it), the blast and dust are effects of FU, the draw-string sound is the most similar one of FU.
Not measured: the arc with the aim turned up or down (from the code), the rush blow (action 0xD, 2 frames more travel, from the code), skills, bows other than Hunter's Bow with their own arc (the test sets the kind), large monsters, multiplayer.
<!-- SECTION:NOTES:END -->
