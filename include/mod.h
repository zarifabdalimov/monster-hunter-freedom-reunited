#ifndef MOD_H
#define MOD_H

/* Switches of our changes to the game (mod/README.md). With all of them at 0 the build is
 * identical to the original and `check` passes; with any at 1 the changed files fail it. */

/* Test of the whole chain: text on the screen loses its red, white becomes cyan. */
#define MOD_CYAN_TEXT 0

/* The hunter can walk slowly while drinking or eating (actions 0x58 and 0x5A), there is no pose afterwards,
 * and food uses the animation of drinking. */
#define MOD_DRINK_WALK 1

/* Mining (action 0x51): each press of square or circle makes the swing faster, and the ore comes sooner. */
#define MOD_FAST_MINING 1

/* Gathering without tools: at an ore, bug or fishing spot "Mine", "Catch Bugs" or "Fish" appears above the
 * hunter, and circle starts it; square uses the selected item as always. Pickaxes, nets and bait are not needed; nothing breaks.
 * Needs MOD_FAST_MINING: they share the free bytes of unit_09AA0D08. */
#define MOD_FREE_TOOLS 1

/* +0x7BC of the hunter (unused by the game): what circle does here, 0 if nothing new */
#define MOD_PROMPT(p) (*(ModPrompt **)((char *)(p) + 0x7BC))
/* +0x7C0: mod_label, which draws it. BOOT.BIN cannot name a function of an overlay; valid while MOD_PROMPT is not 0 */
#define MOD_LABEL(p) (*(void (**)(void *, char *))((char *)(p) + 0x7C0))
typedef struct ModPrompt {
    unsigned short item, count; /* the icon */
    char text[12];
} ModPrompt;

/* Room for 14 new files in DATA.BIN, numbers 6657 to 6670: a longer file table, on the disc and in memory.
 * mod/tools/make_iso.py adds build/new_files/<number>.bin and reads this switch. Not with the data installed on the
 * memory stick: that uses a table of its own. */
#define MOD_NEW_FILES 1

#define MOD_CIRCLE 0x32 /* sprite of the button */

#endif
