# Which areas have wind

The texts here say what is a plant and how it moves (how to write one: `mod/tools/wind.py`). Made with `wind.py areas <iso>`; the areas that one can walk into were also gone through in the game
(`mod/tests/wind.py <port> areas`): the plants move, all have room, and a tick stays at 33.4 ms, 30 pictures a second. The most time takes 251: 2.96 ms.

| Map | Wind | None: no plants, or only what stays |
|---|---|---|
| Pokke | 139 village, 46 farm (all 16 states of its upgrades), 13 the kitchen (conifers outside), 66 the house (it is the village again: what one sees from the window) | 85 the hall, 17 has no model |
| Fortress | 11 12 28 30 31 | 10 14 |
| Forest and Hills, day | 21 32-39 41-43 | 40 the nest |
| the same, night | 184-192 194-196 | 193 the nest |
| Desert, day / night | 7 140-143 145-150 / 24 45 47-49 51-56 | 144 / 50 |
| Swamp, day / night | 9 151-160 / 16 29 44 67-73 75 | |
| Volcano | 74 76 77 163-169 / 27 60-65 78 79 | 161 162 / 58 59, rock and lava |
| Jungle, day / night | 110-120 / 1-5 18 19 22 23 26 | |
| Snowy Mountains, day / night | 6 95 98 99 / 15 104 107 108 | 92-94 96 97 100 / 101-103 105 106 109, caves and snow |
| Town | 176-179 | |
| Tower | 57 83 84 121-125 127-130 197 | 138 |
| Arenas, peak | 80 82 89-91 | 81 |
| Schrade, battleground | | 8 20 25 88 |
| Old Jungle | 201-205 207 209-211 | 206 208 |
| Old Desert | 212-219 221-224 | 220 |
| Old Swamp | 225-237 | |
| Old Volcano | 238 241 243 244 | 239 240 242 245 246 |
| Great Forest, day / night | 247-256 / 257-266 | |

Not seen in the game, as the test finds no way there (camps, places of single quests): 7 9 13 15 24 27 29 52 57 74 89 126 146 198 199 200 224 237 256 266. They have wind by their data.

What stays everywhere: ivy on walls and trunks, lily pads and lotus, cacti, dead wood, mushrooms and herbs to gather, the crops and tools of the farm.
