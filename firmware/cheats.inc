// Included by DOOM's menu implementation to reuse its private menu types.
static void M_ApplyCheat(int choice);
static void M_DrawCheats(void);

#define PRESTO_CHEATS(X) \
    X(God, "God Mode", "iddqd") \
    X(Ammo, "Weapons and Ammo", "idfa") \
    X(Keys, "Arsenal and Keys", "idkfa") \
    X(Clip, "Walk Through Walls", "idspispopd") \
    X(Invuln, "Invulnerability", "idbeholdv") \
    X(Strength, "Berserk", "idbeholds") \
    X(Invis, "Invisibility", "idbeholdi") \
    X(Suit, "Radiation Suit", "idbeholdr") \
    X(Map, "Computer Map", "idbeholda") \
    X(Light, "Light Amplification", "idbeholdl") \
    X(Saw, "Chainsaw", "idchoppers") \
    X(Pos, "Show Position", "idmypos") \
    X(Reveal, "Automap Reveal", "iddt") \
    X(Warp, "Warp To", "idclev") \
    X(Music, "Play Music", "idmus")

#define CHEAT_ID(id,label,code) Cheat##id,
enum { PRESTO_CHEATS(CHEAT_ID) CheatCount };
#define CHEAT_TEXT(id,label,code) {label, code},
static const struct { const char *label, *code; } cheat_entries[] = { PRESTO_CHEATS(CHEAT_TEXT) };
#define CHEAT_ITEM(id,label,code) {1, VPATCH_NAME_INVALID, 0, M_ApplyCheat},
static const menuitem_t cheat_items[] = { PRESTO_CHEATS(CHEAT_ITEM) };
#undef CHEAT_ITEM
#undef CHEAT_TEXT
#undef CHEAT_ID
#undef PRESTO_CHEATS

static menu_t CheatsDef = {CheatCount, &OptionsDef, cheat_items, M_DrawCheats, 48,60,0};
static int warp_map = 1, music_track = 1;

static const char *M_CheatUnavailable(int choice)
{
    if (demoplayback || gamestate != GS_LEVEL) return "";
    if (netgame || demorecording) return "UNAVAILABLE";
    if (gameskill == sk_nightmare && choice != CheatWarp) return "NIGHTMARE";
    if (players[consoleplayer].playerstate != PST_LIVE) return "RESPAWN FIRST";
    return NULL;
}

enum { visible_cheats = 6 };
static int M_FirstCheat(void)
{
    return itemOn < visible_cheats ? 0 : itemOn - visible_cheats + 1;
}

static void M_DrawCheats(void)
{
    const char *reason = M_CheatUnavailable(itemOn);
    if (reason && *reason) M_WriteText(48, 170, reason);
}

// The small footer uses the engine HUD font. Navigation labels use the
// reference menu item's height, with the same baseline for every choice.
void M_CheatLabelsRow(uint16_t *line, int y, const uint16_t *palette)
{
    if (messageToPrint) return;
    if (currentMenu == &SoundDef) {
        unsigned row = (unsigned)(y - SoundDef.y - LINEHEIGHT * sound_mute);
        unsigned height = M_MenuLabelHeight();
        if (row < height)
            presto_label_row(line, SoundDef.x, row, height, presto_sound_muted ? "Unmute" : "Mute", palette);
        return;
    }
    if (currentMenu != &OptionsDef && currentMenu != &CheatsDef) return;
    int top = OptionsDef.y + LINEHEIGHT * cheats;
    int x = OptionsDef.x;
    const char *label = "Cheats";
    int choice = -1;
    if (currentMenu == &CheatsDef) {
        x = CheatsDef.x;
        if (y < CheatsDef.y) {
            top = 32;
        } else {
            int slot = (y - CheatsDef.y) / LINEHEIGHT;
            if (slot >= visible_cheats) return;
            top = CheatsDef.y + slot * LINEHEIGHT;
            choice = M_FirstCheat() + slot;
            label = cheat_entries[choice].label;
        }
    }
    unsigned row = (unsigned)(y - top);
    unsigned height = M_MenuLabelHeight();
    if (row >= height) return;

    presto_label_row(line, x, row, height, label, palette);
    if (choice == CheatWarp || choice == CheatMusic) {
        char target[] = "< E1M1 >";
        target[5] = '0' + (choice == CheatWarp ? warp_map : music_track);
        presto_label_row(line, 202, row, height, target, palette);
    }
}

static void M_ApplyCheat(int choice)
{
    if (M_CheatUnavailable(choice)) return;
    if (choice == CheatWarp)
        G_DeferedInitNew(gameskill, 1, warp_map, false);
    else if (choice == CheatMusic)
        S_ChangeMusic(mus_e1m1 + music_track - 1, true);
    else if (choice == CheatReveal)
        AM_CycleReveal();
    else {
        event_t key = {.type = ev_keydown};
        for (const char *c = cheat_entries[choice].code; *c; ++c) {
            key.data2 = *c;
            ST_Responder(&key);
        }
    }
    M_ClearMenus();
}

static void M_OpenCheats(int choice)
{
    (void)choice;
    M_SetupNextMenu(&CheatsDef);
}
