#ifndef MOD_AXE_H
#define MOD_AXE_H

/* The Switch Axe of Portable 3rd as a weapon type of its own, number 11: the game has types 0 to 10, and 12 is the cat.
 * Its actions, attacks and modes are in mod/src/axe.c; model, motions and name come from mod/tools/switch_axe.py.
 * Needs MOD_NEW_FILES. This switch is not in mod.h: that file is part of units which take minutes to link. */
#define MOD_SWITCH_AXE 1
#define MOD_AXE_TYPE 11
#define MOD_AXE_MODEL 507
#define MOD_AXE_MOTIONS 6657
#define MOD_AXE_RECORD 733 /* a weapon the game calls "dummy"; the village sells it, its name is in file 19 */

#endif
