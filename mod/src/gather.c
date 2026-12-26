/* Gathering from the floor with one press, as in the newer games of the series. A spot has a number of draws left; the game makes one of them for each
 * press and says what it was. Ours lets the game make all of them (its odds and skills stay), keeps its messages and shows them as one list. */
#include "../../include/mod_gather.h"
#if MOD_GATHER_ALL
#include "mod.h"
#include "hook.h"
#include "unk_camera.h"
#include "unk_game.h"
#include "unk_player.h"
#include "unk_ui.h"

typedef float f32;
typedef int s32;
typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef signed char s8;

typedef struct Spot { f32 x, y, z, r; u16 id, left, kind, sure; } Spot; /* left: draws, 0xFF without end; kind: 0 the floor, 3 ore, 4 bugs */
typedef struct Vec4 { f32 x, y, z, w; } __attribute__((aligned(16))) Vec4;

extern Unk089CC438 *D_089CC438;
extern Unk089CBBE4 *D_089CBBE4;
extern Unk089CBBEC *D_089CBBEC;
extern void *D_08A62C7C, *D_08A631A8, *D_08A62D90;
extern Spot *func_08869570(void *, s32);                 /* the spots of an area; x = -1 ends */
extern s32 func_09AAA720_game_task(UnkObj_A *, u16);     /* one draw, into the bag, with its message */
extern u8 func_08830728(Unk089CBBEC *, s8, s16, s16);    /* a message: 1, 0, item: got it; 1, 3, item: no room for more of it; 0, 0: nothing */
extern void func_088860A0(void *, u16);                  /* the sound of an item */
extern void func_09A6E090_game_task(UnkObj_A *);         /* each frame of a hunter */
extern void func_08849478(Unk089CBBEC *);                /* the last thing on the screen of a quest */
extern void func_08814674(void *, Vec4 *, Vec4 *);       /* a place in the world to pixels */
extern void func_0882A9DC(void *, u16, u16, s32);        /* sprite */
extern void func_0882E0D0(void *, u16, u16, u16, u16, u16, s8); /* icon of an item */
extern void func_08891474(void *, s32, s32, const char *, ...);
extern s32 func_08890E48(void *, const char *);          /* characters */
extern void func_08890DE8(void *, s32, s32), func_08890E38(void *, s32); /* size, color */
extern char *func_08851528(void *, u16);                 /* name of an item */

enum { ENDLESS = 0xFF, DRAWS = 99, LINES = 8, SHOWN = 150, FADE = 2, GOT = 0, NO_ROOM = 3 };
enum { WHITE = 0, FULL = 2 };                            /* colors of the text */
static struct { u16 item; u8 got, full; } gather_list[LINES];
static s16 gather_lines, gather_shown;          /* frames that the list stays */
static u8 taking, sounded, messages, gather_label;

static Spot *spot_of(UnkObj_A *p) { /* as func_09A6F390 */
    Spot *s = func_08869570(D_08A62C7C, p->unk29A);
    f32 x, y, z;
    if (s) for (; s->x != -1.0f; s++) {
        x = p->unk200 - s->x; y = p->unk204 - s->y; z = p->unk208 - s->z;
        if (y >= -200.0f && y < 100.0f && x * x + z * z <= s->r * s->r) return s;
    }
    return 0;
}

static u8 h_message(Unk089CBBEC *ui, s8 kind, s16 text, s16 item);
HOOK("BOOT.BIN", func_08830728, h_message);
static u8 h_message(Unk089CBBEC *ui, s8 kind, s16 text, s16 item) {
    s32 i;
    if (!taking) return ORIG(func_08830728)(ui, kind, text, item);
    messages++;
    if (kind == 0 && text == 0) return 0;                /* nothing this time */
    if (kind != 1 || (text != GOT && text != NO_ROOM)) return ORIG(func_08830728)(ui, kind, text, item);
    for (i = 0; i < gather_lines && gather_list[i].item != (u16)item; i++) {}
    if (i == LINES) return ORIG(func_08830728)(ui, kind, text, item);
    if (i == gather_lines) { gather_lines++; gather_list[i].item = item; gather_list[i].got = gather_list[i].full = 0; }
    if (text == GOT) gather_list[i].got++; else gather_list[i].full = 1;
    return 0;
}

static void h_item_sound(void *o, u16 item);
HOOK("BOOT.BIN", func_088860A0, h_item_sound);
static void h_item_sound(void *o, u16 item) {
    if (taking && sounded) return;
    sounded = 1;
    ORIG(func_088860A0)(o, item);
}

static s32 h_take(UnkObj_A *p, u16 how);
HOOK("game_task", func_09AAA720_game_task, h_take);
static s32 h_take(UnkObj_A *p, u16 how) {
    Spot *s = how == 0 && p->unk1E6 == D_089CC438->unk28 ? spot_of(p) : 0;
    s32 result = -1, best = -1, n, i, before, enough = 0;

    if (!s || s->kind != 0 || s->left == 0) return ORIG(func_09AAA720_game_task)(p, how);
    taking = 1; sounded = 0; gather_lines = 0; gather_shown = SHOWN;
    for (n = 0; n < DRAWS && s->left != 0 && !enough; n++) {
        before = messages;
        result = ORIG(func_09AAA720_game_task)(p, how);
        if (result == 0 || result == 1) best = result;   /* something new: the pad and the sound of the caller */
        /* it is carried in both hands, the bag is full and the game asks what to throw away, or the game takes nothing now */
        if (p->unk1D7 != 0 || D_089CBBEC->unk52F != 0 || before == messages) break;
        /* a honey nest and the like never end: until the bag has as much of it as it can hold */
        if (s->left == ENDLESS) for (i = 0; i < gather_lines; i++) enough |= gather_list[i].full;
    }
    taking = 0;
    if (gather_lines == 0) { gather_shown = 0; if (D_089CBBEC->unk52F == 0 && p->unk1D7 == 0) func_08830728(D_089CBBEC, 0, 0, 0); }
    return best >= 0 ? best : result;
}

static void h_frame(UnkObj_A *p);
HOOK("game_task", func_09A6E090_game_task, h_frame);
static void h_frame(UnkObj_A *p) {
    Spot *s;
    ORIG(func_09A6E090_game_task)(p);
    if (p->unk1E6 != D_089CC438->unk28) return;
    /* no weapon in the hand, standing or running, not gathering (0x47, 0x5D), not choosing an item: as the label of the tools */
    gather_label = p->unk280 != 2 && p->unk298 == 0 && p->unk299 != 0x47 && p->unk299 != 0x5D && !(p->unk410 & 8) && !(p->unk614 & 1) && MOD_PROMPT(p) == 0
        && (s = spot_of(p)) != 0 && s->kind == 0 && s->left != 0 ? FADE : 0;
}

static void h_screen(Unk089CBBEC *ui);
HOOK("BOOT.BIN", func_08849478, h_screen);
static void h_screen(Unk089CBBEC *ui) {
    static const char gather[] = "Gather";
    char *p = (char *)ui->unk530, *name;
    s32 i, y;
    Vec4 v;

    ORIG(func_08849478)(ui);
    if (!gather_label && !gather_shown) return;
    if (ui->unk604 != 0 || ui->unk52F != 0 || ui->unk52D != 0 || ui->unk554 != 0 || ui->unk1194 & 8 || *(u32 *)(p + 0x614) & 2) return; /* a menu, a question, a scene */
    func_08890DE8(D_08A631A8, 14, 14);
    if (gather_label) {
        gather_label--; /* it goes out when the quest no longer runs */
        v.x = *(f32 *)(p + 0x200); v.y = *(f32 *)(p + 0x204) + 200.0f; v.z = *(f32 *)(p + 0x208); v.w = 1.0f;
        func_08814674(D_089CBBE4, &v, &v);
        i = (s32)v.x - 9 - sizeof gather * 7 / 2;
        func_0882A9DC(ui, i, (s32)v.y - 12, MOD_CIRCLE);
        func_08890E38(D_08A631A8, WHITE);
        func_08891474(D_08A631A8, i + 18, (s32)v.y - 20, gather);
    }
    if (gather_shown) {
        gather_shown--;
        for (i = 0, y = 92; i < gather_lines; i++, y += 18) {
            func_0882E0D0(ui, gather_list[i].item, 10, y - 1, 16, 16, 0);
            name = func_08851528(D_089CC438, gather_list[i].item);
            func_08890E38(D_08A631A8, WHITE);
            if (gather_list[i].got) func_08891474(D_08A631A8, 30, y, "%s x%d", name, gather_list[i].got); else func_08891474(D_08A631A8, 30, y, "%s", name);
            if (!gather_list[i].full) continue;
            func_08890E38(D_08A631A8, FULL);
            func_08891474(D_08A631A8, 30 + 7 * (func_08890E48(D_08A631A8, name) + (gather_list[i].got > 9 ? 5 : gather_list[i].got ? 4 : 1)), y, "full");
        }
        func_08890E38(D_08A631A8, WHITE);
    }
}
#endif
