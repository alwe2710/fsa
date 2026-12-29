#ifndef GAME_GAMEVIEW_H
#define GAME_GAMEVIEW_H

// The stage/screen state of game/game_view_802D39B8.cpp: one instance, allocated
// with __nw__(0x13290, heap, 0) and built by its constructor fn_802DE64C in
// game/game_root_sub_04_80139BE8.cpp (0x8013A578-0x8013A594), stored at offset 0xC of the
// object gGameRoot_8053AAF8->0x4 points to; reach it with getGameView_802D6A9C(). 275 game
// units use it.
//
// "GameView_804A9950" is a provisional name carrying its vtable address
// (docs/PLAN.md, "Placeholder names"; it was GameView_802D6A9C, after the
// getter, until the vtable was found). The 10 x 10 grid below is the stage's
// screens: mScreenX_0x14/mScreenY_0x18 are the current column/row (both checked
// against [0, 10) by fn_802D8128 and stepped by stepScreen_802DCD1C's direction), and
// most per-screen tables are indexed [mScreenY_0x18][mScreenX_0x14]. mStage_0x4 and
// mLevel_0x8 select the stage: fn_802D8128 indexes the 16-byte rows of the
// string table lbl_804A9530 with them to build "d_map%s_%d%d_mmm_2_%d.szs",
// and the free predicates at the end (fn_802DEB58, ...) compare them with
// pairs such as (3, 1).
//
// Members: every export of game/game_view_802D39B8.cpp that other units call with
// the view in r3 (all of them pass getGameView_802D6A9C()'s result; several bodies
// ignore it and fetch the view again through gGameRoot_8053AAF8, said at each as
// "(this unused)"). Names stay dtk's placeholders; symbols.txt carries the
// mangled names these declarations produce, so a changed parameter type is a
// symbols.txt rename too (the return type is not part of the name).
// "N units" counts the other game units calling the function. "layer" is an
// actor layer (ActorBase_804A5770::mStage_0x4): the tables indexed by it fold
// layers 0-8 into slot 0 and layer n > 8 into n - 7 (the subfc/subfe/andc
// clamp). Parameter types beyond the register class (u8 for a plain stb, s32
// for a word) are the narrowest the asm shows; where a body only stores a
// byte, the callers' li/clrlwi do not distinguish u8 from bool.
//
// Owner: the shared-header owner (docs/COORDINATOR.md). Propose new fields
// as SHARED-EDITS, with the offset, access width and the function showing it.

#include "types.h"
#include "JSystem/JGeometry.h"

class GameView_804A9950 {
public:
    // fn_802DE64C (1 unit): stores the vtable, constructs the four TVec2f
    // arrays (__construct_array with TVec2f's empty 8-byte
    // constructor, __ct__Q29JGeometry8TVec2<f>Fv at 0x801546E4) and zeroes the words noted below.
    GameView_804A9950();

    // Virtual table at 0x804A9950: 4 slots. game_root_sub_04_80139BE8 calls 0xC
    // (0x8013A1D0), 0x10 (0x80139E2C) and 0x14 (0x80139CE8) through it; none
    // reads an argument.
    /* 0x08 */ virtual ~GameView_804A9950(); // fn_802DE604
    /* 0x0C */ virtual void vfunc_0xC();      // fn_802DD808, 0xDFC bytes
    // fn_802DD54C: copies field_0xf0[0] (negated when gGameRoot_8053AAF8->0x5C has
    // bit 1 set) to gGameRoot2_8053AB10->0x24 + 0x1DC and walks the players.
    /* 0x10 */ virtual void vfunc_0x10();
    /* 0x14 */ virtual void vfunc_0x14(); // fn_802DD548, empty

    // --- per-stage state ---
    // 0x330 bytes; called by vfunc_0x10. The time limit: while field_0x131f0
    // is 1 and nothing pauses the game, counts field_0xc4 down, with the
    // warnings at 1800 / 660 frames and the countdown from 300, and at 0
    // spawns the time-up actor ('TUTM', or 'TUGF' with gGameRoot_8053AAF8->0x7F
    // clear) at the camera.
    void fn_802D3A18();
    // 1 unit. field_0x131a8[index] = value (actor_manager_801F6058 reads the four words).
    void fn_802D39B8(s32 index, s32 value);
    // 1 unit. mScreenX_0x14 == field_0xc && mScreenY_0x18 == field_0x10.
    bool fn_802D39CC();
    // 1 unit (the spawner, into ActorBase_804A5770::field_0x170).
    // field_0x60[mScreenY_0x18][mScreenX_0x14]. s32: the spawner passes the result
    // on to its s32 setter without a clrlwi.
    s32 fn_802D39FC();
    // 0x990 bytes; this unit only (fn_802D9CD8, vfunc_0xC). Reads the map
    // CSV tables lbl_804A9710 / lbl_804A9830; r3 is the view.
    void fn_802D3D48();
    // 0x1DD0 bytes; this unit only (loadScreenTiles_802D8D50 passes 0 and 8-14). Rebuilds the
    // layer's slot list (field_0x131b8[layer], field_0x131df[layer] cleared first).
    void fn_802D4CCC(s32 layer);
    // 0x92C bytes; this unit only (fn_802D9CD8, restartStage_802DBD60, vfunc_0xC). Loads
    // the background ('bg_%s_*' from getStageBgName_802D9C4C) and object tile images and
    // palettes into the tile map; sets field_0x131f1 for the 'u' backgrounds.
    void fn_802D92F0();
    // 1 unit / 1 call. sprintf of "d_map%s_%d%d_mmm_2_%d.szs" (lbl_8046E7E8)
    // into field_0x1321a for the current screen and `layer`; returns it, or
    // NULL off the grid (0x802D8210).
    const char* fn_802D8128(s32 layer);
    // 1 unit. The same with the second name format (0x802D8228).
    const char* fn_802D8228(s32 layer);
    // 0xA28 bytes; this unit only. Spawns the current screen's actors from its
    // "d_enemy_map%s_%d%d.bin" records (11 bytes: tag, layer, cell x / y,
    // parameter), then 'TINK', 'LFGN', 'TBGN', 'SWDL' and the screen's 'LSTI' /
    // 'KEY0' slots; with reset, also clears the per-stage actor lists (and
    // lbl_8053AC30). flag is stored in field_0x131f6. Both are bools (clrlwi.).
    void spawnScreenActors_802D8328(bool reset, bool flag);
    // 0x5A0 bytes; this unit only. Loads the current screen's tile grids
    // ('M' + stage name resources, layers 0/1 and 8-22) and sets mVisibleBox and
    // the tile map's cell counts; with reload, first copies layers 0/1 to 4/5
    // (tested with clrlwi.; stepScreen_802DCD1C passes 1, the reload paths 0).
    void loadScreenTiles_802D8D50(bool reload);
    // 1 unit. Entry field_0x44 of the 16-entry table lbl_804A96D0, or the
    // .sdata2 default lbl_805410DC.
    const char* fn_802D9C1C();
    // 9 units. Entry field_0x40 of the 28-entry table lbl_804A9660, or
    // lbl_8054106C.
    const char* getStageBgName_802D9C4C();
    // 1 unit (this unused). lbl_804A9530[a][b] when gGameRoot_8053AAF8->0x7F == 1,
    // else lbl_80541128.
    const char* fn_802D9C7C(s32 a, s32 b);
    // 2 units. Calls fn_8030C85C on gGameRoot2_8053AB10->0x24 (this unused).
    void fn_802D9CB0();
    // 1 unit. 0x2E4 bytes; no arguments. Clears the per-screen bit and byte
    // tables, rebuilds the screen (fn_802D3D48, fn_802D92F0, loadScreenTiles_802D8D50,
    // spawnScreenActors_802D8328) and hands mVisibleBox to the camera and the tile map.
    void fn_802D9CD8();
    // 1 unit. field_0xc4 = 0x8CA0 if gGameRoot_8053AAF8->0x7F == 1, else 0x2A30.
    void fn_802D9FBC();
    // 1 unit. field_0x1c = a, field_0x20 = b.
    void fn_802D9FE8(s32 a, s32 b);
    // 18 units / 26 calls. field_0x24 = a, field_0x28 = b.
    void fn_802D9FF4(s32 a, s32 b);
    // 1 unit (this unused). gGameRoot2_8053AB10->0x24's byte at 0x1E8, like
    // isInTransition_802DCD0C. Returns the byte as is: the caller converts it to bool.
    u8 fn_802DA000();
    // 1 unit; no arguments. Enters the screen (field_0x24, field_0x28):
    // resets its state, rebuilds it (loadScreenTiles_802D8D50, spawnScreenActors_802D8328), places the
    // players and the camera and restarts the time limit.
    void fn_802DA010();
    // Inlined by fn_802DA010, resetStage_802DA8DC (with field_0x131f1-0x131f3 stored
    // between them), fn_802DB6F0 and fn_802DCE5C; no out-of-line copy
    // (game/game_view_802D39B8.cpp).
    inline void restartTimeLimit();
    inline void clearScreenState();
    // Inlined by resetStage_802DA8DC, restartStage_802DBD60 and vfunc_0xC; no out-of-line copy.
    inline void clearStageTables();
    inline void clearScreenBits();
    inline void clearSlots();
    inline void placePlayers();
    // Unless fn_802DA000() (returned as is, no clrlwi), moves the four players
    // 70 units against field_0x2c[0]'s direction (fn_80230498) and the first
    // 'OSIN' actor in state 2 with them.
    u8 fn_802DA630();
    // Steps the screen towards column field_0x1c (field_0x2c = (+-1, 0),
    // fn_802DEDFC); on success clears the screen (fn_802DCDF4), places the
    // players at lbl_8046E148 + mVisibleBox.i and restarts the time limit.
    void fn_802DA788();
    // 4 units. 0xE14 bytes; no arguments. Resets the whole stage state
    // (every per-screen table, the slot lists, the TVec2f slots) and enters
    // the screen (field_0x24, field_0x28) as fn_802DA010 does.
    void resetStage_802DA8DC();
    // 1 unit. 0x670 bytes; no arguments.
    void fn_802DB6F0();
    // 3 units / 6 calls. 0xFAC bytes; no arguments.
    void restartStage_802DBD60();
    // 31 units / 42 calls (this unused). gGameRoot2_8053AB10->0x24's byte at 0x1E8.
    u8 isInTransition_802DCD0C();
    // 2 units / 5 calls. Unless isInTransition_802DCD0C(), steps mScreenX_0x14 by the sign
    // of dir[0] or mScreenY_0x18 by that of dir[1], reloads the screen
    // (loadScreenTiles_802D8D50, spawnScreenActors_802D8328, setNextVisibleBox_8030C928 with &mVisibleBox); returns 0
    // or 1. Callers pass the address of a stack pair (lwz 0/4); const s32*
    // is a guess, a two-int struct passed by value would look the same.
    u8 stepScreen_802DCD1C(const s32* dir);
    // 1 unit. Clears the actors (fn_801F7CAC, setAllDefeated_801F6204), field_0x131de and
    // the effects (fn_8013C8CC), and field_0xc9; fn_802DA788 inlines it after a
    // fn_8038D454 call.
    void fn_802DCDF4();
    // 1 unit. The screen change of stepScreen_802DCD1C with dir read the same way
    // (lwz 0/4; the same guess); returns 0 or 1.
    u8 fn_802DCE5C(const s32* dir);
    // 1 unit. The same, after looking for a 'SDSM' actor; sets field_0xc8,
    // clears field_0xc9; returns 0 or 1. dir as in stepScreen_802DCD1C (a guess).
    u8 fn_802DD3D4(const s32* dir);

    // --- per-layer actor-id slots (field_0x2948) and their per-screen
    // 64-bit masks (field_0x1048) ---
    // 6 units / 20 calls (this unused). Bit `bit` of field_0x2d48[index]
    // (mask table lbl_8046E1CC): tests it (0 or 1), or sets it and returns 1.
    bool testOrSetBit_802D46D8(s32 index, u32 bit, bool set);
    // 1 unit. Puts id in the last free slot of the layer's list (searching
    // down from slot 0x3C in steps of 4); *outSlot = 15 - slot / 4 (stw
    // srawi 31 and the value: a sign-extended 64-bit store, hence s64),
    // *outMask = the screen's mask (u64 like fn_802D4874's; its signedness
    // is not visible).
    void fn_802D4768(s32 layer, u16 id, s64* outSlot, u64* outMask);
    // 2 units. Puts id in the first free slot; *outBit = 1 << slot, *outMask =
    // the screen's mask (two words each).
    void fn_802D4874(s32 layer, u16 id, u64* outBit, u64* outMask);
    // 3 units. Puts id in the first free slot and tests its bit in the
    // screen's mask; returns 0 or 1.
    bool fn_802D49A8(s32 layer, u16 id);
    // 3 units (this unused). The same lookup, reading through gGameRoot_8053AAF8.
    bool fn_802D4ADC(s32 layer, u16 id);
    // 4 units / 88 calls (this unused). The slot of id (cmplw against the
    // clrlwi 16 id) in the layer's list, or -1.
    s32 fn_802D4C10(s32 layer, u16 id);
    // 1 unit / 4 calls. The screen's mask for the layer (r3:r4);
    // fn_802D4768-fn_802D4ADC inline it.
    u64 getScreenLayerMask_802D7AC4(s32 layer);
    // 1 unit. The 4-bit field `slot` (bits 60 - slot * 4) of the screen's
    // mask: __shr2u, then the low word (callers clrlwi 16).
    s32 fn_802D7B34(s32 layer, s32 slot);
    // 2 units / 7 calls. Sets that 4-bit field to value. value is unsigned:
    // the body shifts it as a u64 with a zero high word (__shl2i(0, value)).
    void fn_802D7BE8(s32 layer, s32 slot, u32 value);
    // 4 units / 85 calls. Sets or clears bit `bit` (__shl2i(0, 1, bit)) of
    // the screen's mask; callers pass fn_802D4C10's slot.
    void setScreenMaskBit_802D7D00(s32 layer, s32 bit, bool set);

    // --- the per-screen TVec2f slots at 0x13068-0x131A8 ---
    // The vectors are passed by value: every caller builds one, word-copies
    // it to a second stack slot and passes that slot's address, which is
    // GC/2.6's by-value copy of a TVec2f.
    // 1 unit / 13 calls. Frees the slot whose id (field_0x13188) is id and
    // whose field_0x13148 equals pos (within epsilon).
    void fn_802D6C10(JGeometry::TVec2f pos, u32 id);
    // 1 unit / 9 calls. Returns 1 when a slot already holds (b, id) (b within
    // epsilon of field_0x13148); otherwise fills the first slot whose
    // field_0x13128 is -1 with a, b, value and id and returns 0.
    BOOL fn_802D6D70(JGeometry::TVec2f a, JGeometry::TVec2f b, s32 value, u32 id);
    // 1 unit / 3 calls. With add, puts (key, pos, value) into the first free
    // slot of field_0x13068 / field_0x13088 / field_0x130c8 (shifting the
    // list when full); else removes the entry matching key (bits 0xF80
    // ignored), pos (within epsilon) and value, shifting the rest down.
    void fn_802D6F38(u32 key, JGeometry::TVec2f pos, s32 value, bool add);

    // --- bit tables (bit = index into an array of u32, 32 per word) ---
    // 2 units. Tests / sets or clears a bit of field_0xfd68[row][col].
    bool fn_802D6AC4(s32 bit);
    void fn_802D6B24(s32 bit, bool set);
    // 1 unit / 2 units (this unused in fn_802D72BC). field_0x12fe8.
    bool fn_802D72BC(s32 bit);
    void fn_802D7310(s32 bit, bool set);
    // 1 unit each. field_0x12f68.
    bool fn_802D7384(s32 bit);
    void fn_802D73CC(s32 bit, bool set);
    // 4 units / 1 unit. Tests / sets a bit of field_0x6768[row][col].
    bool fn_802D75BC(s32 bit);
    void fn_802D7618(s32 bit);
    // 1 unit / 2 units. Tests / sets a bit of field_0x3548[row][col]; with
    // count, fn_802D7704 also increments field_0x6748[layer].
    bool fn_802D76A8(s32 bit);
    void fn_802D7704(s32 bit, bool count, s32 layer);
    // 1 unit. With flag, increments field_0x6748[layer].
    void fn_802D766C(bool flag, s32 layer);
    // 2 units (this unused). Tests / sets or clears a bit of field_0x174.
    bool fn_802D7888(s32 bit);
    void fn_802D78B4(s32 bit, bool set);
    // 2 units (this unused). The 64-bit mask at field_0x3c8 + index * 0x320
    // (index clrlwi 24): tests / sets or clears bit `bit`.
    bool fn_802D7E5C(u8 index, s32 bit);
    void fn_802D7EB0(u8 index, s32 bit, bool set);
    // 6 units / 18 calls. Tests bit `bit` of field_0x348[mStage_0x4][mLevel_0x8]
    // (the word read through gGameRoot_8053AAF8, the stage from this).
    bool fn_802D7F40(s32 bit);
    // 4 units. Sets or clears it.
    void fn_802D7F84(s32 bit, bool set);
    // 46 units / 103 calls. Tests bit `bit` of field_0x178[row][col]
    // (ActorBase_804A5770::isScreenFlagSet_0x34 passes getScreenFlagBit_0x3C()).
    bool isScreenFlagSet_802D800C(s32 bit);
    // 44 units / 126 calls. With set: sets the bit, increments
    // field_0x308[bit] (saturating at 0xFF) and stores value in
    // field_0x328[bit]; else clears the bit and stores 0xFF there.
    // ActorBase_804A5770::setScreenFlag_0x30 passes (getScreenFlagBit_0x3C(), set, value).
    void setSwitchBit_802D8050(s32 bit, bool set, u8 value);
    // 1 unit (this unused). field_0x308[index] (lbz). An int: ActorBase's
    // getScreenFlagCount_0x38 returns it without the clrlwi a u8 return would need.
    s32 fn_802D7E04(s32 index);
    // 2 units (this unused). field_0x328[index] (lbz). An int: its callers
    // store it with stw and compare it with cmpw, no clrlwi.
    s32 fn_802D7E1C(s32 index);
    // 1 unit (this unused). Increments field_0x308[index] below 0xFF.
    void fn_802D7E34(s32 index);

    // --- bytes and halfwords of the 0x131B8 block ---
    // 1 unit / 8 units. Byte `index` (0-255) of field_0x9968[row][col]: get
    // (0 out of range) / set.
    u8 fn_802D7544(s32 index);
    void fn_802D7584(s32 index, u8 value);
    // 1 unit (this unused). field_0x131b8[index] &= bits ^ 0xFF. bits is a
    // u16 like its siblings': act_view_mode passes li 0x3000 (0x802E0538)
    // and the body xori's it without the clrlwi a u8 would need.
    void fn_802D7790(s32 index, u16 bits);
    // 2 units / 4 calls (this unused). field_0x131b8[index] |= bits.
    void fn_802D77BC(s32 index, u16 bits);
    // 1 unit (this unused). field_0x131b8[index] = value.
    void fn_802D77E4(s32 index, u16 value);
    // 3 units / 12 calls. field_0x131b8[index] & bits, as 0 or 1.
    bool testLayerFlags_802D7804(s32 index, u16 bits);
    // field_0x131b8[index] & bits: tu_80301CD0 fillRecordHeader_803085A4 inlines it (the index
    // is computed before getGameView, then add / lhz).
    u16 getBits(s32 index, u16 bits) { return field_0x131b8[index] & bits; }
    // 6 units (this unused). field_0x131d8[index] = value for index 0-3.
    void fn_802D7844(u8 value, s32 index);
    // Plain setters (this unused; the callers' li or clrlwi decide nothing).
    void fn_802D6AAC(u8 value); // 2 units: field_0x131f9
    void fn_802D6BC8(u8 value); // 2 units: field_0x131f4
    void fn_802D6BE0(u8 value); // 1 unit: field_0x131f3
    void fn_802D6BF8(u8 value); // 1 unit / 8 calls: field_0x131f2
    void fn_802D752C(u8 value); // 1 unit: field_0x131ef
    void fn_802D782C(u8 value); // 1 unit / 83 calls: field_0x131de
    void fn_802D7870(u16 value); // 2 units: field_0x131dc
    u16 get_0x131dc() const { return field_0x131dc; }
    void fn_802D790C(u8 value); // 1 unit: field_0x171
    void fn_802D7920(u8 value); // 1 unit: field_0x170
    void fn_802D7934(s32 value); // 1 unit: field_0x5c
    // 23 units / 35 calls (this unused). Sets field_0x131f0 from flag, the
    // current save file (lbl_8050EC80.getCurrentFile() byte 0x5C or 0x5D,
    // game/save_data_803B8C74.h) and gGameRoot_8053AAF8's bytes 0x7E/0x7F. flag is u8, not bool:
    // inlined in restartTimeLimit, (byte == 1) is narrowed with extrwi 8 and
    // compared with 1 again (cntlzw, extrwi, cmplwi), which a bool folds away.
    void fn_802D7440(u8 flag);
    // 1 unit (this unused). field_0x5c ? field_0x5c - 1 : field_0x58.
    s32 fn_802D7948();
    // 3 units (this unused). field_0x34 = value; below 0x11 also clears
    // field_0x1328c.
    void fn_802D7970(s32 value);
    // 2 units. If field_0x1327c[index] is 0 and field_0x1324c[index] still
    // has its initial value, stores (a, b, c) in field_0x1324c/0x1325c/0x1326c
    // [index] and sets field_0x1327c[index].
    void fn_802D79A4(s32 index, f32 a, f32 b, f32 c);
    // 32 units / 54 calls. field_0xf0[index].x = max(.x, b), .y = max(.y, a)
    // (f2 goes to +0, f1 to +4); unless flag, raises all 16 to the scaled
    // pair as well.
    void fn_802D79E8(s32 index, f32 a, f32 b, bool flag);

    /* 0x00000 vtable */
    s32 getStage() const { return mStage_0x4; }
    s32 getScreenX() const { return mScreenX_0x14; }
    s32 getScreenY() const { return mScreenY_0x18; }
    const JGeometry::TBox2f& getVisibleBox() const { return mVisibleBox; }
    s32 getLevel() const { return mLevel_0x8; }
    /* 0x00004 */ s32 mStage_0x4; // stage (see the top comment); 21 units read it
    /* 0x00008 */ s32 mLevel_0x8; // level within the stage; 20 units read it
    /* 0x0000C */ s32 field_0xc;
    /* 0x00010 */ s32 field_0x10;
    /* 0x00014 */ s32 mScreenX_0x14; // current screen column, 0-9 (zeroed by the constructor)
    /* 0x00018 */ s32 mScreenY_0x18; // current screen row, 0-9 (zeroed by the constructor)
    /* 0x0001C */ s32 field_0x1c;
    /* 0x00020 */ s32 field_0x20;
    /* 0x00024 */ s32 field_0x24;
    /* 0x00028 */ s32 field_0x28;
    // The screen step fn_802DA788 passes to fn_802DEDFC: (1, 0) or (-1, 0);
    // fn_802DA630 tests [0] > 0.
    /* 0x0002C */ s32 field_0x2c[2];
    /* 0x00034 */ s32 field_0x34; // fn_802D7970; 3 units read it
    /* 0x00038 */ s32 field_0x38;
    /* 0x0003C */ s32 field_0x3c;
    /* 0x00040 */ s32 field_0x40; // index into lbl_804A9660 (getStageBgName_802D9C4C)
    /* 0x00044 */ s32 field_0x44; // index into lbl_804A96D0 (fn_802D9C1C)
    /* 0x00048 */ s32 field_0x48;
    /* 0x0004C */ s32 field_0x4c;
    /* 0x00050 */ s32 field_0x50;
    /* 0x00054 */ s32 field_0x54;
    /* 0x00058 */ s32 field_0x58;
    /* 0x0005C */ s32 field_0x5c;
    /* 0x00060 */ u8 field_0x60[10][10]; // per screen (fn_802D39FC, fn_802DE764)
    /* 0x000C4 */ s32 field_0xc4; // fn_802D9FBC
    /* 0x000C8 */ u8 field_0xc8; // set by fn_802DD3D4
    /* 0x000C9 */ u8 field_0xc9; // cleared by fn_802DCDF4 and fn_802DD3D4; act_sandstorm reads it
    // The visible area in top-down coordinates (x, y - z): 58 units take its
    // address (e.g. setNextVisibleBox_8030C928(cam, &mVisibleBox) in stepScreen_802DCD1C) or copy
    // it word by word; ActorBase_804A5770's destructor lets an emitter
    // inside it run out instead of deleting it.
    /* 0x000CC */ JGeometry::TBox2f mVisibleBox;
    // A second box, used for actor layers 8 and up (0x801F165C); the
    // constructor sets its four floats.
    /* 0x000DC */ JGeometry::TBox2f field_0xdc;
    /* 0x000EC */ s32 field_0xec;
    /* 0x000F0 */ JGeometry::TVec2f field_0xf0[16]; // fn_802D79E8, vfunc_0x10
    /* 0x00170 */ u8 field_0x170; // fn_802D7920; 21 units read it
    /* 0x00171 */ u8 field_0x171; // fn_802D790C; 21 units read it
    /* 0x00174 */ u32 field_0x174; // bits: fn_802D7888 / fn_802D78B4
    /* 0x00178 */ u32 field_0x178[10][10]; // bits per screen: isScreenFlagSet_802D800C / setSwitchBit_802D8050
    /* 0x00308 */ u8 field_0x308[0x20]; // counters per bit: setSwitchBit_802D8050, fn_802D7E04
    /* 0x00328 */ u8 field_0x328[0x20]; // values per bit: setSwitchBit_802D8050, fn_802D7E1C
    /* 0x00348 */ u32 field_0x348[8][4]; // bits per (stage, level): fn_802D7F40
    // Four 64-bit masks per screen: fn_802DEE2C clears [0..3][row][col]
    // (0x3C8, 0x6E8, 0xA08, 0xD28 + row * 0x50 + col * 8); fn_802D7E5C /
    // fn_802D7EB0 use the first screen's of [index].
    /* 0x003C8 */ u64 field_0x3c8[4][10][10];
    // Per screen and layer slot (the folded layer, as field_0x2948): every
    // access adds 0x1048 + slot * 8 (getScreenLayerMask_802D7AC4, setScreenMaskBit_802D7D00), and the
    // array ends where field_0x2948 starts.
    /* 0x01048 */ u64 field_0x1048[10][10][8];
    /* 0x02948 */ u16 field_0x2948[8][0x40]; // actor ids per layer slot (fn_802D4C10)
    /* 0x02D48 */ u32 field_0x2d48[4][0x80]; // bits (testOrSetBit_802D46D8)
    /* 0x03548 */ u32 field_0x3548[10][10][32]; // bits per screen (fn_802D76A8)
    /* 0x06748 */ s32 field_0x6748[8]; // counters per layer slot (fn_802D766C)
    /* 0x06768 */ u32 field_0x6768[10][10][32]; // bits per screen (fn_802D75BC)
    /* 0x09968 */ u8 field_0x9968[10][10][0x100]; // bytes per screen (fn_802D7544)
    /* 0x0FD68 */ u32 field_0xfd68[10][10][32]; // bits per screen (fn_802D6AC4)
    /* 0x12F68 */ u32 field_0x12f68[0x20]; // bits (fn_802D7384)
    /* 0x12FE8 */ u32 field_0x12fe8[0x20]; // bits (fn_802D72BC)
    /* 0x13068 */ u32 field_0x13068[8]; // keys (fn_802D6F38)
    /* 0x13088 */ JGeometry::TVec2f field_0x13088[8];
    /* 0x130C8 */ u32 field_0x130c8[8]; // values, -1 when free (fn_802D6F38 compares them with cmplw)
    /* 0x130E8 */ JGeometry::TVec2f field_0x130e8[8]; // fn_802D6D70's a
    /* 0x13128 */ u32 field_0x13128[8]; // fn_802D6D70's value, -1 when free (compared with addis/cmplwi like field_0x130c8)
    /* 0x13148 */ JGeometry::TVec2f field_0x13148[8]; // fn_802D6D70's b
    /* 0x13188 */ u32 field_0x13188[8]; // ids, -1 when free
    /* 0x131A8 */ s32 field_0x131a8[4]; // fn_802D39B8; read by actor_manager_801F6058
    /* 0x131B8 */ u16 field_0x131b8[0x10]; // bits (fn_802D77BC, testLayerFlags_802D7804)
    /* 0x131D8 */ u8 field_0x131d8[4]; // fn_802D7844
    /* 0x131DC */ u16 field_0x131dc; // fn_802D7870; gba_window_80432638 reads it
    // fn_802D782C; lbz in act_bg_rewrite_check_switch, stb in 8 more places
    // in game/game_view_802D39B8.cpp.
    /* 0x131DE */ u8 field_0x131de;
    /* 0x131DF */ u8 field_0x131df[0x131EF - 0x131DF];
    /* 0x131EF */ u8 field_0x131ef; // fn_802D752C; 2 units read it
    /* 0x131F0 */ u8 field_0x131f0; // fn_802D7440; tu_80301CD0 reads it
    /* 0x131F1 */ u8 field_0x131f1; // read by effect_system_8013C5C8 (spawnEmitter_8013CC50) and tu_8022461C
    /* 0x131F2 */ u8 field_0x131f2; // fn_802D6BF8; 5 units read it
    /* 0x131F3 */ u8 field_0x131f3; // fn_802D6BE0
    /* 0x131F4 */ u8 field_0x131f4; // fn_802D6BC8
    /* 0x131F5 */ u8 field_0x131f5; // act_torch reads it
    /* 0x131F6 */ u8 field_0x131f6; // act_player_start_position reads it
    /* 0x131F7 */ u8 field_0x131f7; // zeroed by the constructor; collect_screen_8044C7F0
    /* 0x131F8 */ u8 field_0x131f8; // zeroed by the constructor; collect_screen_8044C7F0
    /* 0x131F9 */ u8 field_0x131f9; // fn_802D6AAC; 5 units read it
    /* 0x131FA */ char field_0x131fa[0x1321A - 0x131FA]; // fn_802D8228's name buffer
    /* 0x1321A */ char field_0x1321a[0x1323C - 0x1321A]; // fn_802D8128's name buffer
    // Per player (index 0-3): vfunc_0x10 converts [i] to an int for the
    // player's fn_8023CC5C (0x802DD61C) and steps an entry by field_0x1324c's,
    // clamping it at 0 (0x802DD774); vfunc_0xC zeroes all four with
    // field_0x1324c-0x1327c (0x802DE470).
    /* 0x1323C */ f32 field_0x1323c[4];
    /* 0x1324C */ f32 field_0x1324c[4]; // fn_802D79A4
    /* 0x1325C */ f32 field_0x1325c[4];
    /* 0x1326C */ f32 field_0x1326c[4];
    /* 0x1327C */ u8 field_0x1327c[4];
    /* 0x13280 */ JGeometry::TVec3f field_0x13280; // stored by act_shovel_old_timer
    /* 0x1328C */ s32 field_0x1328c; // fn_802D7970; act_temple_bti_display, game_root_80134C04

    void setDigPos(JGeometry::TVec3f pos) {
        field_0x13280.x = pos.x;
        field_0x13280.y = pos.y;
        field_0x13280.z = pos.z;
    }
}; // Size: 0x13290

// gGameRoot_8053AAF8->0x4->0xC (game/game_view_802D39B8.cpp; 265 units).
extern "C" GameView_804A9950* getGameView_802D6A9C(void);

// Free functions of game/game_view_802D39B8.cpp: no view argument (callers leave r3
// unset). Each returns 0 or 1 from the stage numbers of getGameView_802D6A9C() (the
// view's mStage_0x4 / mLevel_0x8), and returns 0 at once when
// gGameRoot_8053AAF8->0x7F is 0, except where said.
//
// Defined in game/game_view_802D39B8.cpp (C++ linkage, renamed in symbols.txt).
// 8 units. Reads lbl_80529DEC's words 0x118 and 0x11C only.
bool fn_802DE814(void);
// 19 units. Stage (2, 3) or (7, 1); with 0x7F clear, lbl_80529DEC's 0x12C +
// 0x128 * 4 is 1 or 6.
bool fn_802DE9A0(void);
// 3 units. Stage (7, 0) or (7, 2); with 0x7F clear, lbl_80529DEC's 0x12C +
// 0x128 * 4 is 4 or 9.
bool fn_802DEABC(void);

// 2 units. (mStage_0x4, mLevel_0x8) == (stage, level) and
// field_0x60[row][col] == value.
bool fn_802DE764(s32 stage, s32 level, s32 value);
// 4 units. Stage (0, 0).
bool fn_802DE7CC(void);
// 1 unit. Stage (4, 0) or (7, 2).
bool fn_802DE93C(void);
// 21 units. Stage (3, 1).
bool fn_802DEB58(void);
// 10 units. Stage (9, 3), or stage 13 and up.
bool fn_802DEBA0(void);
// 9 units. Stage (8, 3).
bool fn_802DEBF8(void);
// 0 callers found. Forwards to the view's fn_802DCE5C.
u8 fn_802DEDFC(const s32* dir);

// 1 unit. Stage (6, 0), (6, 1) or (6, 3).
bool fn_802DEA34(void);

// Called by resetStage_802DA8DC, restartStage_802DBD60 and vfunc_0xC with r3 unset. Clears the
// four 64-bit masks per screen (field_0x3c8) of every screen.
void fn_802DEE2C(void);

#endif
