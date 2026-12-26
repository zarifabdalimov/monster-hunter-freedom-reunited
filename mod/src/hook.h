#ifndef HOOK_H
#define HOOK_H

/* Code in memory of our own (mod/tools/extra.py): it is compiled by itself, lies in a second segment of BOOT.BIN at
 * EXTRA_BASE and may have any size. HOOK redirects a function of the game to one of ours; ORIG(name) calls the original.
 * A name like func_09A68EC8_game_task or D_089AD418 becomes its address, no list of symbols is needed. */
#define EXTRA_BASE 0x09E00000 /* unused: the game ends at 0x09D65480, its heap at 0x09DBB000, the stacks start at 0x09FE0000 */

typedef struct Hook { const char *module; void *at, *to; void *orig; } Hook;
typedef struct Moved { const void *from, *end, *to; int unused; } Moved;
typedef struct Patch { const char *module; void *at; unsigned int size, value; } Patch;

#define ORIG(name) ((__typeof__(&name))hook_##name.orig)
#define HOOK(module, name, to) Hook hook_##name __attribute__((section(".hooks"), used)) = { module, (void *)&name, (void *)to, 0 }
/* every instruction that takes an address in from .. from + size takes the same place in `to`: a longer copy of a table */
#define MOVE(id, from, size, to) Moved move_##id __attribute__((section(".moves"), used)) = { (void *)(from), (char *)(from) + (size), to, 0 }
#define PATCH(module, id, at, size, value) Patch patch_##id __attribute__((section(".patches"), used)) = { module, (void *)(at), size, value }

#endif
