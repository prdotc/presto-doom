// Exercise the embedded menu callbacks with a host event sink.
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>

enum { GS_LEVEL = 1, sk_nightmare = 4, PST_LIVE = 0, ev_keydown = 1,
       mus_e1m1 = 1, VPATCH_NAME_INVALID = 0, LINEHEIGHT = 16 };
typedef struct { int type, data2; } event_t;
typedef struct { int status, patch, key; void (*routine)(int); } menuitem_t;
typedef struct menu {
    int count; struct menu *parent; const menuitem_t *items;
    void (*draw)(void); int x, y, last;
} menu_t;
static menu_t OptionsDef, *opened;
static struct { int playerstate; } players[1];
static int consoleplayer, demoplayback, gamestate = GS_LEVEL, netgame, demorecording, gameskill;
static int itemOn, closed, warped, track, revealed;
static char keys[24];
static size_t numkeys;
static void M_SetupNextMenu(menu_t *menu) { opened = menu; }
static void M_ClearMenus(void) { ++closed; }
static unsigned footer_calls;
static void M_WriteText(int x, int y, const char *s) { assert(x >= 0 && y < 200 && *s); ++footer_calls; }
static void G_DeferedInitNew(int skill, int ep, int map, bool net)
{ assert(skill == gameskill && ep == 1 && !net); warped = map; }
static void S_ChangeMusic(int song, bool loop) { assert(loop); track = song; }
static void AM_CycleReveal(void) { ++revealed; }
static void ST_Responder(event_t *e)
{
    assert(e->type == ev_keydown && numkeys + 1 < sizeof(keys));
    keys[numkeys++] = (char)e->data2;
    keys[numkeys] = 0;
}

enum { cheats = 3, sound_mute = 4 };
static menu_t SoundDef;
static int presto_sound_muted;
static int messageToPrint;
static menu_t *currentMenu;
static unsigned M_MenuLabelHeight(void) { return 15; }
static unsigned label_calls;
static void presto_label_row(uint16_t *line, int x, unsigned row, unsigned height,
                             const char *label, const uint16_t *palette)
{
    (void)line; (void)palette;
    assert(x >= 0 && height == 15 && row < height && *label);
    if (currentMenu == &SoundDef)
        assert(strcmp(label, presto_sound_muted ? "Unmute" : "Mute") == 0);
    ++label_calls;
}

#include "../firmware/cheats.inc"

int main(void)
{
    M_OpenCheats(0);
    assert(opened == &CheatsDef && opened->count == 15 && opened->parent == &OptionsDef);
    uint16_t palette[256] = {0};
    currentMenu = &SoundDef;
    for (presto_sound_muted = 0; presto_sound_muted <= 1; ++presto_sound_muted) {
        label_calls = 0;
        for (int y = 0; y < 200; ++y) M_CheatLabelsRow(NULL, y, palette);
        assert(label_calls == 15);
    }
    label_calls = 0;
    currentMenu = &OptionsDef;
    for (int y = 0; y < 200; ++y) M_CheatLabelsRow(NULL, y, palette);
    assert(label_calls == 15);
    currentMenu = opened;
    warp_map = 9;
    music_track = 6;
    for (itemOn = 0; itemOn < opened->count; ++itemOn) {
        opened->draw();
        label_calls = 0;
        for (int y = 0; y < 200; ++y) M_CheatLabelsRow(NULL, y, palette);
        int targets = (itemOn >= CheatWarp) + (itemOn >= CheatMusic);
        assert(label_calls == (unsigned)(1 + visible_cheats + targets) * 15);
        numkeys = 0;
        opened->items[itemOn].routine(itemOn);
        assert(closed == itemOn + 1);
        if (itemOn < CheatReveal) assert(strcmp(keys, cheat_entries[itemOn].code) == 0);
    }
    assert(warped == 9 && track == mus_e1m1 + 5 && revealed == 1);
    assert(footer_calls == 0);
    demoplayback = true;
    opened->draw();
    assert(footer_calls == 0);
    M_ApplyCheat(CheatGod);
    demoplayback = false;
    gameskill = sk_nightmare;
    itemOn = CheatGod;
    opened->draw();
    assert(footer_calls == 1);
    M_ApplyCheat(CheatGod);
    assert(closed == CheatCount);
    return 0;
}
