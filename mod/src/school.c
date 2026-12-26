/* Training school, "Weapon Usage": a twelfth quest, for the Switch Axe. It is the quest of the long sword with another number, other
 * texts and another weapon. The number, 20019, has an empty place in the game's table of quest files. */
#include "../../include/mod_axe.h"
#if MOD_SWITCH_AXE
#include "hook.h"
#include "unk_main.h"
#include "unk_quest.h"
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;
extern Unk08A631A0 *D_08A631A0;

#define FIRST 20008
#define COUNT 11
#define LONG_SWORD 20011
#define SWITCH_AXE 20019
#define LONG_SWORD_FILE 5204
#define LONG_SWORD_RECORD 13 /* what its quest lends */
#define LENT (MOD_AXE_FIRST + 3) /* Yukumo Switch Axe+, attack 90; the others of the school have 80 to 110 */

PATCH("BOOT.BIN", quest_file, 0x089A7B40 + 2 * (SWITCH_AXE - 20000), 2, LONG_SWORD_FILE);

/* A quest: +0x14 tables of texts for each language {title, goal, failure, words of the teacher, ..}, +0x18 number, +0x30 what it lends.
 * All places in it count from the start of the file it is in. */
#define AT(base, o) (*(s32 *)((base) + (o)))
static void rewrite(char *base, char *quest) {
    s32 *texts = (s32 *)(base + AT(base, AT(quest, 0x14) + 4 * D_08A631A0->unkF7A574));
    u8 *weapon = (u8 *)(base + AT(quest, 0x30) + 2);

    if (*(u16 *)(quest + 0x18) != LONG_SWORD) return;
    *(u16 *)(quest + 0x18) = SWITCH_AXE;
    texts[0] = "Switch Axe Mastery" - base;
    texts[3] = "As your esteemed instructor,\nI must inform you that the\nkey to Switch Axe mastery is\nchanging its shape. Reach\nfar with the axe, then cut\nfast with the sword!" - base;
    if (weapon[1] == 5 && *(u16 *)(weapon + 2) == LONG_SWORD_RECORD) *(u16 *)(weapon + 2) = LENT;
}

/* ---- the menu: it finds a quest by its number in one file with all of them ---- */
extern char *func_09A6DE38_arcade_task(char *, u16);
extern char *func_09A6DF00_arcade_task(char *, u16);
extern void func_09A6CA70_arcade_task(char *, char *);
extern void func_09A67DD0_arcade_task(char *);
static char *h_quest(char *o, u16 id), *h_base(char *o, u16 id);
HOOK("arcade_task", func_09A6DE38_arcade_task, h_quest);
HOOK("arcade_task", func_09A6DF00_arcade_task, h_base);
static s32 page[0x800 / 4];

/* our copy of the quest; *base: what its places count from */
static char *copy(char *o, char **base) {
    char *file = ORIG(func_09A6DF00_arcade_task)(o, LONG_SWORD), *quest = ORIG(func_09A6DE38_arcade_task)(o, LONG_SWORD);
    s32 i;

    for (i = 0; i < sizeof page / 4; i++) page[i] = ((s32 *)quest)[i];
    *base = (char *)page - (quest - file);
    rewrite(*base, (char *)page);
    return (char *)page;
}

static char *h_quest(char *o, u16 id) {
    char *base;
    return id == SWITCH_AXE ? copy(o, &base) : ORIG(func_09A6DE38_arcade_task)(o, id);
}

static char *h_base(char *o, u16 id) {
    char *base;
    if (id != SWITCH_AXE) return ORIG(func_09A6DF00_arcade_task)(o, id);
    copy(o, &base);
    return base;
}

/* the school: +0x8C step, +0x9C page, +0xD0 numbers of the quests and +0xD4 how many, +0x128 those of the game for the weapons */
#define LIST(o) (*(u16 **)((o) + 0xD0))
static u16 numbers[COUNT + 1];
static void longer(char *o) {
    s32 i;

    if (LIST(o) != (u16 *)(o + 0x128)) return;
    for (i = 0; i < COUNT; i++) numbers[i] = FIRST + i;
    numbers[COUNT] = SWITCH_AXE;
    LIST(o) = numbers;
    AT(o, 0xD4) = COUNT + 1;
}

static void h_school(char *o);
HOOK("arcade_task", func_09A67DD0_arcade_task, h_school);
static void h_school(char *o) {
    longer(o);
    ORIG(func_09A67DD0_arcade_task)(o);
    longer(o);
}

/* the words of the teacher below a page */
static void h_words(char *o, char *text);
HOOK("arcade_task", func_09A6CA70_arcade_task, h_words);
static void h_words(char *o, char *text) {
    if (o[0x8C] == 2 && LIST(o) == numbers && o[0x9C] == COUNT)
        text = "The Switch Axe has two shapes. The axe ~C05reaches far~C00,\nthe sword ~C05cuts fast~C00 but uses up the gauge.\nPress R to change it, even in the middle of a combo!";
    ORIG(func_09A6CA70_arcade_task)(o, text);
}

/* ---- the quest itself: its file has a checksum, so it is changed after it was loaded ---- */
extern char D_08A5C440;
extern u8 func_08870AEC(Unk08A62C7C *, u16, char *);
static u8 h_load(Unk08A62C7C *o, u16 id, char *out);
HOOK("BOOT.BIN", func_08870AEC, h_load);
static u8 h_load(Unk08A62C7C *o, u16 id, char *out) {
    u8 done = ORIG(func_08870AEC)(o, id, out);

    if (done && id == SWITCH_AXE) {
        char *base = out ? out : &D_08A5C440;
        rewrite(base, base + AT(base, 0));
        o->unk714 = 0xFFFF; /* or the long sword's quest would take this one as its own, already loaded */
    }
    return done;
}
#endif
