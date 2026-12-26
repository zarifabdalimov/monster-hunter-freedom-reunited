#ifndef MOD_MOVES_H
#define MOD_MOVES_H

/* The new attacks that Portable 3rd gave to the weapons this game already has. The motions come from mod/tools/new_moves.py
 * (build/new_files/<motion file>.bin), the code is mod/src/<weapon>.c. Needs MOD_NEW_FILES and MOD_SWITCH_AXE (mod_axe.h), whose
 * hooks call ours. */
#define MOD_GREAT_SWORD 1 /* side blow after a charged slash, strong charge after it, the kick of Portable 3rd */
#define MOD_LONG_SWORD 1  /* spirit roundslash, the three levels of the spirit gauge, side fade slash */
#define MOD_DUAL_BLADES 1 /* all moves of Portable 3rd, the demon gauge, archdemon mode, the dash */
#define MOD_BOW 1         /* the arc shot of Portable 3rd, faster coatings and second blow */
#define MOD_GUNLANCE 1    /* quick reload, charged shells, the slam, full burst, wyvern fire after the slam */
#define MOD_HAMMER 1      /* all moves of Portable 3rd; a charge out of a combo, side blow, attacks after the charged ones */
#define MOD_LANCE 1       /* sweep, counter thrust, guard advance and shield attack, steps out of the guard, the buttons of Portable 3rd */
#define MOD_SWORD_SHIELD 1 /* all moves of Portable 3rd: shield bashes, side slashes, the new jump slash and what follows it */
#define MOD_HORN 1        /* the hunting horn: all moves of Portable 3rd; attacks give the notes, R plays the song */

#define MOD_LIGHT_BOWGUN 1 /* steps with the gun, roll and side step out of a shot, quick shot after the blow */
#define MOD_HEAVY_BOWGUN 1 /* roll with the gun, side roll out of a shot, quick shot after the blow, crouched fire */
#define MOD_ANY_MOVES (MOD_GREAT_SWORD || MOD_LONG_SWORD || MOD_DUAL_BLADES || MOD_GUNLANCE || MOD_HAMMER || MOD_LANCE || MOD_SWORD_SHIELD || MOD_HORN || MOD_BOW || MOD_LIGHT_BOWGUN || MOD_HEAVY_BOWGUN)

#endif
