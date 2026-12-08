// The stage/screen state, GameView_804A9950 (include/game/GameView.h).
// The string tables come first: their literals open the unit's .sdata2 (0x80540F58-0x80541118).
// The view is reached through getGameView_802D6A9C() (this unit's accessor, inlined under
// deferred inlining): the call's extra inline nodes are what make clearSlots' first loop
// unroll by two as in the original (gGameRoot_8053AAF8->field_0x4->mView written out unrolls
// it fully), and testOrSetBit_802D46D8 match; no function changes for the worse.

#include "game/GameAudio.h"
#include "game/BgRewrite.h"
#include "game/ActorBase.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/act/act_oshin_unidentified_803276C4.h"
#include "game/cls_804AE9B0.h"
#include "game/tu_80379F84.h"
#include "game/save_data_803B8C74.h"
#include "game/Camera.h"
#include "game/Effect.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/Message.h"
#include "game/Player.h"
#include "game/PlayerBit.h"
#include "game/StageFlag.h"
#include "game/VecEpsilon.h"
#include "game/Map.h"
#include "game/tu_801E9AFC.h"
#include "game/tu_80212AC0.h"
#include "game/navi_list_8021F064.h"
#include "game/act/singleton_801DAC6C.h"
#include "game/zora_escort_goal_list_80127E20.h"
#include "game/ice_floor_check_list_8012F3E4.h"
#include "game/tu_8012FF9C.h"
#include "game/escort_actor_list_80131D98.h"
#include "game/act/act_small_key.h"
#include <stdio.h>

// The players' positions on a new screen, from its top-left corner (fn_802DA010, fn_802DA788).
static const f32 lbl_8046E148[4][3] = {
    {192.0f, 200.0f, 0.0f},
    {224.0f, 200.0f, 0.0f},
    {192.0f, 232.0f, 0.0f},
    {224.0f, 232.0f, 0.0f},
};

// The switch actors spawnScreenActors_802D8328 spawns before the rest of a screen's actors.
static const u32 lbl_8046E178[6] = {'CKSW', 'ONOF', 'OFFS', 'GLBS', 'LCLS', 'SWT4'};

// The two tile codes fn_802D4CCC writes for a screen's slot kind (fn_802DED40).
static const u16 lbl_8046E190[15][2] = {
    {0x0000, 0x0000}, {0x0000, 0x0000}, {0x0018, 0x0028}, {0x0019, 0x0029}, {0x001A, 0x002A},
    {0x001B, 0x002B}, {0x001C, 0x002C}, {0x001D, 0x002D}, {0x001E, 0x002E}, {0x001F, 0x002F},
    {0x00A0, 0x00B0}, {0x00A1, 0x00B1}, {0x00A2, 0x00B2}, {0x00A3, 0x00B3}, {0x0FFF, 0x100F},
};

// Bit masks, most significant bit first: bit n of a word list is
// list[n / 32] & lbl_8046E1CC[n % 32].
static const u32 lbl_8046E1CC[32] = {
    0x80000000, 0x40000000, 0x20000000, 0x10000000, 0x08000000, 0x04000000, 0x02000000, 0x01000000,
    0x00800000, 0x00400000, 0x00200000, 0x00100000, 0x00080000, 0x00040000, 0x00020000, 0x00010000,
    0x00008000, 0x00004000, 0x00002000, 0x00001000, 0x00000800, 0x00000400, 0x00000200, 0x00000100,
    0x00000080, 0x00000040, 0x00000020, 0x00000010, 0x00000008, 0x00000004, 0x00000002, 0x00000001,
};

// Stage names per (stage, level) (field_0x4, mLevel_0x8): fn_802D8128 / fn_802D8228
// build the archive names from them; the last row is empty.
static const char* lbl_804A9530[19][4] = {
    {"010", "011", "200", "013"},
    {"020", "021", "201", "023"},
    {"030", "031", "202", "033"},
    {"040", "041", "203", "043"},
    {"050", "051", "204", "053"},
    {"060", "061", "205", "063"},
    {"070", "071", "206", "073"},
    {"080", "207", "081", "083"},
    {"002", "001", "000", "990"},
    {"004", "005", "006", "991"},
    {"007", "008", "009", "992"},
    {"090", "091", "092", "093"},
    {"094", "095", "096", "097"},
    {"100", "110", "101", "102"},
    {"103", "111", "112", "104"},
    {"105", "106", "107", "108"},
    {"109", "113", "114", "115"},
    {"116", "100", "100", "100"},
    {NULL, NULL, NULL, NULL},
};

// "a"-"z", "1a", "1b" (getStageBgName_802D9C4C, indexed by field_0x40).
static const char* lbl_804A9660[28] = {
    "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r", "s",
    "t", "u", "v", "w", "x", "y", "z", "1a", "1b",
};

// "0"-"F" (fn_802D9C1C, indexed by field_0x44).
static const char* lbl_804A96D0[16] = {
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "A", "B", "C", "D", "E", "F",
};

// CSV names per (stage, level), and their second variants (both read by fn_802D3D48).
static const char* lbl_804A9710[18][4] = {
    {"map010.csv", "map011.csv", "map200.csv", "map013.csv"},
    {"map020.csv", "map021.csv", "map201.csv", "map023.csv"},
    {"map030.csv", "map031.csv", "map202.csv", "map033.csv"},
    {"map040.csv", "map041.csv", "map203.csv", "map043.csv"},
    {"map050.csv", "map051.csv", "map204.csv", "map053.csv"},
    {"map060.csv", "map061.csv", "map205.csv", "map063.csv"},
    {"map070.csv", "map071.csv", "map206.csv", "map073.csv"},
    {"map080.csv", "map207.csv", "map081.csv", "map083.csv"},
    {"map002.csv", "map001.csv", "map000.csv", "map990.csv"},
    {"map004.csv", "map005.csv", "map006.csv", "map991.csv"},
    {"map007.csv", "map008.csv", "map009.csv", "map992.csv"},
    {"map090.csv", "map091.csv", "map092.csv", "map093.csv"},
    {"map094.csv", "map095.csv", "map096.csv", "map097.csv"},
    {"map100.csv", "map110.csv", "map101.csv", "map102.csv"},
    {"map103.csv", "map111.csv", "map112.csv", "map104.csv"},
    {"map105.csv", "map106.csv", "map107.csv", "map108.csv"},
    {"map109.csv", "map113.csv", "map114.csv", "map115.csv"},
    {"map116.csv", "map100.csv", "map100.csv", "map100.csv"},
};

static const char* lbl_804A9830[18][4] = {
    {"map010_1.csv", "map011_1.csv", "map200.csv", "map013_1.csv"},
    {"map020_1.csv", "map021_1.csv", "map201.csv", "map023_1.csv"},
    {"map030_1.csv", "map031_1.csv", "map202.csv", "map033_1.csv"},
    {"map040_1.csv", "map041_1.csv", "map203.csv", "map043_1.csv"},
    {"map050_1.csv", "map051_1.csv", "map204.csv", "map053_1.csv"},
    {"map060_1.csv", "map061_1.csv", "map205.csv", "map063_1.csv"},
    {"map070_1.csv", "map071_1.csv", "map206.csv", "map073_1.csv"},
    {"map080_1.csv", "map207.csv", "map081_1.csv", "map083_1.csv"},
    {"map002_1.csv", "map001_1.csv", "map000_1.csv", "map990_1.csv"},
    {"map004_1.csv", "map005_1.csv", "map006_1.csv", "map991.csv"},
    {"map007_1.csv", "map008_1.csv", "map009_1.csv", "map992_1.csv"},
    {"map090.csv", "map091.csv", "map092.csv", "map093.csv"},
    {"map094.csv", "map095.csv", "map096.csv", "map097.csv"},
    {"map100.csv", "map110.csv", "map101.csv", "map102.csv"},
    {"map103.csv", "map111.csv", "map112.csv", "map104.csv"},
    {"map105.csv", "map106.csv", "map107.csv", "map108.csv"},
    {"map109.csv", "map113.csv", "map114.csv", "map115.csv"},
    {"map116.csv", "map100.csv", "map100.csv", "map100.csv"},
};

// Componentwise nearZero of two TVec2f vectors (same shape as VecEpsilon.h's epsilonEqualsXY).
static inline bool epsilonEquals(const JGeometry::TVec2f& a, const JGeometry::TVec2f& b, f32 eps) {
    bool equal = false;
    if (nearZero(a.x - b.x, eps) && nearZero(a.y - b.y, eps)) {
        equal = true;
    }
    return equal;
}

// Clears every screen's two bit tables and its byte table.
inline void GameView_804A9950::clearScreenBits() {
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 10; col++) {
            for (int bit = 0; bit < 1024; bit += 32) {
                getGameView_802D6A9C()->field_0x3548[row][col][bit / 32] = 0;
                getGameView_802D6A9C()->field_0x6768[row][col][bit / 32] = 0;
            }
            for (int i = 0; i < 0x100; i++) {
                getGameView_802D6A9C()->field_0x9968[row][col][i] = 0;
            }
        }
    }
}

// resetStage_802DA8DC, restartStage_802DBD60 and vfunc_0xC inline these two instruction for instruction
// (no out-of-line copy). Clears the screen masks (fn_802DEE2C), the per-screen layer
// masks, the layer slot lists and the per-screen bit tables.
inline void GameView_804A9950::clearStageTables() {
    fn_802DEE2C();
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 10; col++) {
            for (int slot = 0; slot < 8; slot++) {
                getGameView_802D6A9C()->field_0x1048[row][col][slot] = 0;
            }
        }
    }
    for (int layer = 0; layer < 8; layer++) {
        for (int i = 0; i < 0x40; i++) {
            getGameView_802D6A9C()->field_0x2948[layer][i] = 0;
        }
    }
    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < 0x80; i++) {
            getGameView_802D6A9C()->field_0x2d48[k][i] = 0;
        }
    }
    clearScreenBits();
}

// Frees the eight key slots (fn_802D6F38) and the eight pair slots (fn_802D6D70).
inline void GameView_804A9950::clearSlots() {
    for (int i = 0; i < 8; i++) {
        getGameView_802D6A9C()->field_0x13068[i] = 0;
        getGameView_802D6A9C()->field_0x13088[i].set(0.0f, 0.0f);
        getGameView_802D6A9C()->field_0x130c8[i] = -1;
    }
    for (int i = 0; i < 8; i++) {
        getGameView_802D6A9C()->field_0x130e8[i].set(0.0f, 0.0f);
        getGameView_802D6A9C()->field_0x13128[i] = -1;
        getGameView_802D6A9C()->field_0x13148[i].set(0.0f, 0.0f);
        getGameView_802D6A9C()->field_0x13188[i] = -1;
    }
}

// Places the four players at lbl_8046E148 from the screen's top-left corner
// (fn_802DA010, fn_802DA788, resetStage_802DA8DC, fn_802DB6F0 and vfunc_0xC inline it; no copy).
inline void GameView_804A9950::placePlayers() {
    for (int i = 0; i < 4; i++) {
        JGeometry::TVec3f pos(lbl_8046E148[i][0], lbl_8046E148[i][1], lbl_8046E148[i][2]);
        pos.x += mVisibleBox.i.x;
        pos.y += mVisibleBox.i.y;
        fn_8023F1D4(i, &pos, 2, 0, 0);
    }
}

// Two blocks that fn_802DA010, resetStage_802DA8DC, fn_802DB6F0 and fn_802DCE5C inline
// instruction for instruction (no out-of-line copy is left in the unit); resetStage_802DA8DC
// stores field_0x131f1-0x131f3 between them, the others run them back to back.
// Restarts the time limit from the save file's setting (byte 0x7C / 0x7D).
inline void GameView_804A9950::restartTimeLimit() {
    fn_802D752C(0);
    u8 enabled;
    if (gGameRoot_8053AAF8->field_0x7f != 0) {
        enabled = lbl_8050EC80.getCurrentFile().field_0x5c[0];
    } else {
        enabled = lbl_8050EC80.getCurrentFile().field_0x5c[1];
    }
    fn_802D7440(enabled == 1);
}

// Clears the current screen's low 16 flag bits, the per-bit counters and values, and the
// layer slots. The bit table is cleared a word per 32 bits, as in fn_802D9CD8.
inline void GameView_804A9950::clearScreenState() {
    getGameView_802D6A9C()->field_0x178[mScreenY_0x18][mScreenX_0x14] &= 0xFFFF0000;
    for (int i = 0; i < 0x10; i++) {
        getGameView_802D6A9C()->field_0x308[i] = 0;
    }
    for (int bit = 0; bit < 0x400; bit += 32) {
        getGameView_802D6A9C()->field_0x328[bit / 32] = 0xFF;
        getGameView_802D6A9C()->field_0x12f68[bit / 32] = 0;
    }
    for (int layer = 0; layer < 8; layer++) {
        getGameView_802D6A9C()->field_0x6748[layer] = 0;
        for (int i = 0; i < 0x40; i++) {
            getGameView_802D6A9C()->field_0x2948[layer][i] = 0;
        }
    }
}

// The step by which vfunc_0x10 runs the field_0xf0 offsets down to 0 (the unit's .sdata).
static f32 lbl_8053A1A8 = 0.2f;

// Clears every screen's flag words and 64-bit masks, the per-bit counters and values,
// the per-(stage, level) bits, the layer counters and the per-screen bit tables.
void fn_802DEE2C(void) {
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 10; col++) {
            getGameView_802D6A9C()->field_0x178[row][col] = 0;
            getGameView_802D6A9C()->field_0x3c8[0][row][col] = 0;
            getGameView_802D6A9C()->field_0x3c8[1][row][col] = 0;
            getGameView_802D6A9C()->field_0x3c8[2][row][col] = 0;
            getGameView_802D6A9C()->field_0x3c8[3][row][col] = 0;
        }
    }
    for (int i = 0; i < 0x20; i++) {
        getGameView_802D6A9C()->field_0x308[i] = 0;
        getGameView_802D6A9C()->field_0x328[i] = 0xFF;
        getGameView_802D6A9C()->field_0x12f68[i] = 0;
        getGameView_802D6A9C()->field_0x12fe8[i] = 0;
    }
    for (int stage = 0; stage < 8; stage++) {
        for (int level = 0; level < 4; level++) {
            getGameView_802D6A9C()->field_0x348[stage][level] = 0;
        }
    }
    for (int layer = 0; layer < 8; layer++) {
        getGameView_802D6A9C()->field_0x6748[layer] = 0;
    }
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 10; col++) {
            for (int i = 0; i < 32; i++) {
                getGameView_802D6A9C()->field_0xfd68[row][col][i] = 0;
            }
        }
    }
}

u8 fn_802DEDFC(const s32* dir) {
    return getGameView_802D6A9C()->fn_802DCE5C(dir);
}

// The view's fn_802D7B34 / fn_802D7BE8 as free functions (forwards).
// Not auto-inlined: fn_802D4CCC calls fn_802DED40 and fn_802DEC40 out of line in the
// original (docs/INLINING.md, pragma rule 1).
#pragma auto_inline off
// FIXME(shotgun): 92.60 %, missing/extra; behaviour near.
// (view reload after __shl2i)
s32 fn_802DED40(s32 layer, s32 slot) {
    return getGameView_802D6A9C()->fn_802D7B34(layer, slot);
}

// FIXME(shotgun): 79.73 %, missing/extra; behaviour near.
// (view reload after __shl2i)
void fn_802DEC40(s32 layer, s32 slot, u32 value) {
    getGameView_802D6A9C()->fn_802D7BE8(layer, slot, value);
}
#pragma auto_inline reset

bool fn_802DEBF8(void) {
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        return false;
    }
    if (getGameView_802D6A9C()->mStage_0x4 == 8 && getGameView_802D6A9C()->mLevel_0x8 == 3) {
        return true;
    }
    return false;
}

// Stage (9, 3), or stage 13 and up, with gGameRoot_8053AAF8->0x7F set (vfunc_0x10 inlines it).
bool fn_802DEBA0(void) {
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        return false;
    }
    GameRootSub04_801F856C* sub = gGameRoot_8053AAF8->field_0x4;
    if ((sub->mView->mStage_0x4 == 9 && sub->mView->mLevel_0x8 == 3) ||
        getGameView_802D6A9C()->mStage_0x4 >= 13) {
        return true;
    }
    return false;
}

bool fn_802DEB58(void) {
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        return false;
    }
    if (getGameView_802D6A9C()->mStage_0x4 == 3 && getGameView_802D6A9C()->mLevel_0x8 == 1) {
        return true;
    }
    return false;
}

bool fn_802DEABC(void) {
    if (gGameRoot_8053AAF8->field_0x7f != 0) {
        GameRootSub04_801F856C* sub = gGameRoot_8053AAF8->field_0x4;
        if (sub->mView->mStage_0x4 == 7 && sub->mView->mLevel_0x8 == 0) {
            return true;
        }
        if (gGameRoot_8053AAF8->field_0x4->mView->mStage_0x4 == 7 &&
            gGameRoot_8053AAF8->field_0x4->mView->mLevel_0x8 == 2) {
            return true;
        }
        return false;
    }
    s32 n = lbl_80529DEC.field_0x12c + lbl_80529DEC.field_0x128 * 4;
    if (n == 4 || n == 9) {
        return true;
    }
    return false;
}

bool fn_802DEA34(void) {
    if (gGameRoot_8053AAF8->field_0x7f != 0) {
        GameRootSub04_801F856C* sub = gGameRoot_8053AAF8->field_0x4;
        if (sub->mView->mStage_0x4 == 6 && sub->mView->mLevel_0x8 == 0) {
            return true;
        }
        if (gGameRoot_8053AAF8->field_0x4->mView->mStage_0x4 == 6 &&
            gGameRoot_8053AAF8->field_0x4->mView->mLevel_0x8 == 1) {
            return true;
        }
        if (gGameRoot_8053AAF8->field_0x4->mView->mStage_0x4 == 6 &&
            gGameRoot_8053AAF8->field_0x4->mView->mLevel_0x8 == 3) {
            return true;
        }
        return false;
    }
    return false;
}

// Stage (2, 3) or (7, 1) with gGameRoot_8053AAF8->0x7F set; else world slot 1 or 6.
// Same shape as fn_802DE93C below.
bool fn_802DE9A0(void) {
    if (gGameRoot_8053AAF8->field_0x7f != 0) {
        GameRootSub04_801F856C* sub = gGameRoot_8053AAF8->field_0x4;
        if ((sub->mView->mStage_0x4 == 2 && sub->mView->mLevel_0x8 == 3) ||
            (getGameView_802D6A9C()->mStage_0x4 == 7 && getGameView_802D6A9C()->mLevel_0x8 == 1)) {
            return true;
        }
        return false;
    }
    s32 n = lbl_80529DEC.field_0x12c + lbl_80529DEC.field_0x128 * 4;
    if (n == 1 || n == 6) {
        return true;
    }
    return false;
}

// Stage (4, 0) or (7, 2), with gGameRoot_8053AAF8->0x7F set.
bool fn_802DE93C(void) {
    if (gGameRoot_8053AAF8->field_0x7f != 0) {
        GameRootSub04_801F856C* sub = gGameRoot_8053AAF8->field_0x4;
        if ((sub->mView->mStage_0x4 == 4 && sub->mView->mLevel_0x8 == 0) ||
            (getGameView_802D6A9C()->mStage_0x4 == 7 && getGameView_802D6A9C()->mLevel_0x8 == 2)) {
            return true;
        }
        return false;
    }
    return false;
}

bool fn_802DE814(void) {
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        return false;
    }
    s32 stage = lbl_80529DEC.mStage_0x118;
    if ((stage == 0 && lbl_80529DEC.mLevel_0x11c == 2) ||
        (stage == 1 && lbl_80529DEC.mLevel_0x11c == 2) ||
        (stage == 2 && lbl_80529DEC.mLevel_0x11c == 2) ||
        (stage == 3 && lbl_80529DEC.mLevel_0x11c == 2) ||
        (stage == 4 && lbl_80529DEC.mLevel_0x11c == 2) ||
        (stage == 5 && lbl_80529DEC.mLevel_0x11c == 2) ||
        (stage == 6 && lbl_80529DEC.mLevel_0x11c == 2) ||
        (stage == 7 && lbl_80529DEC.mLevel_0x11c == 1) ||
        (stage == 10 && lbl_80529DEC.mLevel_0x11c == 2))
    {
        return true;
    }
    return false;
}

bool fn_802DE7CC(void) {
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        return false;
    }
    if (getGameView_802D6A9C()->mStage_0x4 == 0 && getGameView_802D6A9C()->mLevel_0x8 == 0) {
        return true;
    }
    return false;
}

bool fn_802DE764(s32 stage, s32 level, s32 value) {
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        return false;
    }
    GameView_804A9950* view = getGameView_802D6A9C();
    if (stage == view->mStage_0x4 && level == view->mLevel_0x8 && value == view->field_0x60[view->mScreenY_0x18][view->mScreenX_0x14]) {
        return true;
    }
    return false;
}

GameView_804A9950::GameView_804A9950() {
    mStage_0x4 = 0;
    mLevel_0x8 = 0;
    mScreenX_0x14 = 0;
    mScreenY_0x18 = 0;
    field_0x34 = 0;
    field_0x38 = 0;
    field_0x3c = 0;
    field_0x40 = 0;
    field_0x44 = 0;
    field_0x48 = 0;
    field_0x4c = 0;
    field_0x50 = 0;
    field_0x54 = 0;
    field_0x58 = 0;
    field_0xec = 0;
    field_0xdc.set(0.0f, 0.0f, 512.0f, 512.0f);
    field_0x131f7 = 0;
    field_0x131f8 = 0;
}

// FIXME: the other GameView_804A9950 functions before 0x802DE814 are not written yet.

GameView_804A9950::~GameView_804A9950() {}

// FIXME: 99.08 %, regalloc-only; behaviour clean.
// Regalloc only: clearStageTables' first loop (zero and row counters swapped, as
// resetStage_802DA8DC) and the registers around the four save-file flag tests. The flags
// are tested directly: through isStageFlagSet the bit-12 test becomes extrwi. where the
// target has rlwinm. like the other three.
// Enters the stage: clears every table, rebuilds the map (fn_802D3D48, fn_802D92F0,
// loadScreenTiles_802D8D50), places the players, spawns the 'RANK' and 'GBAO' actors, sets the camera
// and the time limit, and reads the save row's flags.
void GameView_804A9950::vfunc_0xC() {
    int i;
    getGameView_802D6A9C()->field_0x1328c = 0;
    clearStageTables();
    clearSlots();
    for (i = 0; i < 16; i++) {
        field_0xf0[i].set(0.0f, 0.0f);
    }
    fn_802D3D48();
    for (i = 0; i < 4; i++) {
        if (isPlayerBitSet(gGameRoot_8053AAF8, i) == true &&
            lbl_8053AD30->fn_8030A308(getPlayerInputSlot_8030AAF4(i)) == 1) {
            if (gGameRoot_8053AAF8->field_0x7f == 0 || lbl_80529DEC.mStage_0x118 != 10 || lbl_80529DEC.mLevel_0x11c != 2) {
                fn_80303870(i);
            }
        }
        field_0x131a8[i] = -1;
    }
    fn_802D7920(1);
    fn_802D790C(1);
    getGameView_802D6A9C()->field_0x174 = 0;
    for (i = 0; i < 0x10; i++) {
        field_0x131b8[i] = 0;
        field_0x131df[i] = 0;
    }
    fn_802D782C(0);
    restartTimeLimit();
    getGameView_802D6A9C()->field_0x131f1 = 0;
    fn_802D6BF8(0);
    fn_802D6BE0(0);
    fn_802D6BC8(0);
    fn_802D6AAC(0);
    getGameView_802D6A9C()->field_0x131f5 = 0;
    gGameRoot_8053AAF8->fn_80134D14(0);
    fn_802D92F0();
    loadScreenTiles_802D8D50(false);
    placePlayers();
    spawnScreenActors_802D8328(true, true);
    JGeometry::TVec3f rankPos(0.0f, 0.0f, 0.0f);
    getActorManager_801F856C()->spawnActor_801F9484('RANK', 0, &rankPos, 0, -1, -1);
    JGeometry::TVec3f gbaoPos(0.0f, 0.0f, 0.0f);
    getActorManager_801F856C()->spawnActor_801F9484('GBAO', 0, &gbaoPos, 0, -1, -1);
    gGameRoot2_8053AB10->field_0x24->mVisibleBox_0x154.set(mVisibleBox);
    gGameRoot2_8053AB10->field_0x20->mLayerOrigin_0x2368 = JGeometry::TVec3f(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
    if (gGameRoot_8053AAF8->field_0x7f == 1) {
        field_0xc4 = 36000;
    } else {
        field_0xc4 = 10800;
    }
    for (i = 0; i < 4; i++) {
        field_0x1323c[i] = 0.0f;
        field_0x1324c[i] = 0.0f;
        field_0x1325c[i] = 0.0f;
        field_0x1326c[i] = 0.0f;
        field_0x1327c[i] = 0;
    }
    gGameRoot_8053AAF8->fn_80134FE0(0);
    gGameRoot_8053AAF8->fn_80134FBC(0);
    for (i = 0; i < 4; i++) {
        field_0x131d8[i] = 0;
    }
    if (lbl_8050EC80.getCurrentFile().mFlags & (1 << (3 * 4 + 0))) {
        field_0x131f7 |= 1;
    }
    if (lbl_8050EC80.getCurrentFile().mFlags & (1 << (4 * 4 + 1))) {
        field_0x131f7 |= 2;
    }
    if (lbl_8050EC80.getCurrentFile().mFlags & (1 << (5 * 4 + 0))) {
        field_0x131f7 |= 4;
    }
    if (lbl_8050EC80.getCurrentFile().mFlags & (1 << (6 * 4 + 0))) {
        field_0x131f7 |= 8;
    }
    for (i = 0; i < 8; i++) {
        if (fn_803B8EBC(i)) {
            field_0x131f8 |= (u8)(1 << i);
        }
    }
}

void GameView_804A9950::vfunc_0x10() {
    f32 x = field_0xf0[0].x;
    f32 y = field_0xf0[0].y;
    if (gGameRoot_8053AAF8->field_0x5c & 2) {
        y = -y;
        x = -x;
    }
    gGameRoot2_8053AB10->field_0x24->mOffset_0x1dc.set(x, y, 0.0f);

    for (int i = 0; i < 4; i++) {
        if (isPlayerActive_8023F264(i)) {
            s32 dx = field_0xf0[getPlayerLayer_8023DE58(i)].x;
            s32 dy = field_0xf0[getPlayerLayer_8023DE58(i)].y;
            if (gGameRoot_8053AAF8->field_0x5c & 2) {
                dy = -dy;
                dx = -dx;
            }
            fn_8023CCE8(i, dx);
            fn_8023CC5C(i, dy + (s32)field_0x1323c[i]);
        }
    }

    for (int i = 0; i < 16; i++) {
        if (field_0xf0[i].x > lbl_8053A1A8) {
            field_0xf0[i].x -= lbl_8053A1A8;
            gAudioMgr_8053AF80->playSystemSound_80458880(0x4F, -1);
        } else {
            field_0xf0[i].x = 0.0f;
        }
        if (field_0xf0[i].y > lbl_8053A1A8) {
            field_0xf0[i].y -= lbl_8053A1A8;
            gAudioMgr_8053AF80->playSystemSound_80458880(0x4F, -1);
        } else {
            field_0xf0[i].y = 0.0f;
        }
    }

    if (gGameRoot_8053AAF8->field_0x4c == 7 && !fn_802DEBA0() && !isInTransition_802DCD0C()) {
        fn_802D3A18();
    }

    for (int i = 0; i < 4; i++) {
        if (field_0x1327c[i] == 1) {
            field_0x1323c[i] += field_0x1324c[i];
            if (field_0x1323c[i] <= 0.0f) {
                field_0x1323c[i] = 0.0f;
                field_0x1327c[i] = 0;
            }
            field_0x1324c[i] -= field_0x1325c[i];
        } else if (field_0x1324c[i] != 0.0f) {
            field_0x1324c[i] += field_0x1326c[i];
            if (field_0x1324c[i] > 0.0f) {
                field_0x1324c[i] = 0.0f;
            }
        }
    }
}

void GameView_804A9950::vfunc_0x14() {}

u8 GameView_804A9950::fn_802DD3D4(const s32* dir) {
    s32 col = mScreenX_0x14;
    s32 row = mScreenY_0x18;
    s32 entered = 0;
    u32 exits = 0xF;
    field_0xc9 = 0;
    if (isInTransition_802DCD0C() == 0) {
        s32 end = getActorManager_801F856C()->getActorEnd();
        for (s32 i = 0; i < end; i++) {
            ActorBase_804A5770* actor = getActorManager_801F856C()->mActors[i];
            if (actor != NULL && actor->mActorId == 'SDSM') {
                exits = actor->mSpawnParam_0x90 >> 4;
                break;
            }
        }
        if (dir[0] > 0) {
            col++;
            field_0xc8 = 1;
        } else if (dir[0] < 0) {
            col--;
            field_0xc8 = 2;
        } else if (dir[1] > 0) {
            row++;
            field_0xc8 = 4;
        } else {
            row--;
            field_0xc8 = 8;
        }
        if (row >= 0 && row < 10 && col >= 0 && col < 10) {
            if (field_0x60[row][col] != 0xFF) {
                if (exits & field_0xc8) {
                    entered = true;
                } else {
                    field_0xc9 = 1;
                }
            } else if (!(exits & field_0xc8)) {
                field_0xc9 = 1;
            }
        }
    }
    return entered;
}

// FIXME: 98.84 %, regalloc-only; behaviour clean.
u8 GameView_804A9950::fn_802DCE5C(const s32* dir) {
    bool moved = false;
    if (isInTransition_802DCD0C() == 0) {
        restartTimeLimit();
        clearScreenState();
        if (dir[0] > 0) {
            mScreenX_0x14++;
            field_0xc8 = 1;
        } else if (dir[0] < 0) {
            mScreenX_0x14--;
            field_0xc8 = 2;
        } else if (dir[1] > 0) {
            mScreenY_0x18++;
            field_0xc8 = 4;
        } else {
            mScreenY_0x18--;
            field_0xc8 = 8;
        }
        fn_802D9FBC();
        fn_80231424();
        getActorManager_801F856C()->fn_801F7E88();
        loadScreenTiles_802D8D50(true);
        fn_802D6BE0(0);
        fn_802D6BC8(0);
        spawnScreenActors_802D8328(false, false);
        fn_802D6BF8(0);
        gGameRoot2_8053AB10->field_0x24->fn_8030C9E4(&mVisibleBox);
        moved = true;
    }
    return moved;
}

// Clears the screen (fn_802DA788 inlines it).
void GameView_804A9950::fn_802DCDF4() {
    getActorManager_801F856C()->fn_801F7CAC();
    getActorManager_801F856C()->setAllDefeated_801F6204(0);
    fn_80308D0C();
    getGameView_802D6A9C()->field_0x131de = 0;
    getEffectSystem_8013C824()->fn_8013C8CC();
    field_0xc9 = 0;
}

// Returns a byte like isInTransition_802DCD0C: the bool result is narrowed at the return
// (clrlwi r3, r6, 24).
u8 GameView_804A9950::stepScreen_802DCD1C(const s32* dir) {
    bool moved = false;
    if (isInTransition_802DCD0C() == 0) {
        if (dir[0] > 0) {
            mScreenX_0x14++;
        } else if (dir[0] < 0) {
            mScreenX_0x14--;
        } else if (dir[1] > 0) {
            mScreenY_0x18++;
        } else {
            mScreenY_0x18--;
        }
        fn_80231424();
        getActorManager_801F856C()->fn_801F7E88();
        loadScreenTiles_802D8D50(true);
        spawnScreenActors_802D8328(false, false);
        gGameRoot2_8053AB10->field_0x24->setNextVisibleBox_8030C928(&mVisibleBox);
        moved = true;
    }
    return moved;
}

u8 GameView_804A9950::isInTransition_802DCD0C() {
    return gGameRoot2_8053AB10->field_0x24->mInTransition_0x1e8;
}

// FIXME: 98.81 %, missing/extra; behaviour clean.
// Structurally close, one instruction: regalloc in clearStageTables' first loop
// (as resetStage_802DA8DC; the target copies its zero with two mr, ours one li), clearScreenState's
// bit-table loop as in fn_802DB6F0, and fn_802D7970's inlined view in r3 / value in r4
// swapped. Reloc-name: 1.0f / -1.0f as in fn_802DA010.
// Restarts the stage at the screen (field_0x24, field_0x28) as fn_802DA010 does. With
// field_0x131f9 == 2 it first clears every stage table, resets the players and rebuilds
// the map; with 3 it only resets the shadows. Then it places the players, spawns the
// 'GLWP' actor at player 0 (field_0x131f9 2 or 3) and re-enters the players' slots.
void GameView_804A9950::restartStage_802DBD60() {
    mScreenX_0x14 = field_0x24;
    mScreenY_0x18 = field_0x28;
    getActorManager_801F856C()->fn_801F7E88();
    restartTimeLimit();
    clearScreenState();
    fn_8038D454();
    if (getGameView_802D6A9C()->field_0x131f9 == 2) {
        clearStageTables();
        clearSlots();
        fn_802D7920(1);
        fn_802D790C(1);
        getGameView_802D6A9C()->field_0x174 = 0;
        fn_802D782C(0);
        getGameView_802D6A9C()->field_0x131f1 = 0;
        fn_802D6BF8(0);
        fn_802D6BE0(0);
        fn_802D6BC8(0);
        getGameView_802D6A9C()->field_0x131f5 = 0;
        gGameRoot2_8053AB10->field_0x2c->fn_80158B3C();
        for (int i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i)) {
                fn_80235918(i);
            }
            fn_8023EE28(i);
        }
        getGameView_802D6A9C()->field_0x1328c = 0;
        fn_802D7970(getGameView_802D6A9C()->field_0x38);
        gGameRoot_8053AAF8->startStageMusic_80138B7C();
        fn_8022ADCC();
        fn_8016A3AC()->fn_8016A330();
        fn_802D92F0();
    } else if (getGameView_802D6A9C()->field_0x131f9 == 3) {
        gGameRoot2_8053AB10->field_0x2c->fn_80158B3C();
        if (getGameView_802D6A9C()->mStage_0x4 != 7 || getGameView_802D6A9C()->mLevel_0x8 != 3) {
            fn_8022ADE4();
        }
    }
    loadScreenTiles_802D8D50(false);
    getActorManager_801F856C()->fn_801F7B18();
    getActorManager_801F856C()->setAllDefeated_801F6204(0);
    fn_80308D0C();
    if (gGameRoot_8053AAF8->field_0x7f == 1) {
        field_0xc4 = 36000;
    } else {
        field_0xc4 = 10800;
    }
    getEffectSystem_8013C824()->fn_8013C8CC();
    fn_802D782C(0);
    placePlayers();
    fn_8022BD70();
    lbl_8053AD70->fn_8037AE30();
    spawnScreenActors_802D8328(false, false);
    if (getGameView_802D6A9C()->field_0x131f9 == 2 || getGameView_802D6A9C()->field_0x131f9 == 3) {
        JGeometry::TVec3f pos = *getPlayerPos_8023E724(0);
        pos.z = 0.0f;
        getActorManager_801F856C()->spawnActor_801F9484('GLWP', 0, &pos, 0x100, -1, -1);
    }
    gGameRoot2_8053AB10->field_0x24->mVisibleBox_0x154.set(mVisibleBox);
    gGameRoot2_8053AB10->field_0x20->mLayerOrigin_0x2368 = JGeometry::TVec3f(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
    if (gGameRoot_8053AAF8->field_0x7f == 1) {
        field_0xc4 = 36000;
    } else {
        field_0xc4 = 10800;
    }
    fn_8023F78C();
    if (getGameView_802D6A9C()->field_0x131f9 >= 2) {
        if (getGameView_802D6A9C()->field_0x131f9 == 2) {
            fn_8023F6C4();
        }
        fn_8023077C();
        fn_802D6AAC(1);
    }
    for (int i = 0; i < 4; i++) {
        if (field_0x131a8[i] >= 0) {
            fn_8022F9E4(i, field_0x131a8[i], false, true);
        }
    }
    JGeometry::TVec3f* pos = getPlayerPos_8023E724(0);
    Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
    if (camera->mBlendBoxOn_0x840 == 0) {
        camera->mBlendBoxOn_0x840 = 1;
        // Chained so the corners are stored f.x, i.x, f.y, i.y, as the target does.
        camera->mBlendBox_0x844.i.x = camera->mBlendBox_0x844.f.x = pos->x;
        camera->mBlendBox_0x844.i.y = camera->mBlendBox_0x844.f.y = pos->y;
        camera->mBlendWeight_0x854 = 1.0f;
        camera->mMargin_0x1d4 = -1.0f;
        camera->mMinHalfWidth_0x1d8 = -1.0f;
    }
}


// FIXME: 99.02 %, regalloc-only; behaviour clean.
// Regalloc only, in the inlined clearScreenState's bit-table loop (0x328 /
// 0x12F68: the target's offset and word counters are r7 / r8, ours r8 / r4). Reloc-name:
// 1.0f / -1.0f, as in fn_802DA010. The camera corners are stored f.x, i.x, f.y, i.y (chained assignments; TBox2::set
// stores i first).
void GameView_804A9950::fn_802DB6F0() {
    mScreenX_0x14 = field_0x24;
    mScreenY_0x18 = field_0x28;
    getActorManager_801F856C()->fn_801F7E88();
    restartTimeLimit();
    clearScreenState();
    fn_8038D454();
    loadScreenTiles_802D8D50(false);
    getActorManager_801F856C()->fn_801F7B18();
    getActorManager_801F856C()->setAllDefeated_801F6204(0);
    fn_80308D0C();
    fn_802D9FBC();
    getEffectSystem_8013C824()->fn_8013C8CC();
    fn_802D782C(0);
    placePlayers();
    fn_8022BD70();
    lbl_8053AD70->fn_8037AE30();
    spawnScreenActors_802D8328(false, false);
    gGameRoot2_8053AB10->field_0x24->mVisibleBox_0x154.set(mVisibleBox);
    gGameRoot2_8053AB10->field_0x20->mLayerOrigin_0x2368 = JGeometry::TVec3f(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
    fn_802D9FBC();
    for (int i = 0; i < 4; i++) {
        fn_80230498(i, fn_8023E604(i), fn_8023CBC0(i), fn_8023BCD4(i), -0x80, -0x80, true);
    }
    JGeometry::TVec3f* pos = fn_8023E604(0);
    Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
    if (camera->mBlendBoxOn_0x840 == 0) {
        camera->mBlendBoxOn_0x840 = 1;
        // Chained so the corners are stored f.x, i.x, f.y, i.y, as the target does.
        camera->mBlendBox_0x844.i.x = camera->mBlendBox_0x844.f.x = pos->x;
        camera->mBlendBox_0x844.i.y = camera->mBlendBox_0x844.f.y = pos->y;
        camera->mBlendWeight_0x854 = 1.0f;
        camera->mMargin_0x1d4 = -1.0f;
        camera->mMinHalfWidth_0x1d8 = -1.0f;
    }
}

// FIXME: 98.63 %, different; behaviour clean.
// Structurally close: regalloc in clearStageTables' first loop (the target's
// zero and row counters are r3 / r4, ours r4 / r3, as in restartStage_802DBD60 and vfunc_0xC) and one
// instruction in clearScreenState's bit-table loop (the target copies the 0 with mr r8, r0
// where ours loads li r7, 0xFF a slot later). Reloc-name: 1.0f / -1.0f as in fn_802DA010.
void GameView_804A9950::resetStage_802DA8DC() {
    mScreenX_0x14 = field_0x24;
    mScreenY_0x18 = field_0x28;
    getActorManager_801F856C()->fn_801F7E88();
    clearStageTables();
    clearSlots();
    fn_802D790C(1);
    getGameView_802D6A9C()->field_0x174 = 0;
    for (int i = 0; i < 0x10; i++) {
        field_0x131b8[i] = 0;
        field_0x131df[i] = 0;
    }
    fn_802D782C(0);
    restartTimeLimit();
    getGameView_802D6A9C()->field_0x131f1 = 0;
    fn_802D6BF8(0);
    fn_802D6BE0(0);
    clearScreenState();
    fn_8038D454();
    loadScreenTiles_802D8D50(false);
    getActorManager_801F856C()->fn_801F7B18();
    getActorManager_801F856C()->setAllDefeated_801F6204(0);
    fn_80308D0C();
    fn_802D9FBC();
    getEffectSystem_8013C824()->fn_8013C8CC();
    fn_802D782C(0);
    fn_8023F78C();
    fn_8023F728();
    lbl_8053AED0->fn_8043D834();
    placePlayers();
    fn_8022BD70();
    lbl_8053AD70->fn_8037AE30();
    spawnScreenActors_802D8328(false, false);
    gGameRoot2_8053AB10->field_0x24->mVisibleBox_0x154.set(mVisibleBox);
    gGameRoot2_8053AB10->field_0x20->mLayerOrigin_0x2368 = JGeometry::TVec3f(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
    fn_802D9FBC();
    fn_8023F78C();
    JGeometry::TVec3f* pos = getPlayerPos_8023E724(0);
    Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
    if (camera->mBlendBoxOn_0x840 == 0) {
        camera->mBlendBoxOn_0x840 = 1;
        camera->mBlendBox_0x844.i.x = camera->mBlendBox_0x844.f.x = pos->x;
        camera->mBlendBox_0x844.i.y = camera->mBlendBox_0x844.f.y = pos->y;
        camera->mBlendWeight_0x854 = 1.0f;
        camera->mMargin_0x1d4 = -1.0f;
        camera->mMinHalfWidth_0x1d8 = -1.0f;
    }
}

void GameView_804A9950::fn_802DA788() {
    if (mScreenX_0x14 < field_0x1c) {
        field_0x2c[0] = 1;
        field_0x2c[1] = 0;
    } else {
        field_0x2c[0] = -1;
        field_0x2c[1] = 0;
    }
    if (fn_802DEDFC(field_0x2c)) {
        fn_8038D454();
        fn_802DCDF4();
        placePlayers();
        fn_8022BD70();
        lbl_8053AD70->fn_8037AE30();
        fn_802D9FBC();
    }
}

u8 GameView_804A9950::fn_802DA630() {
    u8 busy = fn_802DA000();
    if (busy == 0) {
        f32 dx;
        if (field_0x2c[0] > 0) {
            dx = -70.0f;
        } else {
            dx = 70.0f;
        }
        JGeometry::TVec3f pos;
        int i;
        for (i = 0; i < 4; i++) {
            pos = *getPlayerPos_8023E724(i);
            pos.x += dx;
            fn_80230498(i, &pos, fn_8023CBC0(i), 0xFF, -0x80, -0x80, true);
        }
        s32 end = getActorManager_801F856C()->getActorEnd();
        for (i = 0; i < end; i++) {
            OshinUnidentified_804AB528* actor = (OshinUnidentified_804AB528*)getActorManager_801F856C()->mActors[i];
            if (actor != NULL && actor->mActorId == ACTOR_OSIN && actor->field_0x230 == 2) {
                pos = actor->mPos;
                pos.x += dx;
                actor->mPos = pos;
                break;
            }
        }
    }
    return busy;
}

// FIXME: 98.97 %, regalloc-only; behaviour clean.
// Regalloc only, as fn_802DB6F0 (clearScreenState's bit-table loop); the camera
// corners as in fn_802DB6F0. Reloc-name: 1.0f / -1.0f are pooled after literals of functions
// not written yet.
void GameView_804A9950::fn_802DA010() {
    mScreenX_0x14 = field_0x24;
    mScreenY_0x18 = field_0x28;
    getActorManager_801F856C()->fn_801F7E88();
    restartTimeLimit();
    clearScreenState();
    fn_8038D454();
    loadScreenTiles_802D8D50(false);
    getActorManager_801F856C()->fn_801F7B18();
    getActorManager_801F856C()->setAllDefeated_801F6204(0);
    fn_80308D0C();
    fn_802D9FBC();
    getEffectSystem_8013C824()->fn_8013C8CC();
    fn_802D782C(0);
    placePlayers();
    fn_8022BD70();
    lbl_8053AD70->fn_8037AE30();
    spawnScreenActors_802D8328(false, false);
    gGameRoot2_8053AB10->field_0x24->mVisibleBox_0x154.set(mVisibleBox);
    gGameRoot2_8053AB10->field_0x20->mLayerOrigin_0x2368 = JGeometry::TVec3f(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
    JGeometry::TVec3f* pos = getPlayerPos_8023E724(0);
    Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
    if (camera->mBlendBoxOn_0x840 == 0) {
        camera->mBlendBoxOn_0x840 = 1;
        // Chained so the corners are stored f.x, i.x, f.y, i.y, as the target does.
        camera->mBlendBox_0x844.i.x = camera->mBlendBox_0x844.f.x = pos->x;
        camera->mBlendBox_0x844.i.y = camera->mBlendBox_0x844.f.y = pos->y;
        camera->mBlendWeight_0x854 = 1.0f;
        camera->mMargin_0x1d4 = -1.0f;
        camera->mMinHalfWidth_0x1d8 = -1.0f;
    }
    fn_802D9FBC();
}

u8 GameView_804A9950::fn_802DA000() {
    return gGameRoot2_8053AB10->field_0x24->mInTransition_0x1e8;
}

void GameView_804A9950::fn_802D9FF4(s32 a, s32 b) {
    field_0x24 = a;
    field_0x28 = b;
}

void GameView_804A9950::fn_802D9FE8(s32 a, s32 b) {
    field_0x1c = a;
    field_0x20 = b;
}

void GameView_804A9950::fn_802D9FBC() {
    if (gGameRoot_8053AAF8->field_0x7f == 1) {
        field_0xc4 = 0x8CA0;
    } else {
        field_0xc4 = 0x2A30;
    }
}

// FIXME: 97.92 %, regalloc-only; behaviour clean.
// Registers only, in the inlined clearScreenBits loop.
void GameView_804A9950::fn_802D9CD8() {
    fn_802D3D48();
    clearScreenBits();
    getActorManager_801F856C()->fn_801F7B18();
    fn_8016A3AC()->fn_8016A330();
    gGameRoot2_8053AB10->field_0x2c->fn_80158B3C();
    fn_802D92F0();
    loadScreenTiles_802D8D50(false);
    spawnScreenActors_802D8328(true, false);
    gGameRoot2_8053AB10->field_0x24->mVisibleBox_0x154.set(mVisibleBox);
    gGameRoot2_8053AB10->field_0x20->mLayerOrigin_0x2368 = JGeometry::TVec3f(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
}

void GameView_804A9950::fn_802D9CB0() {
    gGameRoot2_8053AB10->field_0x24->fn_8030C85C();
}

const char* GameView_804A9950::fn_802D9C7C(s32 stage, s32 level) {
    if (gGameRoot_8053AAF8->field_0x7f == 1) {
        return lbl_804A9530[stage][level];
    }
    return "500";
}

const char* GameView_804A9950::getStageBgName_802D9C4C() {
    if (field_0x40 >= 0 && field_0x40 < 28) {
        return lbl_804A9660[field_0x40];
    }
    return "a";
}

const char* GameView_804A9950::fn_802D9C1C() {
    if (field_0x44 >= 0 && field_0x44 < 16) {
        return lbl_804A96D0[field_0x44];
    }
    return "0";
}

// FIXME: 99.73 %, operands; behaviour drift.
// Structurally close, two instructions: in the inlined fn_802DEBA0 the target
// reloads the view for the stage >= 13 test (the fn_802DEBA0 family). The .rodata strings
// sit elsewhere in the target: "bg_%s_scl.szs", "bg_%s_ura_scl.szs" (not used here) and
// "bg_%s_gb_scl.szs" come before "bg_base_sch.szs".
// Loads the stage's background and object tile images and palettes into the tile map
// (the background set from getStageBgName_802D9C4C's name, the object set from fn_802D9C1C's).
void GameView_804A9950::fn_802D92F0() {
    char sch[0x20];
    char scl[0x20];
    char gbScl[0x20];
    gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
        gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "bg_base_sch.szs"), 0, 0, 0x6000, 0);
    gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
        gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "bg_base_sch.szs"), 0, 1, 0x6000, 0);
    const char* name = getStageBgName_802D9C4C();
    if (name[0] == 'u') {
        getGameView_802D6A9C()->field_0x131f1 = 1;
    }
    sprintf(sch, "bg_%s_sch.szs", name);
    sprintf(scl, "bg_%s_scl.szs", name);
    sprintf(gbScl, "bg_%s_gb_scl.szs", name);
    gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', sch), 0, 0, 0, 0);
    if (name[0] == 'c') {
        gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
            gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "bg_c2_sch.szs"), 0, 1, 0, 0);
    } else {
        gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', sch), 0, 1, 0, 0);
    }
    gGameRoot2_8053AB10->field_0x20->fn_802F9DA8(gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', scl), 0, 0, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->fn_802F9DA8(gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', gbScl), 0, 1, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->fn_802F9DA8(gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', gbScl), 0, 2, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->fn_802F9BE8(
        gGameRoot_8053AAF8->field_0xa4->getResource('SPL ', "bg_a_spl.szs"), 0, 0, 0);
    gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(
        gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "gb_ch_obj_base_sch.szs"), 0, 0, 0, 0);
    sprintf(sch, "gb_ch_obj_tr_sch%s.szs", fn_802D9C1C());
    gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', sch), 0, 0, 0x7000, 0);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "cu_cl_obj_base_scl.szs"), 0, 0, 0, 0, false);
    if (fn_802DEBA0() == true) {
        gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(
            gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "ending_sch.szs"), 0, 1, 0, 0);
    } else {
        gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(
            gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "enemy_sch.szs"), 0, 1, 0, 0);
    }
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "cu_cl_obj_base_scl.szs"), 0, 1, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(
        gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "gals2_sch.szs"), 0, 2, 0, 0);
    gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(
        gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "player_sch.szs"), 0, 2, 0x4000, 0);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "cu_cl_obj_base_scl.szs"), 0, 2, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(
        gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "gals_sch.szs"), 0, 3, 0, 0);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "cu_cl_obj_base_scl.szs"), 0, 3, 0, 0, false);
    // Slots 4-11 one call each: the target has eight calls (a loop is not unrolled).
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 4, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 5, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 6, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 7, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 8, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 9, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 10, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->loadSpritePalette_802F93F4(
        gGameRoot_8053AAF8->field_0xa4->getResource('SCL ', "gb_cl_obj_base_scl.szs"), 0, 11, 0, 0, false);
    gGameRoot2_8053AB10->field_0x20->mDrawSprites_0x2364 = 1;
}

// The tile map, gGameRoot2_8053AB10->0x20, through an inlined accessor (no out-of-line copy is
// left): the original loads it before the resource lookup that is its call's first argument,
// as MWCC orders an inlined call with the other calls (RULES_CARD "inlined getter"); written
// out, the load comes after the lookup (loadScreenTiles_802D8D50 92.7 -> 87.7).
static inline TileMap_804AA858* getTileMap() {
    return gGameRoot2_8053AB10->field_0x20;
}

// A tile of the tile map through an inlined accessor that returns it as an int: in fn_802D4CCC
// every u16 local taken from it is clrlwi'd once, right after the call, and then compared as is
// (0x802D532C, 0x802D58E0), where a u16 assigned straight from getTile_802F9908 is extended at
// each use instead.
static inline s32 getTile(s32 layer, s32 cell) {
    return getTileMap()->getTile_802F9908(layer, cell);
}

// FIXME: 99.75 %, regalloc-only; behaviour clean.
// Structurally close: the target builds the resource type with 'M   ' in a
// register (lis/addi 0x4D202020, add, then subi 0x20 for the last ' '); ours folds the
// constant (addis/addi 0x2000) and adds it first; the inlined fn_802DEBA0 reloads the view
// in the target (as fn_802DEBA0); the int-to-float temporaries of mScreenX_0x14 / mScreenY_0x18
// take each other's stack slots; regalloc follows.
// Loads the current screen's tile grids: layers 0/1 from the screen's two "mmm" files
// (resource type 'M' plus the stage name), then, unless fn_802DEBA0(), layers 8-14 and
// 16-22 from the per-layer files of fn_802D8228 / fn_802D8128, and sets the visible box.
void GameView_804A9950::loadScreenTiles_802D8D50(bool reload) {
    char name1[0x20];
    char name2[0x20];
    getGameView_802D6A9C()->field_0x5c = 0;
    const char* stage = "001";
    s32 screen = 0;
    s32 col = mScreenX_0x14;
    if (col >= 0 && col < 10) {
        s32 row = mScreenY_0x18;
        if (row >= 0 && row < 10) {
            stage = fn_802D9C7C(mStage_0x4, mLevel_0x8);
            screen = field_0x60[row][col];
            if (screen == 0xFF) {
                screen = 0;
            }
        }
    }
    // Resource type: 'M' plus the three stage characters (each minus ' ') added into the
    // low bytes; written as a running sum because the target does not fold the constant.
    unsigned int type = 'M   ';
    type += ((stage[0] - ' ') << 16) + ((stage[1] - ' ') << 8) + (stage[2] - ' ');
    sprintf(name1, "d_map%s_%d%d_mmm_1_0.szs", stage, screen / 10, screen % 10);
    sprintf(name2, "d_map%s_%d%d_mmm_2_0.szs", stage, screen / 10, screen % 10);
    if (reload) {
        gGameRoot2_8053AB10->field_0x20->fn_802F6BBC(0, 4);
        gGameRoot2_8053AB10->field_0x20->fn_802F6BBC(1, 5);
    }
    getTileMap()->fn_802F99DC(lbl_80529DEC.mBossArchive_0x10->getResource(type, name1), 0, 0, 0, 0);
    getTileMap()->fn_802F99DC(lbl_80529DEC.mBossArchive_0x10->getResource(type, name2), 0, 1, 0, 0);
    gGameRoot2_8053AB10->field_0x20->mLayerVisible_0x235c[0] = 1;
    gGameRoot2_8053AB10->field_0x20->mLayerVisible_0x235c[1] = 1;
    fn_802D4CCC(0);
    if (!fn_802DEBA0()) {
        for (s32 i = 0; i < 7; i++) {
            const char* tiles1 = fn_802D8228(i + 8);
            const char* tiles2 = fn_802D8128(i + 8);
            if (tiles1 != NULL) {
                getTileMap()->fn_802F99DC(lbl_80529DEC.mBossArchive_0x10->getResource(type, tiles1), 0, i + 8, 0, 0);
                getTileMap()->fn_802F99DC(lbl_80529DEC.mBossArchive_0x10->getResource(type, tiles2), 0, i + 0x10, 0, 0);
                fn_802D4CCC(i + 8);
            }
        }
    }
    f32 y = 384.0f * mScreenY_0x18;
    f32 x = 512.0f * mScreenX_0x14;
    mVisibleBox.set(x, y, 512.0f + x, 384.0f + y);
    s32 w = 0.125f * mVisibleBox.getWidth();
    s32 h = 0.125f * mVisibleBox.getHeight();
    TileMap_804AA858* map = getTileMap();
    map->mHeightGridCellsX_0x2380 = w;
    map->mHeightGridCellsY_0x2384 = h;
}

// FIXME: 99.27 %, different + reloc-name; behaviour clean.
// Structurally close: the target converts the record's cell bytes with a
// clrlwi 16 first (as if u16; a u16 local folds it); minor regalloc differences follow.
// Spawns the current screen's actors from its "d_enemy_map" table (11-byte records: tag,
// layer, cell x, cell y, parameter; the switch tags of lbl_8046E178 first, then the rest),
// then the screen's helper actors, its dropped items and keys; with reset, the per-stage
// actor lists are cleared too.
void GameView_804A9950::spawnScreenActors_802D8328(bool reset, bool flag) {
    s32 serials[1024];
    char name[0x20];
    field_0x131f6 = flag;
    s32 index = 0;
    if (mScreenX_0x14 >= 0 && mScreenX_0x14 < 10 && mScreenY_0x18 >= 0 && mScreenY_0x18 < 10) {
        getGameView_802D6A9C()->field_0x131dc = 0;
        const char* stage = fn_802D9C7C(mStage_0x4, mLevel_0x8);
        s32 screen = field_0x60[mScreenY_0x18][mScreenX_0x14];
        if (screen == 0xFF) {
            screen = 0;
        }
        // Resource type 'B' plus the stage characters, as in loadScreenTiles_802D8D50.
        u32 type = 'B   ';
        sprintf(name, "d_enemy_map%s_%d%d.bin", stage, screen / 10, screen % 10);
        type += ((stage[0] - ' ') << 16) + ((stage[1] - ' ') << 8) + (stage[2] - ' ');
        const u8* table = (const u8*)getBossArchiveResource_804032E8(type, name);
        s32 count = 0;
        fn_801E9AFC()->fn_801EA384(reset);
        fn_80204638()->fn_80204ABC(reset);
        fn_80212AC0()->mCount = 0;
        fn_8021F064()->fn_8021F27C();
        fn_801DAC6C()->fn_801DAF4C();
        getShadowLinkFight_801C0D70()->fn_801C151C();
        fn_8020D58C()->fn_8020D690();
        getZoraEscortGoalList_801283E8()->fn_801283BC();
        fn_8012F554()->fn_8012F494();
        fn_8012FF9C()->fn_801300D8();
        if (reset) {
            getEscortActorList_80131F0C()->fn_80131EF8();
            lbl_8053AC30 = 0;
        }
        for (s32 pass = 0; pass < 2; pass++) {
            s32 offset = 0;
            for (;;) {
                const u8* record = table + offset;
                u32 id = (record[0] << 24) | (record[1] << 16) | (record[2] << 8) | record[3];
                if (id == '    ') {
                    break;
                }
                u8 layerFlag = record[4];
                u8 cellX = record[5];
                u8 cellY = record[6];
                u32 param = (record[7] << 24) | (record[8] << 16) | (record[9] << 8) | record[10];
                offset += 11;
                bool isSwitch = false;
                for (int k = 0; k < 6; k++) {
                    if (id == lbl_8046E178[k]) {
                        isSwitch = true;
                        break;
                    }
                }
                if ((isSwitch && pass == 0) || (!isSwitch && pass != 0)) {
                    f32 x;
                    f32 y;
                    s32 layer;
                    if (layerFlag == 0) {
                        x = mVisibleBox.i.x;
                        layer = 0;
                        y = mVisibleBox.i.y;
                    } else {
                        y = 0.0f;
                        layer = layerFlag + 7;
                        x = y;
                    }
                    if (!getGameView_802D6A9C()->fn_802D76A8(index)) {
                        JGeometry::TVec3f pos(8.0f * cellX + x, 8.0f * cellY + y, 0.0f);
                        serials[count] = getActorManager_801F856C()->spawnActor_801F9484(id, layer, &pos, param, index, -1);
                        count++;
                    } else {
                        fn_802D766C(getActorManager_801F856C()->getEnemyParam_801F620C(id, 'dstr') != 0, layer);
                    }
                    index++;
                }
            }
        }
        for (int i = 0; i < count; i++) {
            s32 serial = serials[i];
            if (serial >= 0) {
                ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (actor != NULL) {
                    actor->vfunc_0x10();
                }
            }
        }
        cls_801E9AFC* sprites = fn_801E9AFC();
        sprites->field_0x0[sprites->field_0xf0].fn_801EA594();
        if (gGameRoot_8053AAF8->field_0x7f != 0 && !fn_802DEBA0()) {
            s32 stage = lbl_80529DEC.mStage_0x118;
            if (!((stage == 0 && lbl_80529DEC.mLevel_0x11c == 1) ||
                  (stage == 0 && lbl_80529DEC.mLevel_0x11c == 3) ||
                  (stage == 1 && lbl_80529DEC.mLevel_0x11c == 3) ||
                  (stage == 2 && lbl_80529DEC.mLevel_0x11c == 3) ||
                  (stage == 3 && lbl_80529DEC.mLevel_0x11c == 3) ||
                  (stage == 4 && lbl_80529DEC.mLevel_0x11c == 3) ||
                  (stage == 5 && lbl_80529DEC.mLevel_0x11c == 1) ||
                  (stage == 5 && lbl_80529DEC.mLevel_0x11c == 3) ||
                  (stage == 6 && lbl_80529DEC.mLevel_0x11c == 1) ||
                  (stage == 6 && lbl_80529DEC.mLevel_0x11c == 3) ||
                  (stage == 7 && lbl_80529DEC.mLevel_0x11c == 0) ||
                  (stage == 7 && lbl_80529DEC.mLevel_0x11c == 2) ||
                  (stage == 7 && lbl_80529DEC.mLevel_0x11c == 3)))
            {
                JGeometry::TVec3f pos(100.0f + mVisibleBox.i.x, 100.0f + mVisibleBox.i.y, 0.0f);
                getActorManager_801F856C()->spawnActor_801F9484('TINK', 0, &pos, 0, -1, -1);
            }
        }
    }
    JGeometry::TVec3f leafPos(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
    getActorManager_801F856C()->spawnActor_801F9484('LFGN', 0, &leafPos, 0, -1, -1);
    JGeometry::TVec3f potPos(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
    getActorManager_801F856C()->spawnActor_801F9484('TBGN', 0, &potPos, index, -1, -1);
    if (gGameRoot_8053AAF8->field_0x7f == 1 && !fn_802DE814()) {
        JGeometry::TVec3f swordPos(mVisibleBox.i.x, mVisibleBox.i.y, 0.0f);
        getActorManager_801F856C()->spawnActor_801F9484('SWDL', 0, &swordPos, 0, -1, -1);
    }
    for (int i = 0; i < 8; i++) {
        u32 value = field_0x130c8[i];
        s32 col = (value >> 16) & 0xFF;
        s32 row = (value >> 8) & 0xFF;
        if (col == mScreenX_0x14 && row == mScreenY_0x18) {
            u32 key = field_0x13068[i];
            JGeometry::TVec3f itemPos(field_0x13088[i].x, field_0x13088[i].y, 0.0f);
            getActorManager_801F856C()->spawnActor_801F9484('LSTI', value & 0xFF, &itemPos,
                                                            key | 0x80 | ((value >> 24) << 17), -1, -1);
        }
    }
    for (int i = 0; i < 8; i++) {
        u32 value = field_0x13128[i];
        s32 col = (value >> 16) & 0xFF;
        s32 row = (value >> 8) & 0xFF;
        if (col == mScreenX_0x14 && row == mScreenY_0x18) {
            JGeometry::TVec3f keyPos(field_0x130e8[i].x, field_0x130e8[i].y, 0.0f);
            s32 serial = getActorManager_801F856C()->spawnActor_801F9484('KEY0', value & 0xFF, &keyPos,
                                                                         ((value >> 24) & 0x3F) | 0x980, -1, -1);
            SmallKey_804A8CD8* smallKey =
                (SmallKey_804A8CD8*)getActorManager_801F856C()->findActorBySerial_801F666C(serial);
            smallKey->field_0x230.x = field_0x13148[i].x;
            smallKey->field_0x230.y = field_0x13148[i].y;
            smallKey->field_0x238 = field_0x13188[i];
            smallKey->field_0x23c = value >> 30;
        }
    }
    getActorManager_801F856C()->setAllDefeated_801F6204(0);
    field_0xec = 50;
}

const char* GameView_804A9950::fn_802D8228(s32 layer) {
    s32 col = mScreenX_0x14;
    if (col >= 0 && col < 10) {
        s32 row = mScreenY_0x18;
        if (row >= 0 && row < 10) {
            const char* name = fn_802D9C7C(mStage_0x4, mLevel_0x8);
            s32 screen = field_0x60[row][col];
            if (screen == 0xFF) {
                screen = 0;
            }
            sprintf(field_0x131fa, "d_map%s_%d%d_mmm_1_%d.szs", name, screen / 10, screen % 10, layer - 7);
            return field_0x131fa;
        }
    }
    return NULL;
}

const char* GameView_804A9950::fn_802D8128(s32 layer) {
    s32 col = mScreenX_0x14;
    if (col >= 0 && col < 10) {
        s32 row = mScreenY_0x18;
        if (row >= 0 && row < 10) {
            const char* name = fn_802D9C7C(mStage_0x4, mLevel_0x8);
            s32 screen = field_0x60[row][col];
            if (screen == 0xFF) {
                screen = 0;
            }
            sprintf(field_0x1321a, "d_map%s_%d%d_mmm_2_%d.szs", name, screen / 10, screen % 10, layer - 7);
            return field_0x1321a;
        }
    }
    return NULL;
}

// `^ -1` (not ~): the target clears with xor+and, not andc (as fn_802D78B4).
void GameView_804A9950::setSwitchBit_802D8050(s32 bit, bool set, u8 value) {
    if (set) {
        getGameView_802D6A9C()->field_0x178[mScreenY_0x18][mScreenX_0x14] |= 1 << bit;
        if (getGameView_802D6A9C()->field_0x308[bit] < 0xFF) {
            getGameView_802D6A9C()->field_0x308[bit]++;
        }
        getGameView_802D6A9C()->field_0x328[bit] = value;
    } else {
        getGameView_802D6A9C()->field_0x178[mScreenY_0x18][mScreenX_0x14] &= (1 << bit) ^ -1;
        getGameView_802D6A9C()->field_0x328[bit] = 0xFF;
    }
}

bool GameView_804A9950::isScreenFlagSet_802D800C(s32 bit) {
    return ((1 << bit) & getGameView_802D6A9C()->field_0x178[mScreenY_0x18][mScreenX_0x14]) != 0;
}

// `^ -1` (not ~): the target clears with xor+and, not andc (as fn_802D78B4).
void GameView_804A9950::fn_802D7F84(s32 bit, bool set) {
    if (set) {
        getGameView_802D6A9C()->field_0x348[mStage_0x4][mLevel_0x8] |= 1 << bit;
    } else {
        getGameView_802D6A9C()->field_0x348[mStage_0x4][mLevel_0x8] &= (1 << bit) ^ -1;
    }
}

bool GameView_804A9950::fn_802D7F40(s32 bit) {
    if (((1 << bit) & getGameView_802D6A9C()->field_0x348[mStage_0x4][mLevel_0x8]) != 0) {
        return true;
    }
    return false;
}

// `^ 0xFFFFFFFF` rather than `~`: ~(1 << bit) sign-extends the complement into the u64 (nor, srawi)
// where the target zero-extends it (xor with 0xFFFFFFFF).
void GameView_804A9950::fn_802D7EB0(u8 index, s32 bit, bool set) {
    if (set) {
        getGameView_802D6A9C()->field_0x3c8[index][0][0] |= 1 << bit;
    } else {
        getGameView_802D6A9C()->field_0x3c8[index][0][0] &= (1 << bit) ^ 0xFFFFFFFF;
    }
}

// `(1 << bit) & mask` in this operand order: the mask-first order compiles differently.
bool GameView_804A9950::fn_802D7E5C(u8 index, s32 bit) {
    return (1 << bit) & getGameView_802D6A9C()->field_0x3c8[index][0][0];
}

void GameView_804A9950::fn_802D7E34(s32 index) {
    GameView_804A9950* view = getGameView_802D6A9C();
    if (view->field_0x308[index] < 0xFF) {
        view->field_0x308[index]++;
    }
}

s32 GameView_804A9950::fn_802D7E1C(s32 index) {
    return getGameView_802D6A9C()->field_0x328[index];
}

s32 GameView_804A9950::fn_802D7E04(s32 index) {
    return getGameView_802D6A9C()->field_0x308[index];
}

void GameView_804A9950::setScreenMaskBit_802D7D00(s32 layer, s32 bit, bool set) {
    s32 slot = layer < 8 ? 0 : layer - 7;
    if (set) {
        getGameView_802D6A9C()->field_0x1048[mScreenY_0x18][mScreenX_0x14][slot] |= 1ULL << bit;
    } else {
        getGameView_802D6A9C()->field_0x1048[mScreenY_0x18][mScreenX_0x14][slot] &= (1ULL << bit) ^ -1;
    }
}

void GameView_804A9950::fn_802D7BE8(s32 layer, s32 slot, u32 value) {
    s32 idx = layer < 8 ? 0 : layer - 7;
    getGameView_802D6A9C()->field_0x1048[mScreenY_0x18][mScreenX_0x14][idx] &= (0xFULL << (60 - slot * 4)) ^ -1;
    getGameView_802D6A9C()->field_0x1048[mScreenY_0x18][mScreenX_0x14][idx] |= (u64)value << (60 - slot * 4);
}

s32 GameView_804A9950::fn_802D7B34(s32 layer, s32 slot) {
    if (layer < 8) {
        layer = 0;
    } else {
        layer = layer - 7;
    }
    return (getGameView_802D6A9C()->field_0x1048[mScreenY_0x18][mScreenX_0x14][layer] & (0xFULL << (60 - slot * 4))) >> (60 - slot * 4);
}

// The screen's 64-bit mask for the layer (fn_802D4768-fn_802D4ADC inline it).
u64 GameView_804A9950::getScreenLayerMask_802D7AC4(s32 layer) {
    if (layer < 8) {
        return getGameView_802D6A9C()->field_0x1048[mScreenY_0x18][mScreenX_0x14][0];
    }
    return getGameView_802D6A9C()->field_0x1048[mScreenY_0x18][mScreenX_0x14][layer - 7];
}

void GameView_804A9950::fn_802D79E8(s32 index, f32 a, f32 b, bool flag) {
    if (field_0xf0[index].x < b) {
        field_0xf0[index].x = b;
    }
    if (field_0xf0[index].y < a) {
        field_0xf0[index].y = a;
    }
    if (!flag) {
        b = 0.75f * b;
        a = 0.75f * a;
        for (int i = 0; i < 16; i++) {
            if (field_0xf0[i].x < b) {
                field_0xf0[i].x = b;
            }
            if (field_0xf0[i].y < a) {
                field_0xf0[i].y = a;
            }
        }
    }
}

void GameView_804A9950::fn_802D79A4(s32 index, f32 a, f32 b, f32 c) {
    if (field_0x1327c[index] == 0 && field_0x1324c[index] == 0.0f) {
        field_0x1324c[index] = a;
        field_0x1325c[index] = b;
        field_0x1326c[index] = c;
        field_0x1327c[index] = 1;
    }
}

void GameView_804A9950::fn_802D7970(s32 value) {
    getGameView_802D6A9C()->field_0x34 = value;
    if (value < 0x11) {
        getGameView_802D6A9C()->field_0x1328c = 0;
    }
}

s32 GameView_804A9950::fn_802D7948() {
    GameView_804A9950* view = getGameView_802D6A9C();
    if (view->field_0x5c == 0) {
        return view->field_0x58;
    }
    return view->field_0x5c - 1;
}

void GameView_804A9950::fn_802D7934(s32 value) {
    getGameView_802D6A9C()->field_0x5c = value;
}

void GameView_804A9950::fn_802D7920(u8 value) {
    getGameView_802D6A9C()->field_0x170 = value;
}

void GameView_804A9950::fn_802D790C(u8 value) {
    getGameView_802D6A9C()->field_0x171 = value;
}

// `^ -1` (not ~): the target clears with xor+and, not andc.
void GameView_804A9950::fn_802D78B4(s32 bit, bool set) {
    if (set) {
        getGameView_802D6A9C()->field_0x174 |= 1 << bit;
    } else {
        getGameView_802D6A9C()->field_0x174 &= (1 << bit) ^ -1;
    }
}

bool GameView_804A9950::fn_802D7888(s32 bit) {
    return ((1 << bit) & getGameView_802D6A9C()->field_0x174) != 0;
}

void GameView_804A9950::fn_802D7870(u16 value) {
    getGameView_802D6A9C()->field_0x131dc = value;
}

void GameView_804A9950::fn_802D7844(u8 value, s32 index) {
    if (index >= 0 && index < 4) {
        getGameView_802D6A9C()->field_0x131d8[index] = value;
    }
}

void GameView_804A9950::fn_802D782C(u8 value) {
    getGameView_802D6A9C()->field_0x131de = value;
}

bool GameView_804A9950::testLayerFlags_802D7804(s32 index, u16 bits) {
    return field_0x131b8[index] & bits;
}

void GameView_804A9950::fn_802D77E4(s32 index, u16 value) {
    getGameView_802D6A9C()->field_0x131b8[index] = value;
}

void GameView_804A9950::fn_802D77BC(s32 index, u16 bits) {
    getGameView_802D6A9C()->field_0x131b8[index] |= bits;
}

// `bits ^ 0xFF` (not ~bits): the target clears with xori+and, not andc.
void GameView_804A9950::fn_802D7790(s32 index, u16 bits) {
    getGameView_802D6A9C()->field_0x131b8[index] &= bits ^ 0xFF;
}

void GameView_804A9950::fn_802D7704(s32 bit, bool count, s32 layer) {
    field_0x3548[mScreenY_0x18][mScreenX_0x14][bit / 32] |= 1 << (bit % 32);
    if (count) {
        field_0x6748[layer < 8 ? 0 : layer - 7]++;
    }
}

bool GameView_804A9950::fn_802D76A8(s32 bit) {
    return field_0x3548[mScreenY_0x18][mScreenX_0x14][bit / 32] & (1 << (bit % 32));
}

void GameView_804A9950::fn_802D766C(bool flag, s32 layer) {
    s32 slot = layer < 8 ? 0 : layer - 7;
    if (flag) {
        field_0x6748[slot]++;
    }
}

void GameView_804A9950::fn_802D7618(s32 bit) {
    field_0x6768[mScreenY_0x18][mScreenX_0x14][bit / 32] |= 1 << (bit % 32);
}

bool GameView_804A9950::fn_802D75BC(s32 bit) {
    return field_0x6768[mScreenY_0x18][mScreenX_0x14][bit / 32] & (1 << (bit % 32));
}

void GameView_804A9950::fn_802D7584(s32 index, u8 value) {
    if (index >= 0 && index < 0x100) {
        field_0x9968[mScreenY_0x18][mScreenX_0x14][index] = value;
    }
}

u8 GameView_804A9950::fn_802D7544(s32 index) {
    if (index >= 0 && index < 0x100) {
        return field_0x9968[mScreenY_0x18][mScreenX_0x14][index];
    }
    return 0;
}

void GameView_804A9950::fn_802D752C(u8 value) {
    getGameView_802D6A9C()->field_0x131ef = value;
}

void GameView_804A9950::fn_802D7440(u8 flag) {
    if (flag == 1) {
        u8 enabled;
        if (gGameRoot_8053AAF8->field_0x7f != 0) {
            enabled = lbl_8050EC80.getCurrentFile().field_0x5c[0];
        } else {
            enabled = lbl_8050EC80.getCurrentFile().field_0x5c[1];
        }
        if (enabled != 1) {
            getGameView_802D6A9C()->field_0x131f0 = 0;
        } else if (gGameRoot_8053AAF8->field_0x7f != 0) {
            if (gGameRoot_8053AAF8->field_0x7e == 1) {
                getGameView_802D6A9C()->field_0x131f0 = 1;
            } else {
                getGameView_802D6A9C()->field_0x131f0 = 0;
            }
        } else {
            getGameView_802D6A9C()->field_0x131f0 = 1;
        }
    } else {
        getGameView_802D6A9C()->field_0x131f0 = 0;
    }
}

void GameView_804A9950::fn_802D73CC(s32 bit, bool set) {
    // word before shift: the declaration order decides the registers; `^ -1` because the target
    // clears with xor+and, not andc.
    s32 word = bit / 32;
    s32 shift = bit % 32;
    if (set) {
        field_0x12f68[word] |= 1 << shift;
    } else {
        field_0x12f68[word] &= (1 << shift) ^ -1;
    }
}

bool GameView_804A9950::fn_802D7384(s32 bit) {
    return field_0x12f68[bit / 32] & (1 << (bit % 32));
}

void GameView_804A9950::fn_802D7310(s32 bit, bool set) {
    // word before shift: the declaration order decides the registers; `^ -1` because the target
    // clears with xor+and, not andc.
    s32 word = bit / 32;
    s32 shift = bit % 32;
    if (set) {
        field_0x12fe8[word] |= 1 << shift;
    } else {
        field_0x12fe8[word] &= (1 << shift) ^ -1;
    }
}

bool GameView_804A9950::fn_802D72BC(s32 bit) {
    return ((1 << (bit % 32)) & getGameView_802D6A9C()->field_0x12fe8[bit / 32]) != 0;
}

void GameView_804A9950::fn_802D6F38(u32 key, JGeometry::TVec2f pos, s32 value, bool add) {
    int i = 0;
    if (add == true) {
        while (true) {
            if (field_0x130c8[i] == -1) {
                break;
            }
            i++;
            if (i >= 8) {
                // The list is full: drop the oldest entry.
                for (int j = 0; j < 7; j++) {
                    field_0x13068[j] = field_0x13068[j + 1];
                    field_0x13088[j] = field_0x13088[j + 1];
                    field_0x130c8[j] = field_0x130c8[j + 1];
                }
                i = 7;
                break;
            }
        }
        field_0x13068[i] = key;
        field_0x13088[i] = pos;
        field_0x130c8[i] = value;
    } else {
        for (int i = 0; i < 8; i++) {
            if ((field_0x13068[i] & ~0xF80) == (key & ~0xF80) &&
                epsilonEquals(field_0x13088[i], pos, JGeometry::TUtilf::epsilon()) && field_0x130c8[i] == value) {
                for (int j = i; j < 7; j++) {
                    field_0x13068[j] = field_0x13068[j + 1];
                    field_0x13088[j] = field_0x13088[j + 1];
                    field_0x130c8[j] = field_0x130c8[j + 1];
                }
                field_0x13068[7] = 0;
                field_0x13088[7].set(0.0f, 0.0f);
                field_0x130c8[7] = -1;
                return;
            }
        }
    }
}

// FIXME: 88.02 %, missing/extra; behaviour drift.
// Two instructions short: the target loads b.x once before the first loop
// and reloads mView (lwz 0xc) for the id test after the epsilon compare; ours keeps both
// in the loop body / one register. Registers differ throughout.
bool GameView_804A9950::fn_802D6D70(JGeometry::TVec2f a, JGeometry::TVec2f b, s32 value, u32 id) {
    bool found = false;
    for (int i = 0; i < 8; i++) {
        if (epsilonEquals(getGameView_802D6A9C()->field_0x13148[i], b, JGeometry::TUtilf::epsilon()) &&
            id == getGameView_802D6A9C()->field_0x13188[i]) {
            found = true;
            break;
        }
    }
    if (!found) {
        for (int i = 0; i < 8; i++) {
            if (getGameView_802D6A9C()->field_0x13128[i] == -1) {
                getGameView_802D6A9C()->field_0x130e8[i] = a;
                getGameView_802D6A9C()->field_0x13148[i] = b;
                getGameView_802D6A9C()->field_0x13128[i] = value;
                getGameView_802D6A9C()->field_0x13188[i] = id;
                break;
            }
        }
    }
    return found;
}

// FIXME: 99.09 %, regalloc-only; behaviour clean.
// Regalloc only: the loop's i * 4 / i * 8 counters and the match flag take other
// registers.
void GameView_804A9950::fn_802D6C10(JGeometry::TVec2f pos, u32 id) {
    for (int i = 0; i < 8; i++) {
        if (id == getGameView_802D6A9C()->field_0x13188[i] &&
            epsilonEquals(getGameView_802D6A9C()->field_0x13148[i], pos, JGeometry::TUtilf::epsilon())) {
            getGameView_802D6A9C()->field_0x130e8[i].set(0.0f, 0.0f);
            getGameView_802D6A9C()->field_0x13128[i] = -1;
            getGameView_802D6A9C()->field_0x13148[i].set(0.0f, 0.0f);
            getGameView_802D6A9C()->field_0x13188[i] = -1;
            return;
        }
    }
}

void GameView_804A9950::fn_802D6BF8(u8 value) {
    getGameView_802D6A9C()->field_0x131f2 = value;
}

void GameView_804A9950::fn_802D6BE0(u8 value) {
    getGameView_802D6A9C()->field_0x131f3 = value;
}

void GameView_804A9950::fn_802D6BC8(u8 value) {
    getGameView_802D6A9C()->field_0x131f4 = value;
}

// `^ -1` (not ~): the target clears with xor+and, not andc (as fn_802D78B4).
void GameView_804A9950::fn_802D6B24(s32 bit, bool set) {
    // word before shift: the declaration order decides the registers (as fn_802D7310).
    s32 word = bit / 32;
    s32 shift = bit % 32;
    if (set) {
        field_0xfd68[mScreenY_0x18][mScreenX_0x14][word] |= 1 << shift;
    } else {
        field_0xfd68[mScreenY_0x18][mScreenX_0x14][word] &= (1 << shift) ^ -1;
    }
}

bool GameView_804A9950::fn_802D6AC4(s32 bit) {
    return field_0xfd68[mScreenY_0x18][mScreenX_0x14][bit / 32] & (1 << (bit % 32));
}

void GameView_804A9950::fn_802D6AAC(u8 value) {
    getGameView_802D6A9C()->field_0x131f9 = value;
}

GameView_804A9950* getGameView_802D6A9C(void) {
    GameView_804A9950* view = gGameRoot_8053AAF8->field_0x4->mView;
    return view;
}

// Scans a layer's tile grid (0x800 cells): records the cells of the screen's switchable
// tiles in field_0x2948 and, where the screen's mask (getScreenLayerMask_802D7AC4) has their bit set,
// rewrites them to their other state; layer 8 and up also handle the two-cell and
// multi-cell pieces. Layers below 8 then copy the "bg_tenso_sch.bin" tiles.
// FIXME: 97.20 %, missing/extra; behaviour near.
void GameView_804A9950::fn_802D4CCC(s32 layer) {
    u64 mask = getGameView_802D6A9C()->getScreenLayerMask_802D7AC4(layer);
    field_0x131b8[layer] = 0;
    field_0x131df[layer] = 0;
    s32 n = 0;
    u64 bit = 1;
    s32 i = 0;
    if (layer < 8) {
        for (s32 cell = 0; cell < 0x800; cell++) {
            u16 tile = getTile(layer, cell);
            if (tile == 0x17 || tile == 0x16) {
                u16 kind = fn_802DED40(layer + 1, n);
                getGameView_802D6A9C()->field_0x2948[0][0x3c - n * 4] = cell;
                if (kind == 0) {
                    u16 under = getTile(layer + 1, cell);
                    switch (under) {
                    case 0x28:
                    case 0x29:
                    case 0x2a:
                    case 0x2b:
                    case 0x2c:
                    case 0x2d:
                    case 0x2e:
                    case 0x2f:
                        fn_802DEC40(layer, n, under - 0x26);
                        n++;
                        break;
                    case 0xb0:
                    case 0xb1:
                    case 0xb2:
                    case 0xb3:
                    case 0x100f:
                        fn_802DEC40(layer, n, under - 0xa6);
                        n++;
                        break;
                    case 0:
                        fn_802DEC40(layer, n, 1);
                        n++;
                        break;
                    }
                } else {
                    gBgRewrite_8053AC98->writeTilePair_8029EC84(cell, layer, 1, lbl_8046E190[kind][0], lbl_8046E190[kind][1]);
                    n++;
                }
            } else if (tile == 0x30 || tile == 0x10 || tile == 0xaa || tile == 0x68 || tile == 0x19c ||
                       tile == 0x19d || (tile >= 0x22 && tile <= 0x25) || tile == 0x80 || tile == 0x81 ||
                       tile == 0xe5 || tile == 0x9b || tile == 0xfa || tile == 0x3eb || tile == 0xdc ||
                       tile == 0xdd) {
                getGameView_802D6A9C()->field_0x2948[0][i] = cell;
                if (tile == 0xfa) {
                    getGameView_802D6A9C()->field_0x2948[0][i] = cell;
                }
                if ((mask & bit) != 0) {
                    switch (tile) {
                    case 0x30:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x10);
                        break;
                    case 0xaa:
                        gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0xbc, 0xbd);
                        break;
                    case 0x68:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x12);
                        break;
                    case 0x19c:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x19e);
                        break;
                    case 0x19d:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x19f);
                        break;
                    case 0x80:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x9e);
                        break;
                    case 0x81:
                    case 0xe5:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x9d);
                        break;
                    case 0x9b: {
                        s32 up = cell - 0x10;
                        if ((cell & 0x100) != (up & 0x100)) {
                            up = cell - 0x110;
                        }
                        gBgRewrite_8053AC98->fn_8029DF80(up, layer, 0x6e, 0x6f, 0x7e, 0x7f);
                        break;
                    }
                    case 0xfa:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x5a);
                        break;
                    case 0xdc:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x9e);
                        break;
                    case 0xdd:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x20);
                        break;
                    case 0x3eb:
                        gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x3e0);
                        break;
                    }
                }
                bit <<= 1;
                i++;
            } else if (lbl_8046CB88[tile] == 2 || lbl_8046CB88[tile] == 0x3b) {
                field_0x131df[layer] = 1;
            }
        }
        gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
            gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "bg_tenso_sch.bin"), 0x180, 0, 0x40, 0xc0);
        if (getGameView_802D6A9C()->field_0x171 == 0) {
            gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
                gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "bg_tenso_sch.bin"), 0x2c0, 0, 0x5c0, 0x40);
            gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
                gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SCH ', "bg_tenso_sch.bin"), 0x300, 0, 0x7c0, 0x40);
        }
    } else {
        s32 slot = layer - 7;
        for (s32 cell = 0; cell < 0x800; cell++) {
            u16 tile = getTile(layer, cell);
            if (tile == 0x17 || tile == 0x16) {
                u16 kind = fn_802DED40(layer, n);
                getGameView_802D6A9C()->field_0x2948[slot][0x3c - n * 4] = cell;
                if (kind == 0) {
                    u16 under = getTile(layer + 8, cell);
                    switch (under) {
                    case 0x28:
                    case 0x29:
                    case 0x2a:
                    case 0x2b:
                    case 0x2c:
                    case 0x2d:
                    case 0x2e:
                    case 0x2f:
                        fn_802DEC40(layer, n, under - 0x26);
                        n++;
                        break;
                    case 0xb0:
                    case 0xb1:
                    case 0xb2:
                    case 0xb3:
                    case 0x100f:
                        fn_802DEC40(layer, n, under - 0xa6);
                        n++;
                        break;
                    case 0:
                        fn_802DEC40(layer, n, 1);
                        n++;
                        break;
                    }
                } else {
                    gBgRewrite_8053AC98->writeTilePair_8029EC84(cell, layer, 8, lbl_8046E190[kind][0], lbl_8046E190[kind][1]);
                    n++;
                }
            } else if (tile == 0x26 || tile == 0x27 || tile == 0x36 || tile == 0x37) {
                getGameView_802D6A9C()->field_0x2948[slot][i] = cell;
                s32 other;
                if (tile == 0x26) {
                    s32 up = cell - 0x10;
                    if ((cell & 0x100) != (up & 0x100)) {
                        other = cell - 0x110;
                    } else {
                        other = up;
                    }
                } else if (tile == 0x27) {
                    s32 down = cell + 0x10;
                    if ((cell & 0x100) != (down & 0x100)) {
                        other = cell + 0x110;
                    } else {
                        other = down;
                    }
                } else if (tile == 0x36) {
                    if ((cell & 0xF) == 0) {
                        other = cell - 0xF1;
                    } else {
                        other = cell - 1;
                    }
                } else {
                    s32 right = cell + 1;
                    if ((right & 0xF) == 0) {
                        other = cell + 0xF1;
                    } else {
                        other = right;
                    }
                }
                getGameView_802D6A9C()->field_0x2948[slot][i + 1] = other;
                if ((mask & bit) != 0) {
                    gGameRoot2_8053AB10->field_0x20->setTile_802F9974(
                        layer, cell, getTile(layer, other));
                    gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, other, 0x20);
                }
                bit <<= 2;
                i += 2;
            } else if ((tile >= 0x12 && tile <= 0x15) || (tile >= 0x50 && tile <= 0x52) ||
                       (tile >= 0x21 && tile <= 0x25) || tile == 0x30 || tile == 0x10 || tile == 0xaa ||
                       (tile >= 0x40 && tile <= 0x44) || (tile >= 0x45 && tile <= 0x49) || tile == 0x4e ||
                       tile == 0x4f || tile == 0x99 || tile == 0x9a || tile == 0x76 || tile == 0x3a ||
                       tile == 0xbf || tile == 0xac || tile == 0x3ec || tile == 0xb8 || tile == 0x80 ||
                       tile == 0x81 || tile == 0xdc || tile == 0xdd || tile == 0x1 || tile == 0x2 ||
                       (tile >= 0xea && tile <= 0xec) || tile == 0x2e0 || tile == 0x2f0 || tile == 0x2e2 ||
                       tile == 0x2e3 || tile == 0x300 || tile == 0x348 || tile == 0x358 || tile == 0x34a ||
                       tile == 0x34b || tile == 0x302 || tile == 0x303 || tile == 0x304 || tile == 0x314 ||
                       tile == 0x306 || tile == 0x307 || tile == 0x308 || tile == 0x309 || tile == 0x30a ||
                       tile == 0x318 || tile == 0x319 || tile == 0x31a || tile == 0x330 || tile == 0x322 ||
                       tile == 0x325 || tile == 0x326 || tile == 0x30c || tile == 0x30d || tile == 0x30e ||
                       tile == 0x30f || tile == 0x310 || tile == 0x31e || tile == 0x31f || tile == 0x3a8 ||
                       tile == 0x3b8 || tile == 0x3aa || tile == 0x3ab || tile == 0x390 || tile == 0x382 ||
                       tile == 0x385 || tile == 0x386 || tile == 0x68 || tile == 0x6a || tile == 0x6b ||
                       tile == 0xae || tile == 0xf9 || tile == 0xfa || tile == 0x74 || tile == 0x75 ||
                       tile == 0x146 || tile == 0x19c || tile == 0x19d || tile == 0x5f || tile == 0x38 ||
                       (tile >= 0x70 && tile <= 0x72)) {
                s32 skip = 0;
                s32 up = cell - 0x10;
                if ((cell & 0x100) != (up & 0x100)) {
                    up = cell - 0x110;
                }
                s32 left = (cell & 0xF) != 0 ? cell - 1 : cell - 0xF1;
                s32 down = cell + 0x10;
                if ((cell & 0x100) != (down & 0x100)) {
                    down = cell + 0x110;
                }
                s32 down2 = down + 0x10;
                if ((down & 0x100) != (down2 & 0x100)) {
                    down2 = down + 0x110;
                }
                s32 right = ((cell + 1) & 0xF) != 0 ? cell + 1 : cell + 0xF1;
                s32 right2 = ((right + 1) & 0xF) != 0 ? right + 1 : right + 0xF1;
                u16 upTile = getTile(layer, up);
                u16 downTile = getTile(layer, down);
                u16 leftTile = getTile(layer, left);
                u16 rightTile = getTile(layer, right);
                u16 down2Tile = getTile(layer, down2);
                u16 right2Tile = getTile(layer, right2);
                if (tile == 0x300) {
                    if (leftTile != 0x30a) skip = 1;
                } else if (tile == 0x310) {
                    if (leftTile != 0x31a) skip = 1;
                } else if (tile == 0x302) {
                    if (upTile != 0x30c) skip = 1;
                } else if (tile == 0x303) {
                    if (upTile != 0x30d) skip = 1;
                } else if (tile == 0x30a) {
                    if (right2Tile != 0x300) skip = 1;
                } else if (tile == 0x31a) {
                    if (right2Tile != 0x310) skip = 1;
                } else if (tile == 0x30c) {
                    if (down2Tile != 0x302) skip = 1;
                } else if (tile == 0x30d) {
                    if (down2Tile != 0x303) skip = 1;
                } else if (tile == 0x304) {
                    if (leftTile != 0x30a) skip = 1;
                } else if (tile == 0x314) {
                    if (leftTile != 0x31a) skip = 1;
                } else if (tile == 0x306) {
                    if (upTile != 0x30c) skip = 1;
                } else if (tile == 0x307) {
                    if (upTile != 0x30d) skip = 1;
                } else if (tile == 0x308) {
                    if (leftTile != 0x30a) skip = 1;
                } else if (tile == 0x318) {
                    if (leftTile != 0x31a) skip = 1;
                } else if (tile == 0x309) {
                    if (upTile != 0x30c) skip = 1;
                } else if (tile == 0x319) {
                    if (upTile != 0x30d) skip = 1;
                } else if (tile == 0x330) {
                    if (rightTile != 0x331) skip = 1;
                } else if (tile == 0x322) {
                    if (rightTile != 0x323) skip = 1;
                } else if (tile == 0x325) {
                    if (downTile != 0x335) skip = 1;
                } else if (tile == 0x326) {
                    if (downTile != 0x336) skip = 1;
                } else if (tile == 0x30e) {
                    if (leftTile != 0x330) skip = 1;
                } else if (tile == 0x31e) {
                    if (leftTile != 0x322) skip = 1;
                } else if (tile == 0x30f) {
                    if (upTile != 0x325) skip = 1;
                } else if (tile == 0x31f) {
                    if (upTile != 0x326) skip = 1;
                }
                if (skip == 0) {
                    u8 step = 8;
                    if (layer < 8) {
                        step = 1;
                    }
                    getGameView_802D6A9C()->field_0x2948[slot][i] = cell;
                    if ((mask & bit) != 0) {
                        switch (tile) {
                        case 0x6b:
                        case 0x70:
                        case 0x75:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x79);
                            break;
                        case 0x68:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x12);
                            break;
                        case 0x6a:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x50);
                            break;
                        case 0x71:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x7b);
                            break;
                        case 0x72:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x7c);
                            break;
                        case 0x5f:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x83);
                            break;
                        case 0xfa:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x5a);
                            break;
                        case 0x74:
                        case 0x146:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x7d);
                            break;
                        case 0xae:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0xaf);
                            break;
                        case 0x19c:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x19e);
                            break;
                        case 0x19d:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x19f);
                            break;
                        case 0x30:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x10);
                            break;
                        case 0x10:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x10);
                            break;
                        case 0xaa:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0xbc, 0xbd);
                            break;
                        case 0x40:
                        case 0x42:
                        case 0x44:
                        case 0x4e:
                        case 0x4f:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x11);
                            break;
                        case 0x43:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x50);
                            break;
                        case 0x45:
                        case 0x47:
                        case 0x49:
                        case 0x99:
                        case 0x9a:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x15);
                            break;
                        case 0x46:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x14);
                            break;
                        case 0x48:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x52);
                            break;
                        case 0x1:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x3e0);
                            break;
                        case 0x20:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x20);
                            break;
                        case 0x12:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x13);
                            break;
                        case 0x14:
                        case 0x52:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x15);
                            break;
                        case 0x50:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x51);
                            break;
                        case 0x76:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x77);
                            break;
                        case 0x3a:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x3b);
                            break;
                        case 0x3f:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x3e);
                            break;
                        case 0xbf:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0xbe);
                            break;
                        case 0xac:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x35);
                            break;
                        case 0x2:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0xb8);
                            break;
                        case 0x81:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x9d);
                            break;
                        case 0x80:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x9e);
                            break;
                        case 0xdc:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x9e);
                            break;
                        case 0xdd:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x20);
                            break;
                        case 0xea:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x252);
                            break;
                        case 0xeb:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x253);
                            break;
                        case 0xec:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x254);
                            break;
                        case 0xf9:
                            gGameRoot2_8053AB10->field_0x20->setTile_802F9974(layer, cell, 0x25b);
                            break;
                        case 0x2e0:
                        case 0x348:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x350, 0x351);
                            break;
                        case 0x2f0:
                        case 0x358:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x342, 0x343);
                            break;
                        case 0x2e2:
                        case 0x34a:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x345, 0x355);
                            break;
                        case 0x2e3:
                        case 0x34b:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x346, 0x356);
                            break;
                        case 0x300:
                        case 0x304:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 0, 0x2ea, 0x2ee, 0x2ee, 0x2eb);
                            break;
                        case 0x310:
                        case 0x314:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 0, 0x2fa, 0x2fe, 0x2fe, 0x2fb);
                            break;
                        case 0x302:
                        case 0x306:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 2, 0x2ec, 0x2ef, 0x2ef, 0x2fc);
                            break;
                        case 0x303:
                        case 0x307:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 2, 0x2ed, 0x2ff, 0x2ff, 0x2fd);
                            break;
                        case 0x308:
                        case 0x30a:
                            gBgRewrite_8053AC98->writeTileRun_8029DB2C(layer, cell, 0, 0x2ea, 0x2ee, 0x2ee, 0x2ee, 0x2ee, 0x2eb);
                            break;
                        case 0x318:
                        case 0x31a:
                            gBgRewrite_8053AC98->writeTileRun_8029DB2C(layer, cell, 0, 0x2fa, 0x2fe, 0x2fe, 0x2fe, 0x2fe, 0x2fb);
                            break;
                        case 0x309:
                        case 0x30c:
                            gBgRewrite_8053AC98->writeTileRun_8029DB2C(layer, cell, 2, 0x2ec, 0x2ef, 0x2ef, 0x2ef, 0x2ef, 0x2fc);
                            break;
                        case 0x319:
                        case 0x30d:
                            gBgRewrite_8053AC98->writeTileRun_8029DB2C(layer, cell, 2, 0x2ed, 0x2ff, 0x2ff, 0x2ff, 0x2ff, 0x2fd);
                            break;
                        case 0x330:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x338, 0x339);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, up, 0, 0x328, 0x329);
                            break;
                        case 0x322:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x32a, 0x32b);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, down, 0, 0x33a, 0x33b);
                            break;
                        case 0x325:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x32d, 0x33d);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, left, 1, 0x32c, 0x33c);
                            break;
                        case 0x326:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x32e, 0x33e);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, right, 1, 0x32f, 0x33f);
                            break;
                        case 0x30e:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 0, 0x2ca, 0x2ce, 0x2ce, 0x2cb);
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer + step, up, 0, 0x2c4, 0x2c5, 0x2c5, 0x2c6);
                            break;
                        case 0x31e:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 0, 0x2da, 0x2de, 0x2de, 0x2db);
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer + step, down, 0, 0x2d4, 0x2d5, 0x2d5, 0x2d6);
                            break;
                        case 0x30f:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 1, 0x2cc, 0x2cf, 0x2cf, 0x2dc);
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer + step, left, 1, 0x2c7, 0x2c8, 0x2c8, 0x2c9);
                            break;
                        case 0x31f:
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer, cell, 1, 0x2cd, 0x2df, 0x2df, 0x2dd);
                            gBgRewrite_8053AC98->writeFourTiles_8029DD50(layer + step, right, 1, 0x2d7, 0x2d8, 0x2d8, 0x2d9);
                            break;
                        case 0x3a8:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x3b0, 0x3b1);
                            break;
                        case 0x3b8:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x3a2, 0x3a3);
                            break;
                        case 0x3aa:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x3a5, 0x3b5);
                            break;
                        case 0x3ab:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x3a6, 0x3b6);
                            break;
                        case 0x390:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x398, 0x399);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, up, 0, 0x388, 0x389);
                            break;
                        case 0x382:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 0, 0x38a, 0x38b);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, down, 0, 0x39a, 0x39b);
                            break;
                        case 0x385:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x38d, 0x39d);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, left, 1, 0x38c, 0x39c);
                            break;
                        case 0x386:
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer, cell, 1, 0x38e, 0x39e);
                            gBgRewrite_8053AC98->writeTilePair_8029DEBC(layer + step, right, 1, 0x38f, 0x39f);
                            break;
                        default:
                            getGameView_802D6A9C()->setScreenMaskBit_802D7D00(layer, i, false);
                            break;
                        }
                    }
                    bit <<= 1;
                    i++;
                }
            } else if (lbl_8046CB88[tile] == 2 || lbl_8046CB88[tile] == 0x3b) {
                field_0x131df[layer] = 1;
            }
        }
    }
}

s32 GameView_804A9950::fn_802D4C10(s32 layer, u16 id) {
    s32 slot = layer < 8 ? 0 : layer - 7;
    for (int i = 0; i < 0x40; i++) {
        if (id == getGameView_802D6A9C()->field_0x2948[slot][i]) {
            return i;
        }
    }
    return -1;
}

bool GameView_804A9950::fn_802D4ADC(s32 layer, u16 id) {
    s32 slot = layer < 8 ? 0 : layer - 7;
    for (s32 i = 0; i < 0x40; i++) {
        if (id == getGameView_802D6A9C()->field_0x2948[slot][i]) {
            if (i >= 0x40) {
                return false;
            }
            u64 bit = 1;
            for (;;) {
                if (i == 0) {
                    break;
                }
                bit <<= 1;
                i--;
            }
            if ((getScreenLayerMask_802D7AC4(layer) & bit) != 0) {
                return true;
            }
            return false;
        }
    }
    return false;
}

bool GameView_804A9950::fn_802D49A8(s32 layer, u16 id) {
    s32 slot = layer < 8 ? 0 : layer - 7;
    s32 i;
    for (i = 0; i < 0x40; i++) {
        if (getGameView_802D6A9C()->field_0x2948[slot][i] == 0) {
            getGameView_802D6A9C()->field_0x2948[slot][i] = id;
            break;
        }
    }
    u64 bit = 1;
    for (;;) {
        if (i == 0) {
            break;
        }
        bit <<= 1;
        i--;
    }
    if ((getScreenLayerMask_802D7AC4(layer) & bit) != 0) {
        return true;
    }
    return false;
}

// The shift loop is a for (;;) with the test at the top: the target's loop has its test at
// the top and a plain branch back (0x802D48FC), which MWCC emits for neither while nor for
// with a condition (those it rotates and unrolls).
void GameView_804A9950::fn_802D4874(s32 layer, u16 id, u64* outBit, u64* outMask) {
    s32 slot = layer < 8 ? 0 : layer - 7;
    s32 i;
    for (i = 0; i < 0x40; i++) {
        if (getGameView_802D6A9C()->field_0x2948[slot][i] == 0) {
            getGameView_802D6A9C()->field_0x2948[slot][i] = id;
            break;
        }
    }
    *outBit = 1;
    for (;;) {
        if (i == 0) {
            break;
        }
        *outBit <<= 1;
        i--;
    }
    *outMask = getScreenLayerMask_802D7AC4(layer);
}

void GameView_804A9950::fn_802D4768(s32 layer, u16 id, s64* outSlot, u64* outMask) {
    s32 slot = layer < 8 ? 0 : layer - 7;
    s32 i;
    for (i = 0x3C; i > 0; i -= 4) {
        if (getGameView_802D6A9C()->field_0x2948[slot][i] == 0) {
            getGameView_802D6A9C()->field_0x2948[slot][i] = id;
            break;
        }
    }
    *outSlot = 15 - (i >> 2);
    *outMask = getScreenLayerMask_802D7AC4(layer);
}

bool GameView_804A9950::testOrSetBit_802D46D8(s32 index, u32 bit, bool set) {
    u32 word = bit / 32;
    if (!set) {
        return (getGameView_802D6A9C()->field_0x2d48[index][word] & lbl_8046E1CC[bit % 32]) != 0;
    }
    getGameView_802D6A9C()->field_0x2d48[index][word] |= lbl_8046E1CC[bit % 32];
    return true;
}

// The number of set player bits. An inline of its own: fn_802D3D48's unrolled copy shares
// the count's register with the constants 0 and 1 (li r6, 0; slw r0, r4, r6; mr r6, r4),
// which the loop written out in the function does not give.
static inline s32 countPlayerBits() {
    s32 count = 0;
    for (s32 i = 0; i < 4; i++) {
        if (isPlayerBitSet(gGameRoot_8053AAF8, i) == 1) {
            count++;
        }
    }
    return count;
}

// Reads the stage's map CSV: the start screen, the stage settings (field_0x34-0x58) and
// the per-screen values of field_0x60 (one row per line up to "end"; 'N' skips a cell).
// The second variant (gGameRoot_8053AAF8->field_0x7f clear) reads one line of map500.csv.
// Still differs: registers only (the player count and gGameRoot swap r5/r6).
// FIXME: 99.86 %, regalloc-only; behaviour clean.
void GameView_804A9950::fn_802D3D48() {
    getGameView_802D6A9C()->field_0x1328c = 0;
    for (u32 row = 0; row < 10; row++) {
        for (u32 col = 0; col < 10; col++) {
            field_0x60[row][col] = 0xFF;
        }
    }
    s32 i = 0;
    s32 col = 0;
    if (gGameRoot_8053AAF8->field_0x7f == 1) {
        const u8* str;
        if (gGameRoot_8053AAF8->field_0x7e == 1) {
            str = (const u8*)fn_80403328(lbl_804A9710[mStage_0x4][mLevel_0x8]);
        } else {
            str = (const u8*)fn_80403328(lbl_804A9830[mStage_0x4][mLevel_0x8]);
        }
        while (true) {
            if (str[i] == (u8)',') {
                break;
            }
            i++;
        }
        i++;
        mScreenX_0x14 = str[i] - '0';
        field_0xc = mScreenX_0x14;
        i += 2;
        mScreenY_0x18 = str[i] - '0';
        field_0x10 = mScreenY_0x18;
        i += 2;
        field_0x34 = str[i] - '0';
        if (str[i + 1] != (u8)',' && str[i + 1] != (u8)'\r') {
            if (field_0x34 == 0) {
                field_0x34 = 0;
            } else if (field_0x34 == 1) {
                field_0x34 = 10;
            } else if (field_0x34 == 2) {
                field_0x34 = 20;
            } else {
                field_0x34 = 30;
            }
            field_0x34 += (u8)(str[i + 1] - '0');
            i++;
        }
        field_0x38 = field_0x34;
        i += 2;
        field_0x3c = str[i] - '0';
        i += 2;
        field_0x40 = str[i] - '0';
        if (str[i + 1] != (u8)',' && str[i + 1] != (u8)'\r') {
            if (field_0x40 == 0) {
                field_0x40 = 0;
            } else if (field_0x40 == 1) {
                field_0x40 = 10;
            } else if (field_0x40 == 2) {
                field_0x40 = 20;
            } else {
                field_0x40 = 30;
            }
            field_0x40 += (u8)(str[i + 1] - '0');
            i++;
        }
        i += 2;
        field_0x44 = str[i] - '0';
        if (str[i + 1] != (u8)',' && str[i + 1] != (u8)'\r') {
            if (field_0x44 == 0) {
                field_0x44 = 0;
            } else if (field_0x44 == 1) {
                field_0x44 = 10;
            } else if (field_0x44 == 2) {
                field_0x44 = 20;
            } else {
                field_0x44 = 30;
            }
            field_0x44 += (u8)(str[i + 1] - '0');
            i++;
        }
        // Both branches store 0, as in the original.
        if (!fn_802DEBF8()) {
            field_0x48 = 0;
        } else {
            field_0x48 = 0;
        }
        field_0x4c = 1;
        i += 2;
        field_0x50 = str[i] - '0';
        if (str[i + 1] != (u8)',' && str[i + 1] != (u8)'\r') {
            if (field_0x50 == 0) {
                field_0x50 = 0;
            } else if (field_0x50 == 1) {
                field_0x50 = 10;
            }
            field_0x50 += (u8)(str[i + 1] - '0');
            i++;
        }
        i += 2;
        field_0x54 = str[i] - '0';
        if (field_0x54 < 2 || field_0x54 >= 8) {
            field_0x54 = 5;
        }
        i += 2;
        field_0x58 = str[i] - '0';
        while (true) {
            if (str[i] == (u8)'\r' && str[i + 1] == (u8)'\n') {
                i += 2;
                break;
            }
            i++;
        }
        s32 row = 0;
        while (true) {
            if (str[i] == 'e' && str[i + 1] == 'n' && str[i + 2] == 'd') {
                return;
            }
            if (str[i] == (u8)'\r' && str[i + 1] == (u8)'\n') {
                col = 0;
                i += 2;
                row++;
            } else if (str[i] == (u8)',') {
                i++;
            } else if (str[i] == 'N') {
                col++;
                i += 4;
            } else {
                u8 value = str[i] - '0';
                if (str[i + 1] != (u8)',' && str[i + 1] != (u8)'\r') {
                    if (value <= 9) {
                        value *= 10;
                    } else {
                        value = 0;
                    }
                    value += (u8)(str[i + 1] - '0');
                    i++;
                }
                i++;
                field_0x60[row][col] = value;
                col++;
            }
        }
    } else {
        gGameRoot_8053AAF8->fn_80134DC0();
        s32 players = countPlayerBits();
        s32 controllers = 0;
        for (s32 p = 0; p < players; p++) {
            u32 mode = (gGameRoot_8053AAF8->field_0x83 >> (p * 2)) & 3;
            if (mode == 2) {
                controllers++;
            }
        }
        s32 line = mStage_0x4 * 4 + mLevel_0x8;
        const u8* str;
        if (controllers != 0) {
            str = (const u8*)fn_80403328("map500_ctrl.csv");
        } else {
            str = (const u8*)fn_80403328("map500.csv");
        }
        mScreenX_0x14 = 1;
        mScreenY_0x18 = 1;
        s32 pos = 0;
        if (line != col) {
            do {
                while (true) {
                    if (str[pos] == (u8)'\r' && str[pos + 1] == (u8)'\n') {
                        pos += 2;
                        col++;
                        break;
                    }
                    pos++;
                }
            } while (line != col);
        }
        u8 value = str[pos] - '0';
        if (str[pos + 1] != (u8)',' && str[pos + 1] != (u8)'\r') {
            if (value == 0) {
                value = 0;
            } else if (value == 1) {
                value = 10;
            } else if (value == 2) {
                value = 20;
            } else {
                value = 30;
            }
            value += (u8)(str[pos + 1] - '0');
            pos++;
        }
        field_0x60[1][1] = value;
        pos += 2;
        field_0x34 = str[pos] - '0';
        if (str[pos + 1] != (u8)',' && str[pos + 1] != (u8)'\r') {
            if (field_0x34 == 0) {
                field_0x34 = 0;
            } else if (field_0x34 == 1) {
                field_0x34 = 10;
            } else if (field_0x34 == 2) {
                field_0x34 = 20;
            } else {
                field_0x34 = 30;
            }
            field_0x34 += (u8)(str[pos + 1] - '0');
            pos++;
        }
        field_0x38 = field_0x34;
        pos += 2;
        field_0x3c = str[pos] - '0';
        pos += 2;
        field_0x40 = str[pos] - '0';
        if (str[pos + 1] != (u8)',' && str[pos + 1] != (u8)'\r') {
            if (field_0x40 == 0) {
                field_0x40 = 0;
            } else if (field_0x40 == 1) {
                field_0x40 = 10;
            } else if (field_0x40 == 2) {
                field_0x40 = 20;
            } else {
                field_0x40 = 30;
            }
            field_0x40 += (u8)(str[pos + 1] - '0');
            pos++;
        }
        pos += 2;
        field_0x48 = str[pos] - '0';
        if (str[pos + 1] != (u8)',' && str[pos + 1] != (u8)'\r') {
            if (field_0x48 == 0) {
                field_0x48 = 0;
            } else if (field_0x48 == 1) {
                field_0x48 = 10;
            }
            field_0x48 += (u8)(str[pos + 1] - '0');
            pos++;
        }
        pos += 2;
        field_0x50 = str[pos] - '0';
        if (str[pos + 1] != (u8)',' && str[pos + 1] != (u8)'\r') {
            if (field_0x50 == 0) {
                field_0x50 = 0;
            } else if (field_0x50 == 1) {
                field_0x50 = 10;
            }
            field_0x50 += (u8)(str[pos + 1] - '0');
            pos++;
        }
        pos += 2;
        field_0x4c = str[pos] - '0';
        if (field_0x4c != 1 && field_0x4c != 2) {
            field_0x4c = 1;
        }
        pos += 2;
        field_0x54 = str[pos] - '0';
        if (field_0x54 < 2 || field_0x54 >= 8) {
            field_0x54 = 5;
        }
        pos += 2;
        field_0x58 = str[pos] - '0';
    }
}

// FIXME: 99.48 %, missing/extra; behaviour clean.
// One instruction: the target stores the spawn position's z (0.0f) twice
// (x, z, z, y); a second `pos.z = 0.0f;` matches but would be a duplicated statement, so the
// source the original had here (an inline that also zeroes z?) is still unknown.
void GameView_804A9950::fn_802D3A18() {
    u8 paused = gGameRoot_8053AAF8->field_0x94;
    if (gGameRoot_8053AAF8->field_0x96 != 0) {
        paused = 1;
    }
    if (gGameRoot_8053AAF8->field_0x7e == 0 && getMessageWindowState_8037F1E4(0)) {
        paused = 1;
    }
    if (getGameView_802D6A9C()->field_0x131f0 == 1 && field_0xc4 != 0 && !paused) {
        field_0xc4--;
        if (field_0xc4 == 1800) {
            if (gGameRoot_8053AAF8->field_0x7f != 0) {
                lbl_8053AED0->requestMessage_8043D67C(0x146, 0, 0);
            } else {
                lbl_8053AED0->requestMessage_8043D67C(0x195, 0, 0);
            }
            gAudioMgr_8053AF80->playSystemSound_80458880(0x30, -1);
        } else if (field_0xc4 == 660) {
            if (gGameRoot_8053AAF8->field_0x7f != 0) {
                lbl_8053AED0->requestMessage_8043D67C(0x147, 0, 0);
            } else {
                lbl_8053AED0->requestMessage_8043D67C(0x196, 0, 0);
            }
            gAudioMgr_8053AF80->playSystemSound_80458880(0x30, -1);
        } else if (field_0xc4 == 300) {
            lbl_8053AED0->fn_8043EDE8(field_0xc4 / 60);
            gAudioMgr_8053AF80->playSystemSound_80458880(0x31, -1);
        } else if (field_0xc4 == 240) {
            lbl_8053AED0->fn_8043EDE8(field_0xc4 / 60);
            gAudioMgr_8053AF80->playSystemSound_80458880(0x32, -1);
        } else if (field_0xc4 == 180) {
            lbl_8053AED0->fn_8043EDE8(field_0xc4 / 60);
            gAudioMgr_8053AF80->playSystemSound_80458880(0x33, -1);
        } else if (field_0xc4 == 120) {
            lbl_8053AED0->fn_8043EDE8(field_0xc4 / 60);
            gAudioMgr_8053AF80->playSystemSound_80458880(0x34, -1);
        } else if (field_0xc4 == 60) {
            lbl_8053AED0->fn_8043EDE8(field_0xc4 / 60);
            gAudioMgr_8053AF80->playSystemSound_80458880(0x35, -1);
        } else if (field_0xc4 == 0) {
            Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
            JGeometry::TVec3f pos;
            pos.x = -camera->mViewMtx_0x4[0][3];
            pos.y = -camera->mViewMtx_0x4[1][3];
            pos.z = 0.0f;
            if (gGameRoot_8053AAF8->field_0x7f != 0) {
                getActorManager_801F856C()->spawnActor_801F9484(ACTOR_TUTM, 0, &pos, 0, -1, -1);
                field_0xc4 = 0x8CA0;
            } else {
                getActorManager_801F856C()->spawnActor_801F9484(ACTOR_TUGF, 0, &pos, 0, -1, -1);
            }
        }
    }
}

s32 GameView_804A9950::fn_802D39FC() {
    return field_0x60[mScreenY_0x18][mScreenX_0x14];
}

bool GameView_804A9950::fn_802D39CC() {
    if (mScreenY_0x18 == field_0x10 && mScreenX_0x14 == field_0xc) {
        return true;
    }
    return false;
}

void GameView_804A9950::fn_802D39B8(s32 index, s32 value) {
    field_0x131a8[index] = value;
}
