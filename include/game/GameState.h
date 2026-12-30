#ifndef GAME_GAMESTATE_H
#define GAME_GAMESTATE_H

// lbl_80529DEC: the game's static state object (93 game units touch it).
// GAME_PLAN.md and the structure research called it "the UI struct"; it is
// not UI-specific. It holds the boot heaps, the resource archives every
// screen loads 2D data from, the selected stage and per-player tables, and
// a block of byte flags. game/pane_ctrl_804023D0.cpp defines it: its __sinit
// (fn_80403B48) constructs it with fn_8040384C and registers fn_80403804 as
// its destructor; those two store the vtable 0x804B0FE0 (one slot, the
// destructor).
//
// "GameState_804B0FE0" is a provisional descriptive name with its vtable
// address (docs/PLAN.md, "Placeholder names"). The variable keeps dtk's link
// name. dtk sizes lbl_80529DEC as 0x354, but the same .bss block also holds
// the unit's nine __register_global_object chain nodes from 0x8052A044
// (lbl_80529DE0 + 0x264, fn_80403B48), so the object is 0x258 bytes at most;
// its last field seen is the byte at 0x254.
//
// Also here: PaneCtrl_804AF86C, a wrapper around one J2DPane that 28 units
// allocate (pane_ctrl_804023D0 holds its methods).
//
// Fields are named only where the code that writes them shows what they
// are; other offsets keep field_0xNN with the function that shows them.
// Archive users call vtable slot 0x18 (getResource(u32 type, const char*
// name), see GameGlobals.h on GameRoot_8049EF20::field_0xa4) on them.
//
// Owner: the shared-header owner (docs/COORDINATOR.md). Propose new fields
// as SHARED-EDITS, with the offset, access width and the function showing it.

#include "types.h"
#include "JSystem/JGeometry.h"
#include "JSystem/JKernel/JKRExpHeap.h"

class JKRArchive;
class JKRSolidHeap;
class J2DPane;
struct AudioMgr_8045A080; // GameGlobals.h
class cls_804AA8C8;      // GameGlobals.h
class cls_804AA8B8;      // GameGlobals.h

class GameState_804B0FE0 {
public:
    // The 0x20 bytes at 0x80700000 (OSSetSaveRegion(0x80700000, 0x8070001F)),
    // as main (tu_801344C0) sees them inside GameState_804B0FE0 at 0x216. Only
    // the bytes main and its neighbours touch are named; offsets are within the
    // region.
    union SaveRegion {
        u8 bytes[0x20];
        struct Fields {
            /* 0x00 */ u16 magic0; // 0xA759 when valid
            /* 0x02 */ u16 magic1; // 0xDC96 when valid
            // [0]: 0xA7 once the game has booted since power-on; [1]: 0xA5
            // starts with the game mode screen (mode 2) instead (GameRoot's
            // resetGameState_80138C9C, game_root_80134C04).
            /* 0x04 */ u8 field_0x4[0x09 - 0x04];
            /* 0x09 */ u8 field_0x9; // fn_802B1DCC tests it
            /* 0x0A */ u8 field_0xa;
            /* 0x0B */ u8 field_0xb; // fn_802B1D7C tests it; fn_802B1D98 clears it
            /* 0x0C */ u8 field_0xc; // 0xFF preset; fn_802B1D60 returns it if <= 3
            /* 0x0D */ u8 field_0xd; // boot_loader_803FF2C4's loader constructor tests it
            /* 0x0E */ u8 field_0xe;
            /* 0x0F */ u8 field_0xf;
            /* 0x10 */ u8 field_0x10; // 1: progressive scan wanted
            /* 0x11 */ u8 field_0x11[0x20 - 0x11];
        } f;
    }; // Size: 0x20

    // fn_8040384C: stores the vtable, constructs field_0x1c4 (TVec3f's
    // empty constructor through __construct_array) and zeroes or presets
    // most fields (it repeats fn_80403680's resets).
    GameState_804B0FE0();
    /* 0x08 */ virtual ~GameState_804B0FE0(); // fn_80403804

    // Out-of-line copy at 0x8042E780 in game/thp_read_thread_80427D2C.cpp (the movie
    // player), built there with -inline off.
    JKRHeap* getHeap_8042E780() { return mHeap; }
    // SHARED-EDIT (map_screen_80403D84 draw_80411230): inline getter; its call-site
    // evaluation order hoists the load of field_0x120 before getHeight/getWidth.
    s32 getField_0x120() const { return field_0x120; }

    // 3 units (file_select_803BC6F0, adv_entry_screen_803E1668, connect_screen_803F0A54; all pass
    // &lbl_80529DEC). Presets the per-player tables (field_0x68[i] = 0,
    // field_0x78[i] = 1, field_0x88[i] = 2, ...), clears 0x118-0x12C, sets
    // field_0x64 and field_0x1a8 to -1 and resets most byte flags.
    void fn_80403680();
    // 1 unit (file_select_803BC6F0). Clears mStage_0x118/mLevel_0x11c, then picks them
    // from the save files of lbl_8050EC80 (game/save_data_803B8C74.h).
    void fn_80403514();
    u8 getField_0x246() const { return field_0x246; }
    u8 getSoundMode() const { return mSoundMode_0x245; }
    u8 getField_0x24f() const { return field_0x24f; }

    /* 0x000 */ // vtable
    // main (tu_801344C0, 0x80134778-0x8013478C): the 0x180000-byte
    // JKRSolidHeap and the JKRExpHeap made from the root heap (the game's
    // main heap: 54 reads in 41 units pass it to __nw__ and the loaders),
    // and the 0x90-byte object fn_8045A080 builds in that heap.
    /* 0x004 */ JKRSolidHeap* mSolidHeap_0x4;
    /* 0x008 */ JKRExpHeap* mHeap;
#if FSA_VERSION == 2  // FSA_VERSION_PAL
    // PAL-only word after mHeap: every offset from here on is +4 in the EU binary (audio_res_loader,
    // button_icons, mg_shooting_screen read the archives at +4). Names keep the USA offsets.
    /* 0x00C */ s32 field_0xc_pal;
#endif
    /* 0x00C */ AudioMgr_8045A080* mAudioMgr_0xc; // the object gAudioMgr_8053AF80 also holds (calls init_80459AE4)
    // Resource archives (the loader object's 0x14, an archive fn_80401AC8 /
    // fn_80401D20 create as JKRAramArchive or JKRMemArchive). The ones set
    // in fn_803FFAA8 (boot_loader_803FF2C4) come from these paths (0x80400334-
    // 0x80400364 and 0x803FFBF0):
    /* 0x010 */ JKRArchive* mBossArchive_0x10; // applyRequestedMode_80135494 (mode 7); getBossArchiveResource_804032E8
    /* 0x014 */ JKRArchive* mDataArchive_0x14; // "/GC4Sword_usa/data.arc"; copied to GameRoot +0xA4
    /* 0x018 */ JKRArchive* mLogoArchive_0x18; // "/GC4Sword_usa/logo.arc"; getLogoArchiveResource_80403244
    /* 0x01C */ JKRArchive* mMsgArchive_0x1c; // "/GC4Sword_usa/msgus.arc"
    /* 0x020 */ JKRArchive* mMain2DArchive_0x20; // "/GC4Sword_usa/main2D.arc"; getMain2DResource_804030C4 (36 units)
    /* 0x024 */ JKRArchive* mTitleArchive_0x24; // "/GC4Sword_usa/title.arc"; fn_80403204
    /* 0x028 */ JKRArchive* mEntryArchive_0x28; // applyRequestedMode_80135494 (mode 4); getEntryArchiveResource_804031C4
    /* 0x02C */ JKRArchive* mGameModeArchive_0x2c; // applyRequestedMode_80135494 (modes 2, 5)
    /* 0x030 */ JKRArchive* mFileArchive_0x30; // applyRequestedMode_80135494 (mode 3)
    /* 0x034 */ JKRArchive* mMapArchive_0x34; // applyRequestedMode_80135494 (mode 6); fn_80403184
    /* 0x038 */ JKRArchive* mResultArchive_0x38; // "/GC4Sword_usa/result.arc"; fn_80403144
    /* 0x03C */ JKRArchive* mActiveResultArchive_0x3c; // fn_8037A8D4 (tu_80379F84); fn_80403104
    /* 0x040 */ JKRArchive* mResult1Archive_0x40; // "/GC4Sword_usa/result1.arc"
    /* 0x044 */ JKRArchive* mResult2Archive_0x44; // "/GC4Sword_usa/result2.arc"
    /* 0x048 */ void* field_0x48; // zeroed by the constructor and fn_8040384C's reset
    /* 0x04C */ JKRArchive* mGame2DArchive_0x4c; // applyRequestedMode_80135494 (mode 7, second archive); getGame2DArchiveResource_80403084
    /* 0x050 */ void* field_0x50;
    /* 0x054 */ void* field_0x54;
    // fn_803FFAA8: the archive of the loader at its +0x44, the 0xEC-byte
    // object of fn_8030AC4C and the 4-byte object of fn_8030905C.
    /* 0x058 */ JKRArchive* mClientThreadArchive_0x58;
    /* 0x05C */ cls_804AA8C8* field_0x5c; // GameRoot's destructor deletes it (vtable slot 0x8)
    /* 0x060 */ cls_804AA8B8* field_0x60; // the same
    /* 0x064 */ s32 field_0x64; // -1 after fn_80403680; 15 units
    // Per-player word tables, preset by fn_80403680. fn_80403414 /
    // fn_804033D4 / fn_8040336C read 0x68 / 0x78 / 0x88 when
    // gGameRoot_8053AAF8->field_0x7f is set and 0x98 / 0xA8 / 0xB8 otherwise.
    /* 0x068 */ s32 field_0x68[4];
    /* 0x078 */ s32 field_0x78[4];
    /* 0x088 */ s32 field_0x88[4];
    /* 0x098 */ s32 field_0x98[4];
    /* 0x0A8 */ s32 field_0xa8[4];
    /* 0x0B8 */ s32 field_0xb8[4];
    /* 0x0C8 */ s32 field_0xc8[4];
    /* 0x0D8 */ s32 field_0xd8[4];
    /* 0x0E8 */ s32 field_0xe8[4];
    /* 0x0F8 */ s32 field_0xf8[4];
    /* 0x108 */ s32 field_0x108[4];
    // The selected stage: createModeScreen_80135020 (game_root_80134C04) copies 0x118 / 0x11C
    // (gGameRoot_8053AAF8->field_0x7f set) or 0x128 / 0x12C (clear) into
    // GameView_804A9950's mSolidHeap_0x4 / field_0x8, the pair that picks the
    // stage's map files. 96 and 94 units read 0x118 / 0x11C.
    /* 0x118 */ s32 mStage_0x118;
    /* 0x11C */ s32 mLevel_0x11c;
    /* 0x120 */ s32 field_0x120;
    /* 0x124 */ s32 field_0x124;
    /* 0x128 */ s32 field_0x128;
    /* 0x12C */ s32 field_0x12c;
    /* 0x130 */ s32 field_0x130[4]; // per-player tables, 0x130-0x19F (zeroed by the constructor)
    // SHARED-EDIT (act_battle_royale_end_check fn_803D6494): one word per
    // player, counted up each time that player wins the battle royale.
    /* 0x140 */ s32 field_0x140[4];
    /* 0x150 */ s32 field_0x150[4];
    /* 0x160 */ s32 field_0x160[4];
    /* 0x170 */ s32 field_0x170[4];
    /* 0x180 */ s32 field_0x180[4];
    /* 0x190 */ s32 field_0x190[4];
    /* 0x1A0 */ s32 field_0x1a0;
    // A word read by fn_8035EE34 (game/act_link_ending.cpp) as the player index
    // to draw for (0 when negative, hasPlayerLeader_8022F514/getPlayerLeader_8022F3DC on it).
    /* 0x1A4 */ s32 field_0x1a4;
    // -1 after the reset; player_window_select_80441318's update picks the window from it
    // (0-3 a player, 4 all players).
    /* 0x1A8 */ s32 field_0x1a8;
    /* 0x1AC */ u32 field_0x1ac;
    /* 0x1B0 */ s32 field_0x1b0;
    /* 0x1B4 */ s32 field_0x1b4[4]; // zeroed with field_0x1f4 by the constructor
    // Per player (fn_80402FBC indexes it with fn_8022F340's player index).
    /* 0x1C4 */ JGeometry::TVec3f field_0x1c4[4];
    // Takes the position by value: both users (fn_80402FBC, GBAAppear_804B16E0::update) keep the
    // argument copy on the stack and store x, y, z from it.
    void setField_0x1c4(s32 i, JGeometry::TVec3f pos) { field_0x1c4[i].set(JGeometry::TVec3f(pos)); }
    /* 0x1F4 */ u16 field_0x1f4[4]; // per player; fn_802702EC clears one
    /* 0x1FC */ u8 field_0x1fc[8][3]; // 0xFF after the reset
    u8 getField1FC(s32 stage, s32 sub) const {
        if (stage < 0 || stage >= 8) {
            return 0xFF;
        }
        if (sub < 0 || sub >= 3) {
            return 0xFF;
        }
        return field_0x1fc[stage][sub];
    }
    /* 0x214 */ u8 field_0x214;
    /* 0x215 */ u8 field_0x215;
    // main (tu_801344C0, 0x801344F8-0x80134624) copies 0x20 bytes here from
    // 0x80700000, the region it registers with OSSetSaveRegion (it survives a
    // reset), and presets it unless the first two halfwords are the magic.
    /* 0x216 */ SaveRegion mSaveRegion;
    /* 0x236 */ u8 field_0x236; // bit per player; fn_80402FBC
    /* 0x237 */ u8 field_0x237; // 24 units
    /* 0x238 */ u8 field_0x238; // 0xFF after fn_8040384C; fn_803FFAA8
#if FSA_VERSION == 2  // FSA_VERSION_PAL
    // PAL-only byte (0xFF after the constructor); offsets after it are +5 in the EU binary.
    /* 0x239 */ u8 field_0x238_pal;
#endif
    /* 0x239 */ u8 field_0x239; // bit per player; Blizzard_804AC388::update ORs it
    /* 0x23A */ u8 field_0x23a[0x23C - 0x23A];
    // SHARED-EDIT (adv_entry_screen_803E1668 fn_803ED604): input slot 1 + this is polled by
    // the menu's update functions (fn_80309C4C / fn_80309A9C).
    /* 0x23C */ u8 field_0x23c;
    // SHARED-EDIT (connect_screen_803F0A54): copied to ConnectScreen_804B0F10::field_0x1ac by its
    // constructor; input slot 2 + this is polled by its states (fn_803F8050).
    /* 0x23D */ u8 field_0x23d;
    /* 0x23E */ u8 field_0x23e[0x240 - 0x23E];
    // SHARED-EDIT (act_battle_royale_end_check fn_803D6BDC): set to 1 when the
    // battle royale end check picks its winner.
    /* 0x240 */ u8 field_0x240;
    /* 0x241 */ u8 field_0x241[0x242 - 0x241];
    /* 0x242 */ u8 field_0x242; // 19 units
    /* 0x243 */ u8 field_0x243[1];
    /* 0x244 */ u8 field_0x244; // fn_803BAE68: byte 3 of the save image just read
    /* 0x245 */ u8 mSoundMode_0x245; // 0 if OSGetSoundMode() is 0 else 1; audio_res_loader_80442810's constructor
    /* 0x246 */ u8 field_0x246; // fn_803BAE68: byte 4 of the save image just read; 1 in the constructor
    /* 0x247 */ u8 field_0x247;
    /* 0x248 */ u8 field_0x248; // tu_8039003C's and tu_803A85E4's constructors set it to 1 after fn_80458408
    /* 0x249 */ u8 field_0x249[1];
    /* 0x24A */ u8 field_0x24a; // player bits: counter falling (BattleHud_804B146C::fn_804253E0)
    // Cleared by GameRootSub04_801F856C's destructor (fn_8013A27C, game/game_root_sub_04_80139BE8.cpp) when set.
    /* 0x24B */ u8 field_0x24b;
    /* 0x24C */ u8 field_0x24c;
    /* 0x24D */ u8 field_0x24d; // set by fn_8019CEE8 (act_princess_zelda_ganon_battle_80197070)
    /* 0x24E */ u8 field_0x24e;
    /* 0x24F */ u8 field_0x24f; // 20 units
    /* 0x250 */ u8 field_0x250;
    /* 0x251 */ u8 field_0x251; // main counts it up from 1 to 0x5B, one per frame
    /* 0x252 */ u8 field_0x252;
    /* 0x253 */ u8 field_0x253; // stored 0 by fn_8013A1A4 (game/game_root_sub_04_80139BE8.cpp)
    /* 0x254 */ u8 field_0x254[0x258 - 0x254];

    // Inline readers (AdventureHud_804B13D4::fn_8041E8B4 loads each before the call it is compared with).
    bool isField0x239(s32 player) const { return (field_0x239 & (u8)(1 << player)) != 0 ? true : false; }
    bool isField0x243(u8 mask) const { return (field_0x243[0] & mask) != 0 ? true : false; }
    s32 getField0xd8(s32 player) const { return field_0xd8[player]; }
    s32 getField0xe8(s32 player) const { return field_0xe8[player]; }
}; // Size: 0x258 (at most; see above)

extern GameState_804B0FE0 lbl_80529DEC;

// game/pane_ctrl_804023D0.cpp: getResource(type, name) on one of the archives
// above (vtable slot 0x18, the arguments passed through).
void* getBossArchiveResource_804032E8(u32 type, const char* name); // field_0x10; 29 units (also in GameGlobals.h)
void* getLogoArchiveResource_80403244(u32 type, const char* name); // field_0x18
void* getMain2DResource_804030C4(u32 type, const char* name); // field_0x20; 36 units
void* fn_80403204(u32 type, const char* name); // field_0x24
void* getEntryArchiveResource_804031C4(u32 type, const char* name); // field_0x28
void* fn_80403184(u32 type, const char* name); // mMapArchive_0x34
void* fn_80403144(u32 type, const char* name); // mResultArchive_0x38
void* fn_80403104(u32 type, const char* name); // mActiveResultArchive_0x3c
void* getGame2DArchiveResource_80403084(u32 type, const char* name); // mGame2DArchive_0x4c
// field_0x10's getResSize(getResource('????', name)); getResource('????', name).
u32 fn_80403284(const char* name);
void* fn_80403328(const char* name);

// Stores pos for the player's window (fn_8022F340's index) and sets its bit in
// field_0x236.
void fn_80402FBC(s32 player, JGeometry::TVec3f pos);
// Entries of the rodata word tables lbl_8048C170 (2, 4, 6) and lbl_8048C160 (0, 300, 600, 900).
s32 fn_8040305C(s32 index);
s32 fn_80403070(s32 index);
// Per-player word tables; gGameRoot_8053AAF8->field_0x7f picks the set (see field_0x68).
s32 fn_8040336C(s32 player);
s32 fn_804033D4(s32 player);
s32 fn_80403414(s32 player);
void fn_80403454(s32 player, s32 value);
void fn_80403494(s32 player, s32 value);
void fn_804034D4(s32 player, s32 value);

// A J2DPane and its box. Vtable 0x804AF86C: only the destructor, a weak
// inline whose kept copy is game/tu_803A60E4.cpp's 0x803A8378 (after that
// unit's functions, before its __sinit). 28 units allocate it with
// __nw__(0x2C) and the inline constructor (which only stores the vtable),
// then call setPane_80402F04 with a pane from J2DScreen::search (e.g.
// map_screen_80403D84, 0x80412F18).
class PaneCtrl_804AF86C {
public:
    PaneCtrl_804AF86C() {}
    virtual ~PaneCtrl_804AF86C() {}

    // 28 units. Stores pane, takes its position from getBounds() and its
    // size from its box, the centre (position + size / 2), field_0x28 from
    // the pane's byte at 0xB2, and clears the four counters.
    void setPane_80402F04(J2DPane* pane);
    // 27 units. Moves the pane (vtable slot 0x10, J2DPane::move) so that its
    // centre is field_0x10 + x, field_0x14 + y.
    void moveFromCentre_80402E08(f32 x, f32 y);
    // 1 unit. setPane_80402F04 again for the stored pane (no counters, no 0x28).
    void fn_80402E70();
    // 2 units. Calls pane's vtable slot 0x24 (setAlpha) with
    // alpha * mPane's 0xB2 byte / field_0x28.
    void setAlpha_804023D0(J2DPane* pane, u8 alpha);
    // animateMoveY_80402940 (16 units) and slideX_80402B10 (5) step field_0x22 / field_0x20
    // up to frames (r4) with a mode byte in r5; the two floats are the
    // targets' coordinates (the f1 one is 0.0 in game/map_ed_overlay_804432DC.cpp).
    // SHARED-EDIT (connect_screen_803F0A54 fn_803F715C): returns 1 once the steps are
    // done, else 0 (li r3, 1 / li r3, 0); callers test it with clrlwi. 24.
    u8 animateMoveY_80402940(s16 frames, u8 mode, f32 x, f32 y);
    u8 slideX_80402B10(s16 frames, u8 mode, f32 x, f32 y);
    // 3 units. Steps field_0x26 / field_0x24 up to frames, toward (x, y).
    u8 animateScale_8040271C(s16 frames, f32 x, f32 y);
    // 5 units. Resizes by (x, y).
    void scaleKeepCentre_80402CE0(f32 x, f32 y);
    // SHARED-EDIT (file_select_803BC6F0 fn_803CE11C): 7 units. Steps field_0x26 up to
    // frames - 1, setting the pane's alpha from `from` toward `to`; on the
    // last step stores frames in field_0x22, sets `to` and returns 1, else 0.
    bool animateAlpha_80402628(s16 frames, u8 from, u8 to);
    // 2 units. Steps field_0x26 (wrapping at frames) and fades the pane's alpha
    // from `from` to `to`; mode 1 eases in and out, any other mode goes up and back.
    bool pulseAlpha_8040245C(s16 frames, u8 from, u8 to, u8 mode);

    // The pane's own position; defined in game/PaneCtrl.h (needs J2DPane).
    inline f32 getPaneX() const;
    inline f32 getPaneY() const;
    f32 getX() const { return field_0x8; }
    f32 getY() const { return field_0xc; }
    f32 getWidth() const { return field_0x18; }
    f32 getHeight() const { return field_0x1c; }
    f32 getCentreX() const { return field_0x10; }
    f32 getCentreY() const { return field_0x14; }
    u8 getAlpha() const { return field_0x28; }
    // Inlined setters (MapScreen_804B1288::fn_804049DC / fn_80404648 / fn_8040D3D0: one 0 shared by
    // every store up to the end of the route-pane loop).
    void setField_0x20(s16 value) { field_0x20 = value; }
    void setField_0x22(s16 value) { field_0x22 = value; }
    void setField_0x24(s16 value) { field_0x24 = value; }
    void setField_0x26(s16 value) { field_0x26 = value; }

    /* 0x00 */ // vtable
    /* 0x04 */ J2DPane* mPane;
    /* 0x08 */ f32 field_0x8;  // getBounds()->x
    /* 0x0C */ f32 field_0xc;  // getBounds()->y
    /* 0x10 */ f32 field_0x10; // centre x
    /* 0x14 */ f32 field_0x14; // centre y
    /* 0x18 */ f32 field_0x18; // width (pane 0x28 - 0x20)
    /* 0x1C */ f32 field_0x1c; // height (pane 0x2C - 0x24)
    /* 0x20 */ s16 field_0x20;
    /* 0x22 */ s16 field_0x22;
    /* 0x24 */ s16 field_0x24;
    /* 0x26 */ s16 field_0x26;
    /* 0x28 */ u8 field_0x28;
}; // Size: 0x2C

#endif
