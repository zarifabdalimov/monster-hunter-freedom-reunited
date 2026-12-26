#ifndef MORE_SOUNDS_H
#define MORE_SOUNDS_H
/* Sounds of Portable 3rd that the banks of this game do not have, a list for each weapon. The names say what they are, and
 * mod/tools/sound.py reads them here: LANCE_64 is number 64 in the table of the lance, HUNTER_8 number 8 of the sounds that all
 * hunters share. Play them with sound_at(), or as SOUND of a Noise. Another weapon: one more line, WEAPONS in sound.py knows
 * all types. First compare (`uv run mod/tools/compare_sounds.py <weapon>`): most sounds are here already, with another number.
 * At most 15 for a weapon, and about 6 if two more hunters shall hear them (see room() in sounds.c). */
enum { MORE_SOUNDS = 0x30 }; /* the numbers of the game end before */
enum { LANCE_64 = MORE_SOUNDS, LANCE_66, LANCE_HUNTER_8, LANCE_COUNT };
enum { SWORD_4 = MORE_SOUNDS, SWORD_61, SWORD_HUNTER_8, SWORD_HUNTER_13, SWORD_COUNT };
enum { GUNLANCE_68 = MORE_SOUNDS, GUNLANCE_71, GUNLANCE_HUNTER_8, GUNLANCE_HUNTER_15, GUNLANCE_HUNTER_98, GUNLANCE_COUNT };
#endif
