#ifndef MOD_AXE_H
#define MOD_AXE_H

/* The Switch Axe of Portable 3rd as a weapon type of its own, number 11: the game has types 0 to 10, and 12 is the cat.
 * Its actions, attacks and modes are in mod/src/axe.c; model, motions and name come from mod/tools/switch_axe.py.
 * Needs MOD_NEW_FILES. This switch is not in mod.h: that file is part of units which take minutes to link. */
#define MOD_SWITCH_AXE 1
#define MOD_AXE_EFFECTS 1 /* its sparks, glow and blast: mod/src/effects.c, axe_effects.c; 0: none */
#define MOD_AXE_TYPE 11
#define MOD_AXE_MODEL 507
#define MOD_AXE_MOTIONS 6657
#define MOD_AXE_RECORD 733 /* the first one we had, a weapon the game calls "dummy": hunters of old saves may own it */
#define MOD_AXE_FIRST 1150 /* weapon n of Portable 3rd (1 to 71) is record 1150 + n, mod/src/axe_tables.c */
#define MOD_AXE_MODELS 553 /* model m (0 to 25) is 553 + m */
#define MOD_FILES 39458 /* files beyond the table of the game, mod/src/files.c: models, then Heads and recordings of their sounds */
#define IS_AXE_MODEL(m) ((m) == MOD_AXE_MODEL || (m) >= MOD_AXE_MODELS)

#endif
