/* More files than the game has numbers for. Its table of files (first sector of each) has room for a few more. Behind it in the same
 * object lies a table of the same size for the copy on the memory stick, which the mod does not support: file numbers from
 * MOD_FILES on fall into it. mod/tools/make_iso.py puts build/new_files/more/<n>.bin behind all other files and writes in the last
 * word of the game's table where they start; axe_files.raw says where each one is from there. */
#include "../../include/mod_axe.h"
#if MOD_SWITCH_AXE
#include "hook.h"
#include "unk_queue.h"

extern const int more_files[], more_files_end[];
asm(".section .data\n.align 4\n.globl more_files\nmore_files:\n.incbin \"build/new_files/axe_files.raw\"\n.globl more_files_end\nmore_files_end:\n.text");
extern void func_0884F440(Unk089CC434 *);

/* the game fills the table of the memory stick, once, right after it has read the other one */
static void h_files(Unk089CC434 *o);
HOOK("BOOT.BIN", func_0884F440, h_files);
static void h_files(Unk089CC434 *o) {
    int i;

    ORIG(func_0884F440)(o);
    for (i = 0; i < more_files_end - more_files; i++) o->unk2AC0[MOD_FILES + i] = o->unk2AC0[6671] + more_files[i];
}
#endif
