#ifndef MOD_H
#define MOD_H

/* Switches of our changes to the game (mod/README.md). With all of them at 0 the build is
 * identical to the original and `check` passes; with any at 1 the changed files fail it. */

/* Test of the whole chain: text on the screen loses its red, white becomes cyan. */
#define MOD_CYAN_TEXT 0

/* The hunter can walk slowly while drinking or eating (actions 0x58 and 0x5A), there is no pose afterwards,
 * and food uses the animation of drinking. */
#define MOD_DRINK_WALK 1

#endif
