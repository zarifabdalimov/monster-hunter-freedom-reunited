/* Training school, "Weapon Usage": a twelfth quest, for the Switch Axe. It is the quest of the long sword with another number, other
 * texts and another weapon. The number, 20019, has an empty place in the game's table of quest files. */
#include "../../include/mod_axe.h"
#if MOD_SWITCH_AXE
#include "hook.h"
#include "unk_game.h"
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

/* ---- "CLEAR!!" ---- Each finished quest has a bit in the save, 512 of them, found by the place of its number in a list of 504. Behind
 * those nothing reads or writes, they are 0 in every save: 504 is that the quest was finished, 505 that its lesson was seen. The
 * original game ignores both. */
#define CLEARED 504
#define SEEN 505
extern Unk089CC438 *D_089CC438;
extern u16 func_0884FDC4(void *, u16);
static u16 h_place(void *o, u16 id);
HOOK("BOOT.BIN", func_0884FDC4, h_place);
static u16 h_place(void *o, u16 id) { return id == SWITCH_AXE ? CLEARED : ORIG(func_0884FDC4)(o, id); }

/* ---- the lessons ---- They are found by the number of the quest - 20000 and end at 18. Three as for every weapon: what it is, the
 * one for all blades (71, of the game), its special attack. All open when the quest starts, the first is shown then. */
#define LESSON (SWITCH_AXE - 20000)
#define FOR_ALL 71
static const char *const merits[] = {
    "Once again, your esteemed instructor will\ninstruct you in the ways of the hunting world.\nThis lesson will cover both shapes of the\n~C06Switch Axe~C00, so I hope you are properly\nprepared!",
    "Alright, now allow me to present the controls\nfor attacking with the ~C06Axe~C00! It ~C05reaches far~C00.\n~C03~B02 button: Overhead chop\nAnalog stick up + ~B02 button: Forward chop\n~B00 button: Side slash\n~B00 button + ~B02 button: Rising slash\nThen ~B00 button repeatedly: Wild swings",
    "Press the ~B05 button and the axe turns into the\n~C06Sword~C00! It ~C05cuts fast~C00, and hard hides do not stop\nit while its Sharpness is yellow or better.\n~C03~B02 button: Overhead cut, then double cut\n~B00 button: Rising cut\n~B05 button: Change to the other shape",
    "The sword uses up the ~C05red gauge below the\nStamina gauge~C00. When it is empty, you are left\nwith the axe! It fills up again by itself\n~C05while you do not use the sword~C00.\n~C03~B05 button with a low gauge: Refill it",
    "You can change the shape ~C05even in the middle of\na combo~C00! Neither shape can Guard, so watch your\nenemy and press the ~B01 button ~C05to roll out of the\nway~C00. Now go and show them both sides of your\nweapon!",
};
static const char *const discharge[] = {
    "Finally, the day has come when I will teach\nyou the secret of the sword! With the\n~C06Elemental Discharge~C00 you ~C05stab the enemy and set\nfree all the power of the blade~C00!",
    "Stab first, then do not let go!\n~C03As a sword:\n~B00 button + ~B02 button: Stab\nThen ~B02 button repeatedly: Shake the blade\n~C00Each shake wounds the enemy. ~C05If you are too\nslow, you only pull the blade out~C00!",
    "It ends with a mighty blast, which ~C05uses up a\ngood part of the gauge~C00 and leaves you with the\naxe. While you hold the blade ~C05you cannot evade~C00,\nso wait for a good moment!",
};
static const struct { const char *title; const char *const *pages; u8 n; } lessons[2] = {
    { "The Merits Of The Switch Axe", merits, sizeof merits / 4 }, { "Elemental Discharge", discharge, sizeof discharge / 4 },
};
static const u8 parts[3] = { 0, FOR_ALL, 1 };
#define SEEN_WORD (D_089CC438->unk4A0.unk3F88[SEEN / 32])

extern u8 func_08896C10(void *, s32);
extern s32 func_08896C2C(void *, u8, u8);
extern char *func_08896C58(void *, u8, u8), *func_08896CA0(void *, u8, u8, u8); /* title, text of a page */
extern u8 func_08896CF8(void *, u8, u8);
extern s32 func_0889695C(char *, void *);
#define AT_START ((void *)0x089B12A0) /* what opens when a quest starts */
#define FOR_ALL_IN 8 /* the first weapon's quest has that lesson in second place, too */

static u8 h_lessons(void *ui, s32 quest);
HOOK("BOOT.BIN", func_08896C10, h_lessons);
static u8 h_lessons(void *ui, s32 quest) { return (u8)quest == LESSON ? 3 : ORIG(func_08896C10)(ui, quest); }

static s32 h_open(void *ui, u8 quest, u8 n);
HOOK("BOOT.BIN", func_08896C2C, h_open);
static s32 h_open(void *ui, u8 quest, u8 n) { return quest == LESSON ? SEEN_WORD >> SEEN % 32 & 1 : ORIG(func_08896C2C)(ui, quest, n); }

static char *h_title(void *ui, u8 quest, u8 n);
HOOK("BOOT.BIN", func_08896C58, h_title);
static char *h_title(void *ui, u8 quest, u8 n) {
    if (quest != LESSON) return ORIG(func_08896C58)(ui, quest, n);
    return parts[n] == FOR_ALL ? ORIG(func_08896C58)(ui, FOR_ALL_IN, 1) : (char *)lessons[parts[n]].title;
}

static char *h_page(void *ui, u8 quest, u8 n, u8 page);
HOOK("BOOT.BIN", func_08896CA0, h_page);
static char *h_page(void *ui, u8 quest, u8 n, u8 page) {
    if (quest != LESSON) return ORIG(func_08896CA0)(ui, quest, n, page);
    return parts[n] == FOR_ALL ? ORIG(func_08896CA0)(ui, FOR_ALL_IN, 1, page) : (char *)lessons[parts[n]].pages[page];
}

static u8 h_pages(void *ui, u8 quest, u8 n);
HOOK("BOOT.BIN", func_08896CF8, h_pages);
static u8 h_pages(void *ui, u8 quest, u8 n) {
    if (quest != LESSON) return ORIG(func_08896CF8)(ui, quest, n);
    return parts[n] == FOR_ALL ? ORIG(func_08896CF8)(ui, FOR_ALL_IN, 1) : lessons[parts[n]].n;
}

static s32 h_start(char *ui, void *table);
HOOK("BOOT.BIN", func_0889695C, h_start);
static s32 h_start(char *ui, void *table) {
    if ((u8)ui[0x1111] != LESSON || table != AT_START) return ORIG(func_0889695C)(ui, table);
    if (SEEN_WORD >> SEEN % 32 & 1) return 0;
    SEEN_WORD |= 1 << SEEN % 32;
    ui[0x1113] = 0;
    return 1;
}
#endif
