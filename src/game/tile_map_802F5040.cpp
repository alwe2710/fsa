#include "game/GameAudio.h"
#include "JSystem/JMath/JMath.h"
#include "std/math.h"
#include "game/GameGlobals.h"
#include "game/Map.h"
#include "dolphin/gx.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "JSystem/JUtility/TColor.h"
#include "JSystem/JKernel/JKRHeap.h"
#include <stdio.h>
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRDecomp.h"
#include "dolphin/os.h"
#include "game/Camera.h"
#include "game/GameMode.h"
#include "game/Player.h"
#include "JSystem/JUtility/JUTVideo.h"
#include "game/tu_8030AE84.h"

// The Dolphin SDK's indexed vertex writes (GXVert.h's GXPosition1x16 /
// GXColor1x16 / GXTexCoord1x16), which libs/sdk's GXVert.h lacks: added there
// they renumber the @NNN objects of the generator's sinit units, so they stay
// here, the only game user (fn_802FC268).
static inline void GXPosition1x16(const u16 x) { GXWGFifo.u16 = x; }
static inline void GXColor1x16(const u16 x) { GXWGFifo.u16 = x; }
static inline void GXTexCoord1x16(const u16 x) { GXWGFifo.u16 = x; }

// The palettes of fn_802FF798's 16 colour-index textures per layer.
static const GXTlut lbl_8046F940[16] = {
    GX_TLUT0, GX_TLUT1, GX_TLUT2,  GX_TLUT3,  GX_TLUT4,  GX_TLUT5,  GX_TLUT6,  GX_TLUT7,
    GX_TLUT8, GX_TLUT9, GX_TLUT10, GX_TLUT11, GX_TLUT12, GX_TLUT13, GX_TLUT14, GX_TLUT15,
};

// The TEV register colours of the sprite and tile GX setups (the user of each
// in the comment). File-scope objects: they come before the unit's literal
// pool in .sdata2 (a function's own constants are pooled in first-use order,
// after the floats of fn_802F5040), and the two white ones are separate.
static const GXColor lbl_805414E8 = {0xFF, 0xFF, 0xFF, 0xFF}; // fn_802FC80C, TEVREG2
static const GXColor lbl_805414EC = {0x00, 0x00, 0x00, 0xFF}; // drawPlayerPanel_802FB69C, TEVREG0
static const GXColor lbl_805414F0 = {0x00, 0x00, 0x00, 0x7E}; // fn_802FAC10, TEVREG0
static const GXColor lbl_805414F4 = {0xFF, 0xFF, 0xFF, 0xFF}; // fn_802F8F0C, TEVREG0

// The draw offset of a sprite with params at pos: field_0x1c / field_0x1d
// in 0x400 / 0x80 units, one step up (0x1c + 1, 0x1d - 1) for a raised sprite
// (the map's field_0xe461, params' field_0x20, above the ground) below step 1.
// fn_802F5040 and drawSobSprite_802F86CC inline it; both read the map through
// gGameRoot2_8053AB10, also in the member.
static inline f32 getDrawOffset(const SpriteParams_801F5AE0* params, const JGeometry::TVec3f* pos) {
    u8 raised = gGameRoot2_8053AB10->field_0x20->field_0xe461;
    if (raised) {
        raised = params->field_0x20;
    }
    if (raised) {
        raised = pos->z > 0.0f;
    }
    s32 a = params->field_0x1c;
    s32 b = params->field_0x1d;
    if (raised && a < 1) {
        a++;
        b--;
    }
    return (a << 10) + (b << 7);
}

// One GBA OAM entry (attributes 0-2 and the affine halfword) as drawSobSprite_802F86CC
// unpacks the 6-byte little-endian entries of a "SOB " frame; the bit fields
// in the GBA's order (big-endian bit fields, so the first is the high bits).
struct SpriteObj_802F86CC {
    /* 0x0 */ u16 mY : 8;
    u16 mAffine : 2;
    u16 mMode : 2;
    u16 mMosaic : 1;
    u16 mColor256 : 1;
    u16 mShape : 2;
    /* 0x2 */ u16 mX : 9;
    u16 mAffineIndex : 3;
    u16 mHFlip : 1;
    u16 mVFlip : 1;
    u16 mSize : 2;
    /* 0x4 */ u16 mTile : 10;
    u16 mPriority : 2;
    u16 mPalette : 4;
    /* 0x6 */ u16 mAffineParam;
}; // Size: 0x8

// A 6-byte entry of a "SOB " frame: the GBA OAM attributes 0-2 as stored
// (little-endian halfwords, so each byte's fields from the high bits down).
// The packed bytes are read with shifts and masks, not bit fields: bit-field
// allocation order is the compiler's choice (MWCC fills a byte from its high
// bits, clang from its low bits), and this layout is file data.
struct SobObj_802F86CC {
    /* 0x0 */ u8 mY;
    /* 0x1 */ u8 mAttr0High; // shape:2 color256:1 mosaic:1 mode:2 affine:2
    /* 0x2 */ u8 mX;
    /* 0x3 */ u8 mAttr1High; // size:2 vflip:1 hflip:1 affineIndex:3, then bit 8
                             // of x (copied from mX's bit 7 instead: sign extension)
    /* 0x4 */ u8 mTileLow;
    /* 0x5 */ u8 mAttr2High; // palette:4 priority:2 tileHigh:2

    u32 shape() const { return (mAttr0High >> 6) & 3; }
    u32 color256() const { return (mAttr0High >> 5) & 1; }
    u32 mosaic() const { return (mAttr0High >> 4) & 1; }
    u32 mode() const { return (mAttr0High >> 2) & 3; }
    u32 affine() const { return mAttr0High & 3; }
    u32 size() const { return (mAttr1High >> 6) & 3; }
    u32 vflip() const { return (mAttr1High >> 5) & 1; }
    u32 hflip() const { return (mAttr1High >> 4) & 1; }
    u32 affineIndex() const { return (mAttr1High >> 1) & 7; }
    u32 palette() const { return (mAttr2High >> 4) & 0xF; }
    u32 priority() const { return (mAttr2High >> 2) & 3; }
    u32 tileHigh() const { return mAttr2High & 3; }
}; // Size: 0x6

// One 5-bit colour channel times scale plus offset, clamped to 0-31
// (loadSpritePalette_802F93F4's channel adjustment, inlined for r, g and b).
// scale / offset are parameters (callers pass 1.0f, 0.0f): the original keeps the
// fmadds, which constants in the body would fold away.
static inline u8 adjustChannel(s32 value, f32 scale, f32 offset) {
    s32 result = value * scale + offset;
    if (result < 0) {
        result = 0;
    } else if (result > 31) {
        result = 31;
    }
    return result;
}

// A palette entry with its channels adjusted, rotated when swap is set.
static inline u16 loadColor(const u8* src, bool swap) {
    u16 color = (src[0] << 8) | src[1];
    if (color & 0x8000) {
        u8 r = adjustChannel((color >> 10) & 0x1F, 1.0f, 0.0f);
        u8 g = adjustChannel((color >> 5) & 0x1F, 1.0f, 0.0f);
        u8 b = adjustChannel(color & 0x1F, 1.0f, 0.0f);
        if (swap) {
            color = 0x8000 | (b << 10) | (r << 5) | g;
        } else {
            color = 0x8000 | (r << 10) | (g << 5) | b;
        }
    }
    return color;
}

// One shade of fn_802FA3FC's stage tables (0x28 bytes): drawn on every tile
// whose code is mTile, at the tile's corner + (mX, mY): kind 0 the
// parallelogram of 96 * mU and 96 * mV from there, kind 1 the quad of
// 24 * mV either side stretched by 64 * mU, kind 2 that plus one stretched by
// -4 * mU. mMore: the next entry is for the same tile.
struct TileShade_802FA3FC {
    /* 0x00 */ u16 mTile;
    /* 0x02 */ u16 field_0x2[4]; // two more tile codes in some entries (0x36A / 0x37B, 0x36C / 0x37D); not read here
    /* 0x0A */ u8 mMore;
    /* 0x0B */ u8 mAlpha;
    /* 0x0C */ f32 mX;
    /* 0x10 */ f32 mY;
    /* 0x14 */ s32 mKind;
    /* 0x18 */ f32 mU[2];
    /* 0x20 */ f32 mV[2];
}; // Size: 0x28

// Forward declarations.
void fn_802F5040(const JGeometry::TVec3f* pos, SpriteParams_801F5AE0* params, JGeometry::TVec3f* out);

IntRect_803004C0::IntRect_803004C0() {}

TimedSpriteEffect_803003AC::TimedSpriteEffect_803003AC() {}

cls_803003A8::cls_803003A8() {}

QueuedSprite_8030029C::QueuedSprite_8030029C() {}

TileMap_804AA858::TileMap_804AA858(JKRHeap* heap) {
    heap->getTotalFreeSize();
    for (s32 i = 0; i < 2; i++) {
        mTileImages_0x4[i] = new (heap, 0x20) u8[0x8000];
    }
    for (s32 i = 0; i < 3; i++) {
        mTilePalettesRaw_0xc[i] = new (heap, 0x20) u8[0x200];
        mTilePalettes_0x18[i] = new (heap, 0x20) u8[0x200];
    }
    mTileDefs_0x24 = new (heap, 0x20) u16[0x1000];
    for (s32 i = 0; i < 4; i++) {
        mLayerGrid[i] = new (heap, 0x20) u16[0x1000];
        mLayerGrid2[i] = new (heap, 0x20) u16[0x1000];
    }
    for (s32 i = 0; i < 16; i++) {
        field_0x48[i] = new (heap, 0x20) u16[0x1000];
    }
    for (s32 i = 0; i < 4; i++) {
        mSpriteImages_0x88[i] = new (heap, 0x20) u8[0x8000];
    }
    for (s32 i = 0; i < 12; i++) {
        mSpritePalettesRaw_0x98[i] = new (heap, 0x20) u8[0x200];
        mSpritePalettes_0xc8[i] = new (heap, 0x20) u8[0x200];
    }
    mDecodeBuf_0xf8 = new (heap, 0x20) u8[0x8000];
    for (s32 i = 0; i < 2; i++) {
        mHeightGrid_0x100[i] = new (heap, 0) JGeometry::TVec3f[65][65];
        mHeightGridColors_0x108[i] = new (heap, 0) JUtility::TColor[65 * 65];
    }
    mTileTexCoords_0x110 = new (heap, 0) JGeometry::TVec2f[0x1000];
    for (s32 i = 0; i < 4; i++) {
        field_0x11c[i] = new (heap, 0) cls_804AA858Sub11C;
    }
    for (s32 i = 0; i < 10; i++) {
        char name[32];
        sprintf(name, "filter%d.bti", i == 0 ? 1 : i);
        mFilterTex_0xe428[i] = new (heap, 0) JUTTexture(
            (ResTIMG*)gGameRoot_8053AAF8->field_0xa4->getResource('????', name), 0);
    }
    mCircleTex_0xe454 = new (heap, 0) JUTTexture(
        (ResTIMG*)gGameRoot_8053AAF8->field_0xa4->getResource('????', "circle2.bti"), 0);
    field_0xfc = new (heap, 0) GbaWindow_804B1668();
    mAnimTileData_0x238c = new (heap, 0x20) u8[0x100];
}

// Frees what the constructor allocated, in reverse order. Only the first four
// mSpritePalettesRaw_0x98 / mSpritePalettes_0xc8 buffers are freed (in the loop of field_0x88).
TileMap_804AA858::~TileMap_804AA858() {
    delete mCircleTex_0xe454;
    for (s32 i = 9; i >= 0; i--) {
        delete mFilterTex_0xe428[i];
    }
    for (s32 i = 3; i >= 0; i--) {
        delete field_0x11c[i];
    }
    delete[] mTileTexCoords_0x110;
    for (s32 i = 1; i >= 0; i--) {
        delete[] mHeightGridColors_0x108[i];
        delete[] mHeightGrid_0x100[i];
    }
    delete[] mDecodeBuf_0xf8;
    for (s32 i = 3; i >= 0; i--) {
        delete[] mSpritePalettes_0xc8[i];
        delete[] mSpritePalettesRaw_0x98[i];
        delete[] mSpriteImages_0x88[i];
    }
    for (s32 i = 15; i >= 0; i--) {
        delete[] field_0x48[i];
    }
    for (s32 i = 3; i >= 0; i--) {
        delete[] mLayerGrid2[i];
        delete[] mLayerGrid[i];
    }
    delete[] mTileDefs_0x24;
    for (s32 i = 2; i >= 0; i--) {
        delete[] mTilePalettes_0x18[i];
        delete[] mTilePalettesRaw_0xc[i];
    }
    for (s32 i = 1; i >= 0; i--) {
        delete[] mTileImages_0x4[i];
    }
    delete field_0xfc;
    field_0xfc = NULL;
    delete mAnimTileData_0x238c;
}

void TileMap_804AA858::fn_802FF798() {
    for (s32 i = 0; i < 4; i++) {
        mLayerVisible_0x235c[i] = 0;
        mLayer2Visible_0x2360[i] = 0;
    }
    mDrawSprites_0x2364 = 0;
    field_0x2365 = 1;
    mLayerOrigin_0x2368.x = mLayerOrigin_0x2368.y = mLayerOrigin_0x2368.z = 0.0f;
    mLayer2Origin_0x2374.x = mLayer2Origin_0x2374.y = mLayer2Origin_0x2374.z = 0.0f;
    mHeightGridCellsX_0x2380 = 0x40;
    mHeightGridCellsY_0x2384 = 0x40;
    for (int i = 0; i < 0x100; i++) {
        mFadeSprites_0x2398[i].mTimer = 0;
    }
    field_0xbf98 = 0;
    mHeightGridIndex_0x2388 = 0;
    for (int i = 0; i < 16; i++) {
        mHeightGridEffects_0xbf9c[i].mKind = 0;
    }
    for (s32 y = 0; y < 0x40; y++) {
        f32 v = 0.001953125f * (8.0f * y + 0.501f);
        for (s32 x = 0; x < 0x10; x++) {
            s32 index = y * 16 + x;
            mTileTexCoords_0x110[index].x = 0.0078125f * (8.0f * x + 0.501f);
            mTileTexCoords_0x110[index].y = v;
            mTileTexCoords_0x110[index + 0x400].x = 0.05453125f + mTileTexCoords_0x110[index].x;
            mTileTexCoords_0x110[index + 0x400].y = mTileTexCoords_0x110[index].y;
            mTileTexCoords_0x110[index + 0x800].x = mTileTexCoords_0x110[index].x;
            mTileTexCoords_0x110[index + 0x800].y = 0.013632813f + mTileTexCoords_0x110[index].y;
            mTileTexCoords_0x110[index + 0xC00].x = 0.05453125f + mTileTexCoords_0x110[index].x;
            mTileTexCoords_0x110[index + 0xC00].y = 0.013632813f + mTileTexCoords_0x110[index].y;
        }
    }
    mHeightGridEffectNum_0xc21c = 0;
    mQueuedSpriteNum_0xd320 = 0;
    mLateQueuedSpriteNum_0xe424 = 0;
    fn_802FDDD4();
    for (s32 i = 0; i < 4; i++) {
        field_0x12c[i] = 0;
        field_0x138[i] = 0;
        field_0x148[i] = 0;
        field_0x14c[i] = 0;
        field_0x210[i] = 0;
        field_0x1d0[i].set((i & 1) ? JUTVideo::getManager()->getFbWidth() - 0x60 : 0x18,
                           (i & 2) ? JUTVideo::getManager()->getEfbHeight() - 0x90 : 0x48, 0x48, 0x48);
        field_0x217[i] = 0;
    }
    field_0x216 = 0;
    field_0x214 = 0;
    field_0x215 = 0;
    field_0x22c = -1;
    field_0x230 = -1;
    field_0x234 = 0;
    mUseScreenRect_0x248 = 0;
    mUseFilterTex_0xe450 = 1;
    field_0xe451 = 1;
    field_0xe458 = 1.8f;
    field_0xe45c = -0.25f;
    mAnimTileFrame_0x2390 = 0;
    mAnimTileTimer_0x2394 = 0;
    field_0xe461 = 1;
    for (s32 i = 0; i < 3; i++) {
        for (s32 j = 0; j < 4; j++) {
            for (s32 k = 0; k < 16; k++) {
                GXInitTlutObj(&mSpriteTluts_0x25c[i][j][k], mSpritePalettes_0xc8[i * 4 + j] + k * 0x20, GX_TL_RGB5A3, 16);
                GXInitTexObjCI(&mSpriteTexObjs_0xb5c[i][j][k], mSpriteImages_0x88[j], 0x100, 0x100, GX_TF_C4, GX_CLAMP,
                               GX_CLAMP, GX_FALSE, lbl_8046F940[k]);
            }
        }
    }
}

void TileMap_804AA858::fn_802FF568() {
    fn_802FDDD4();
    if (isGameModeSet() == true) {
        fn_802FCE74();
    }
    for (s32 i = 0; i < 0x100; i++) {
        if (mFadeSprites_0x2398[i].mTimer > 0) {
            mFadeSprites_0x2398[i].mTimer--;
        }
    }
    field_0xbf98 = 1;
    field_0xe461 = 1;
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i)) {
                // gba_connect_error_window_80441A1C reads these 2-bit per-player fields the same way.
                u32 mode = (gGameRoot_8053AAF8->field_0x83 >> (i * 2)) & 3;
                if (mode == 2) {
                    field_0xe461 = 0;
                    break;
                }
            }
        }
    }
}

void TileMap_804AA858::fn_802FF548() {
    fn_802FF798();
}

// The mQueuedSprites_0xc220 queue's copy of drawQueuedSprites_802FF2D8 (the counter is
// coloured before the strength-reduced pointer, as in an inlined loop).
static inline void drawQueuedSprites_802FF3F0(TileMap_804AA858* self) {
    for (s32 i = 0; i < self->mQueuedSpriteNum_0xd320; i++) {
        QueuedSprite_8030029C* sprite = &self->mQueuedSprites_0xc220[i];
        if (sprite->mRes != NULL) {
            self->drawSobSprite_802F86CC(&sprite->mPos, sprite->mRes, sprite->mFrame, &sprite->mParams, 1.0f, 1.0f);
        } else if (sprite->mImage != NULL) {
            self->drawTimgImage_802F745C(&sprite->mPos, sprite->mImage, &sprite->mParams);
        } else if (sprite->field_0x18 != NULL) {
            self->drawBlockMap_802F6CF4(&sprite->mPos, sprite->field_0x18, &sprite->mParams);
        }
    }
    self->mQueuedSpriteNum_0xd320 = 0;
}

// The full-screen rect differs in register allocation only (r0/r3-r5).
// FIXME: 98.90 %, regalloc-only; behaviour clean.
void TileMap_804AA858::fn_802FF3F0() {
    if (mUseScreenRect_0x248 && mScreenRect_0x24c.f.x != 0) {
        gGameRoot2_8053AB10->field_0x24->mScreenRect_0x144 = mScreenRect_0x24c;
    } else {
        JGeometry::TBox2<u32> rect;
        rect.i.set(0, 0);
        rect.f.set(JUTVideo::getManager()->getFbWidth(), JUTVideo::getManager()->getEfbHeight());
        gGameRoot2_8053AB10->field_0x24->mScreenRect_0x144 = rect;
    }
    fn_802FC80C();
    drawQueuedSprites_802FF3F0(this);
}

void TileMap_804AA858::fn_802FF3B0() {
    if (field_0xe451 != 0 && gGameRoot_8053AAF8->field_0x4 != NULL) {
        fn_802FA3FC();
    }
}

static inline void drawQueuedSprites_802FF2D8(TileMap_804AA858* self) {
    for (s32 i = 0; i < self->mLateQueuedSpriteNum_0xe424; i++) {
        QueuedSprite_8030029C* sprite = &self->mLateQueuedSprites_0xd324[i];
        if (sprite->mRes != NULL) {
            self->drawSobSprite_802F86CC(&sprite->mPos, sprite->mRes, sprite->mFrame, &sprite->mParams, 1.0f, 1.0f);
        } else if (sprite->mImage != NULL) {
            self->drawTimgImage_802F745C(&sprite->mPos, sprite->mImage, &sprite->mParams);
        } else if (sprite->field_0x18 != NULL) {
            self->drawBlockMap_802F6CF4(&sprite->mPos, sprite->field_0x18, &sprite->mParams);
        }
    }
    self->mLateQueuedSpriteNum_0xe424 = 0;
}

void TileMap_804AA858::fn_802FF2D8() {
    drawQueuedSprites_802FF2D8(this);
    fn_802FEE68();
}

inline bool TileMap_804AA858::drawActivePlayerPanels() {
    bool window = false;
    for (s32 i = 0; i < 4; i++) {
        if (field_0x148[i] == 0 || gGameRoot_8053AAF8->field_0x4c == 12) {
            continue;
        }
        if (field_0x214) {
            s32 owner = field_0x230;
            if (i == owner || owner == -1) {
                field_0xfc->fn_80432750(owner == -1, field_0x21c.field_0x0, field_0x21c.field_0x4, field_0x21c.field_0x8, field_0x21c.field_0xc);
                window = true;
            }
        }
        s32 count = 0;
        s32 alpha = 0xFF;
        s32 link = fn_80301D30(i);
        if (link == 1) {
            count = lbl_8053ACF0[i] / 2;
        } else if (fn_80301D30(i) == 2) {
            if (lbl_8053AD30->fn_8030A364(getPlayerInputSlot_8030AAF4(i)) || lbl_80506D88[i] == lbl_80506D98[i]) {
                alpha = (0x10 - lbl_8053ACF0[i]) << 4;
                if (alpha > 0xFF) {
                    alpha = 0xFF;
                }
            }
        }
        drawPlayerPanel_802FB69C(i, field_0x11c[i], &field_0x150[i], &field_0x190[i], field_0x210[i], count, alpha);
    }
    return window;
}

// FIXME: 97.36 %, different + reloc-name; behaviour clean.
// Scheduling and registers only: the original keeps i, the flag,
// the lbl_8053ACF0 pointer and the three per-player pointers in r22-r29 (ours
// r24-r31, one pointer induction fewer) and loads field_0x210[i] before
// field_0x11c[i] for the drawPlayerPanel_802FB69C call.
// Draws the panels of the players whose field_0x148 byte is set (not in
// screen mode 12), each after field_0xfc's window when it belongs to that
// player (field_0x230, -1 for all); a player in state 1 of fn_80301D30
// passes a count, one in state 2 fades in by its lbl_8053ACF0 counter.
void TileMap_804AA858::drawPlayerPanels_802FF0EC() {
    if (drawActivePlayerPanels()) {
        field_0xfc->fn_80432638();
    }
    field_0xbf98 = 0;
}

// Draws the mFadeSprites_0x2398 effects, last first: params' alphas fade with the
// time left, and an effect with a scale shrinks from it to 1 (its matrix is
// a scaled copy for the draw).
void TileMap_804AA858::fn_802FEE68() {
    for (int i = 0xFF; i >= 0; i--) {
        TimedSpriteEffect_803003AC* effect = &mFadeSprites_0x2398[i];
        if (effect->mTimer > 0) {
            f32 t = (f32)effect->mTimer / (f32)effect->mDuration;
            effect->mParams.field_0x10.r = effect->mColor.r;
            effect->mParams.field_0x10.g = effect->mColor.g;
            effect->mParams.field_0x10.b = effect->mColor.b;
            effect->mParams.field_0x10.a = effect->mColor.a * t;
            effect->mParams.field_0x14.r = effect->mAddColor.r;
            effect->mParams.field_0x14.g = effect->mAddColor.g;
            effect->mParams.field_0x14.b = effect->mAddColor.b;
            effect->mParams.field_0x14.a = effect->mAddColor.a * t;
            MtxP mtx;
            Mtx m;
            if (effect->mScale != 1.0f) {
                JMath::gekko_ps_copy12(m, effect->mParams.mMtx);
                mtx = effect->mParams.mMtx;
                f32 scale = effect->mScale - (effect->mScale - 1.0f) * t;
                m[0][0] *= scale;
                m[1][0] *= scale;
                m[2][0] *= scale;
                m[0][1] *= scale;
                m[1][1] *= scale;
                m[2][1] *= scale;
                m[0][2] *= scale;
                m[1][2] *= scale;
                m[2][2] *= scale;
                m[0][3] *= scale;
                m[1][3] *= scale;
                m[2][3] *= scale;
                effect->mParams.mMtx = m;
            }
            if (effect->mRes != NULL) {
                drawSobSprite_802F86CC(&effect->mPos, effect->mRes, effect->mFrame, &effect->mParams, 1.0f, 1.0f);
            } else if (effect->mImage != NULL) {
                drawTimgImage_802F745C(&effect->mPos, effect->mImage, &effect->mParams);
            } else if (effect->field_0x24 != NULL) {
                drawBlockMap_802F6CF4(&effect->mPos, effect->field_0x24, &effect->mParams);
            }
            if (effect->mScale != 1.0f) {
                effect->mParams.mMtx = mtx;
            }
        }
    }
}

// Per frame: flips to the other mHeightGrid_0x100 / mHeightGridColors_0x108 grid, flattens it,
// lets each active mHeightGridEffects_0xbf9c effect deform its heights (1: a dip, 2: an
// expanding ring wave, 3: a wake pushed along field_0x1c, 5: a bump, 6: a
// crater that starts a ring at timer 290), counts the effects down, then
// shades each grid point from its slopes and flushes both grids.
// FIXME: 94.72 %, missing/extra; behaviour near.
void TileMap_804AA858::fn_802FDDD4() {
    mHeightGridIndex_0x2388++;
    if (mHeightGridIndex_0x2388 >= 2) {
        mHeightGridIndex_0x2388 = 0;
    }
    JGeometry::TVec3f* p = *mHeightGrid_0x100[mHeightGridIndex_0x2388];
    s32 x;
    s32 y;
    for (y = 0; y <= mHeightGridCellsY_0x2384; y++) {
        f32 fy = 8.0f * y;
        for (x = 0; x <= mHeightGridCellsX_0x2380; x++) {
            p->set(8.0f * x, fy, 0.0f);
            p++;
        }
    }

    mHeightGridEffectNum_0xc21c = 0;
    for (s32 i = 0; i < 16; i++) {
        cls_803003A8* slot = &mHeightGridEffects_0xbf9c[i];
        if (slot->mKind == 0) {
            continue;
        }
        JGeometry::TVec3f d;
        d.sub(slot->mPos, mLayerOrigin_0x2368);
        p = mHeightGrid_0x100[mHeightGridIndex_0x2388][1];
        switch (slot->mKind) {
        case 2: {
            f32 t = slot->mTimer / 60.0f;
            f32 r = 96.0f * slot->field_0x14;
            f32 amp = 0.25f * (slot->field_0x18 * t);
            f32 radius = 4.0f * ((1.0f - t) * r);
            f32 inner = radius - r;
            f32 outer = r + radius;
            if (inner > 0.0f) {
                inner *= inner;
            }
            outer *= outer;
            for (y = 1; y < mHeightGridCellsY_0x2384; y++) {
                p++;
                for (x = 1; x < mHeightGridCellsX_0x2380; x++) {
                    JGeometry::TVec3f q(p->x, p->y, 0.0f);
                    JGeometry::TVec3f e;
                    e.sub(d, q);
                    f32 distSq = e.squared();
                    f32 dist = distSq;
                    if (inner < distSq && outer > distSq) {
                        if (distSq > 0.0f) {
                            dist = JMAFastSqrtNewton(distSq);
                        }
                        f32 w = r - JMAAbs(dist - radius);
                        p->z += w * amp * -JMath::sincosTable_.cosDegree(180.0f * w / 96.0f);
                    }
                    p++;
                }
                p++;
            }
            break;
        }
        case 1: {
            f32 t = JMAFastSqrtNewton(slot->mTimer / 5.0f);
            f32 r = 48.0f * slot->field_0x14;
            f32 h = 8.0f * (slot->field_0x18 * t);
            f32 k = 180.0f / r;
            f32 radiusSq = r * r;
            for (y = 1; y < mHeightGridCellsY_0x2384; y++) {
                p++;
                for (x = 1; x < mHeightGridCellsX_0x2380; x++) {
                    JGeometry::TVec3f q(p->x, p->y, 0.0f);
                    JGeometry::TVec3f e;
                    e.sub(d, q);
                    f32 dist = e.squared();
                    if (dist < radiusSq) {
                        dist = JMAFastSqrtNewton(dist);
                        p->z += h * (-1.0f - JMath::sincosTable_.cosDegree(k * dist));
                    }
                    p++;
                }
                p++;
            }
            break;
        }
        case 3: {
            f32 t = slot->mTimer / 18.0f;
            f32 s = 3000.0f * JMAFastSqrtNewton(1.0f - t);
            f32 amp = 0.7f * (t * (t * (slot->field_0x18 * JMath::sincosTable_.sinDegree(s))));
            if (amp < 0.0f) {
                amp *= 0.5f;
            }
            f32 width = 40.0f * slot->field_0x14;
            f32 k = 180.0f / width;
            JGeometry::TVec3f up(0.0f, 0.0f, 1.0f);
            f32 length = 2.0f * width;
            JGeometry::TVec3f side;
            side.cross(slot->field_0x1c, up);
            side.normalize();
            JGeometry::TVec3f origin1;
            origin1.set(d);
            JGeometry::TVec3f dir1;
            dir1.set(slot->field_0x1c);
            JGeometry::TVec3f origin2;
            origin2.set(d);
            JGeometry::TVec3f dir2;
            dir2.set(side);
            for (y = 1; y < mHeightGridCellsY_0x2384; y++) {
                p++;
                for (x = 1; x < mHeightGridCellsX_0x2380; x++) {
                    JGeometry::TVec3f q(p->x, p->y, 0.0f);
                    JGeometry::TVec3f e;
                    e.sub(q, d);
                    if (e.dot(slot->field_0x1c) > 0.0f) {
                        JGeometry::TVec3f v1;
                        v1.sub(q, origin1);
                        f32 dd1 = dir1.squared();
                        f32 dv1 = dir1.dot(v1);
                        f32 dist1 = JGeometry::TUtil<f32>::sqrt((dd1 * v1.squared() - dv1 * dv1) / dd1);
                        if (dist1 < width) {
                            JGeometry::TVec3f v2;
                            v2.sub(q, origin2);
                            f32 dd2 = dir2.squared();
                            f32 dv2 = dir2.dot(v2);
                            f32 dist2 = JGeometry::TUtil<f32>::sqrt((dd2 * v2.squared() - dv2 * dv2) / dd2);
                            if (dist2 < length) {
                                JGeometry::TVec3f push;
                                push.set(slot->field_0x1c);
                                push.scale(amp * ((length - dist2) *
                                                  (1.0f + JMath::sincosTable_.cosDegree(dist1 * k))));
                                p->add(push);
                            }
                        }
                    }
                    p++;
                }
                p++;
            }
            break;
        }
        case 5: {
            f32 r = 36.0f * slot->field_0x14;
            f32 k = 180.0f / r;
            f32 h = 8.0f * slot->field_0x18;
            f32 radiusSq = r * r;
            for (y = 1; y < mHeightGridCellsY_0x2384; y++) {
                p++;
                for (x = 1; x < mHeightGridCellsX_0x2380; x++) {
                    JGeometry::TVec3f q(p->x, p->y, 0.0f);
                    JGeometry::TVec3f e;
                    e.sub(d, q);
                    f32 dist = e.squared();
                    if (dist < radiusSq) {
                        dist = JMAFastSqrtNewton(dist);
                        p->z += h * (1.0f + JMath::sincosTable_.cosDegree(k * dist));
                    }
                    p++;
                }
                p++;
            }
            break;
        }
        case 6: {
            f32 t = JMAFastSqrtNewton(slot->mTimer / 300.0f);
            f32 r = 128.0f * slot->field_0x14;
            f32 k = 90.0f / r;
            f32 h = 32.0f * (slot->field_0x18 * t);
            f32 innerR = 0.6f * r;
            f32 outerR = 0.8f * r;
            f32 radiusSq = r * r;
            f32 innerSq = innerR * innerR;
            f32 outerSq = outerR * outerR;
            f32 h2 = 0.2f * h;
            for (y = 1; y < mHeightGridCellsY_0x2384; y++) {
                p++;
                for (x = 1; x < mHeightGridCellsX_0x2380; x++) {
                    JGeometry::TVec3f q(p->x, p->y, 0.0f);
                    JGeometry::TVec3f e;
                    e.sub(d, q);
                    f32 dist = e.squared();
                    if (dist < radiusSq) {
                        if (dist < innerSq) {
                            dist = JMAFastSqrtNewton(dist);
                            p->z += h * -JMath::sincosTable_.cosDegree(k * (1.6666666f * dist));
                        } else if (dist > outerSq) {
                            dist = JMAFastSqrtNewton(dist);
                            p->z += h2 * (0.5f * (1.0f + JMath::sincosTable_.cosDegree(k * (10.0f * (dist - outerR)))));
                        } else {
                            dist = JMAFastSqrtNewton(dist);
                            p->z += h2 * JMath::sincosTable_.sinDegree(k * (5.0f * (dist - innerR)));
                        }
                    }
                    p++;
                }
                p++;
            }
            if (slot->mTimer == 290) {
                startHeightGridEffect_802F601C(&slot->mPos, 2, NULL, 1.0f, 1.0f);
            }
            break;
        }
        }
        mHeightGridEffectNum_0xc21c++;
        slot->mTimer--;
        if (slot->mTimer == 0) {
            slot->mKind = 0;
        }
    }

    p = *mHeightGrid_0x100[mHeightGridIndex_0x2388];
    JUtility::TColor* c = mHeightGridColors_0x108[mHeightGridIndex_0x2388];
    for (y = 0; y <= mHeightGridCellsY_0x2384; y++) {
        if (y == 0) {
            for (x = 0; x <= mHeightGridCellsX_0x2380; x++) {
                c->set(0x80, 0x80, 0x80, 0x80);
                p++;
                c++;
            }
        } else {
            for (x = 0; x <= mHeightGridCellsX_0x2380; x++) {
                if (x == 0) {
                    c->set(0x80, 0x80, 0x80, 0x80);
                } else {
                    f32 slope = 0.5f * ((p->z - p[-1].z) + (p->z - (p - mHeightGridCellsX_0x2380)[-1].z));
                    if (slope >= 0.1f || slope <= -0.1f) {
                        f32 shade = (1.0f + slope) / JMAFastSqrtNewton(2.0f * (slope * slope + 1.0f)) -
                                    0.70710677f;
                        if (shade > 0.0f) {
                            shade *= 2.0f;
                        }
                        f32 v = 56.0f * shade + 128.0f;
                        u8 grey = v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v);
                        c->set(grey, grey, grey, 0x80);
                    } else {
                        c->set(0x80, 0x80, 0x80, 0x80);
                    }
                }
                p++;
                c++;
            }
        }
    }
    DCStoreRange(mHeightGrid_0x100[mHeightGridIndex_0x2388], 0x1081 * sizeof(JGeometry::TVec3f));
    DCStoreRange(mHeightGridColors_0x108[mHeightGridIndex_0x2388], 0x1081 * sizeof(JUtility::TColor));
}

// Per frame: counts each player's field_0x138 up to 40 while its field_0x12c
// flag is set (sound 0x52 when a counted player starts, 0x53 when it drops),
// scales the panels by the sine of the counts and places the views
// (field_0x150 / field_0x190, the field_0x21c window); then every 10 frames
// copies the next of the four 0x40-byte blocks of mAnimTileData_0x238c to
// field_0x4[1] + 0x200.
// Still differs: in the loop's second rectangle the original reads field_0x88
// and one field_0x80 with a plain offset and the other field_0x80 indexed
// (ours both indexed); it keeps separate zero registers around the sine loop;
// registers and stack slots follow. The original converts 240.0f / 160.0f at
// run time (fctiwz, hoisted before the loop), so they are float variables
// there, not literals at the stores.
// FIXME: 85.93 %, missing/extra + reloc-name; behaviour near.
void TileMap_804AA858::fn_802FCE74() {
    static const s16 lbl_8046F980[10] = {0, -119, 0, 123, -119, 123, -119, 0, 123, 0};
    static const s16 lbl_8046F994[10] = {0, -107, -107, -107, 0, 0, 70, 70, 70, 0};
    static const s16 lbl_8046F9A8[2][9] = {
        {0, -119, 0, 123, -119, 123, -119, 0, 123},
        {0, -195, 0, 210, -195, 210, -195, 0, 210},
    };
    static const s16 lbl_8046F9CC[2][9] = {
        {0, -107, -107, -107, 0, 0, 70, 70, 70},
        {0, -163, -163, -163, 0, 0, 123, 123, 123},
    };
    f32 screenW = 240.0f;
    f32 screenH = 160.0f;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (field_0x12c[i] && !field_0x216 && field_0x230 == field_0x22c) {
            if (field_0x138[i] < 40) {
                field_0x138[i]++;
                u32 type = gGameRoot_8053AAF8->field_0x83 >> (i * 2) & 3;
                if (((type == 2 && i == 0) || (type == 1 && i == field_0x230)) && !field_0x215) {
                    gAudioMgr_8053AF80->playSystemSound_80458880(0x52, -1);
                    field_0x215 = 1;
                }
            }
        } else if (field_0x138[i] > 0) {
            field_0x138[i]--;
            if (field_0x215 == 1) {
                if (gGameRoot_8053AAF8->field_0x4c != 10 && gGameRoot_8053AAF8->field_0x4c != 12) {
                    gAudioMgr_8053AF80->playSystemSound_80458880(0x53, -1);
                }
                field_0x215 = 0;
            }
        }
        field_0x12c[i] = 0;
    }
    field_0x216 = 0;
    if (field_0x230 == -1 && field_0x22c != -1) {
        u32 type = gGameRoot_8053AAF8->field_0x83 >> (field_0x22c * 2) & 3;
        if (type == 1) {
            field_0x138[field_0x22c] = 0;
        }
    }
    if (field_0x230 == -1 || field_0x138[field_0x230] <= 0) {
        s32 next = field_0x22c;
        if (next == -1 || field_0x138[next] <= 0) {
            field_0x230 = next;
        }
    }
    field_0x22c = -1;
    mUseScreenRect_0x248 = 0;
    field_0x214 = 0;

    f32 scaleX[4];
    f32 scaleY[4];
    for (i = 0; i < 4; i++) {
        f32 t = 0.05f * (field_0x138[i] - 20);
        if (0.0f >= t) {
            t = 0.0f;
        }
        scaleX[i] = JMath::sincosTable_.sinDegree(90.0f * t);
        field_0x148[i] = 0;
        field_0x14c[i] = 0;
        scaleY[i] = scaleX[i];
        field_0x210[i] = 0;
    }

    if (gGameRoot_8053AAF8->field_0x7e) {
        for (i = 0; i < 4; i++) {
            if (field_0x138[i] > 0) {
                if (field_0x230 == i) {
                    s32 player = getRepresentativePlayer_8022EA0C(i);
                    Vec screen;
                    JGeometry::TVec3f pos;
                    if (getPlayerDestLayer_8023E10C(player) < 8) {
                        pos.set(*fn_8023E214(player));
                    } else {
                        pos.set(*getPlayerLastTvPos_8023E32C(player));
                    }
                    gGameRoot2_8053AB10->field_0x24->worldToScreen_8030C5F0(&pos, false, false, &screen);
                    f32 offX = pos.x - 512.0f * (s32)(pos.x * (1.0f / 512.0f)) < 256.0f ? -1.0f : 0.0f;
                    f32 offY = pos.y - 384.0f * (s32)(pos.y * (1.0f / 384.0f)) < 192.0f ? -1.0f : 0.0f;

                    f32 height = field_0xfc->getField_0x78();
                    f32 width = field_0xfc->getField_0x70();
                    s32 h = height * scaleY[i];
                    s32 w = width * scaleX[i];
                    field_0x214 = 1;
                    s32 dy = ((s32)height - h) >> 1;
                    s32 dx = ((s32)width - w) >> 1;
                    f32 x = scaleX[i] * (lbl_8046F980[field_0x234] + (dx + field_0xfc->getField_0x40().x));
                    f32 y = scaleY[i] * (lbl_8046F994[field_0x234] + (dy + field_0xfc->getField_0x40().y));
                    field_0x21c.set((w * offX + screen.x) * (1.0f - scaleX[i]) + x,
                                    (h * offY + screen.y) * (1.0f - scaleY[i]) + y, w, h);

                    height = field_0xfc->getField_0x88();
                    width = field_0xfc->getField_0x80();
                    h = scaleY[i] * height;
                    w = scaleX[i] * width;
                    field_0x148[i] = 1;
                    field_0x150[i].set(0, 0, screenW, screenH);
                    dy = ((s32)height - h) >> 1;
                    dx = ((s32)width - w) >> 1;
                    x = scaleX[i] * (lbl_8046F980[field_0x234] + (dx + field_0xfc->getField_0x58().x));
                    y = scaleY[i] * (lbl_8046F994[field_0x234] + (dy + field_0xfc->getField_0x58().y));
                    field_0x190[i].set((w * offX + screen.x) * (1.0f - scaleX[i]) + x,
                                       (h * offY + screen.y) * (1.0f - scaleY[i]) + y, w, h);
                    field_0x210[i] = 1;
                } else if (!field_0x217[i]) {
                    cls_804AA858Sub11CEntry* mark = &field_0x11c[i]->f.mEntries[lbl_80506DD8[i]];
                    s32 markX = (mark->mXLow | mark->mXHigh << 8) - 24;
                    s32 markY = mark->mY - 32;
                    markX = markX <= 0 ? 0 : markX;
                    markY = markY <= 0 ? 0 : markY;
                    s32 right = markX + 48 > 240 ? 240 : markX + 48;
                    s32 bottom = markY + 40 > 160 ? 160 : markY + 40;
                    field_0x148[i] = 1;
                    field_0x14c[i] = 1;
                    field_0x150[i].set(right - 48, bottom - 40, 48, 48);
                    s32 fullH = field_0x1d0[i].field_0xc;
                    s32 fullW = field_0x1d0[i].field_0x8;
                    s32 h = fullH * scaleY[i];
                    s32 w = fullW * scaleX[i];
                    field_0x190[i].set(((fullW - w) >> 1) + field_0x1d0[i].field_0x0,
                                       ((fullH - h) >> 1) + field_0x1d0[i].field_0x4, w, h);
                }
            }
            field_0x217[i] = 0;
        }
    } else if (field_0x138[0] > 0 && !fn_8022C8EC(0)) {
        s32 player = getRepresentativePlayer_8022EA0C(0);
        Vec screen;
        JGeometry::TVec3f pos;
        if (getPlayerDestLayer_8023E10C(player) < 8) {
            pos.set(*fn_8023E214(player));
        } else {
            pos.set(*getPlayerLastTvPos_8023E32C(player));
        }
        gGameRoot2_8053AB10->field_0x24->worldToScreen_8030C5F0(&pos, false, false, &screen);
        f32 offX = pos.x - 512.0f * (s32)(pos.x * (1.0f / 512.0f)) < 256.0f ? -1.0f : 0.0f;
        f32 offY = pos.y - 384.0f * (s32)(pos.y * (1.0f / 384.0f)) < 192.0f ? -1.0f : 0.0f;
        field_0xfc->fn_80433718();

        f32 width = field_0xfc->field_0x70[field_0xfc->field_0xa4];
        f32 height = field_0xfc->field_0x78[field_0xfc->field_0xa4];
        s32 w = scaleX[0] * width;
        s32 h = scaleY[0] * height;
        field_0x214 = 1;
        s32 dx = ((s32)width - w) >> 1;
        s32 dy = ((s32)height - h) >> 1;
        u16 frame = 0;
        if (isGameModeSet()) {
            frame = field_0xfc->field_0x9e;
        }
        Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
        if (!camera->mFocusOverride_0x7f4) {
            camera->mShowWholeArea_0x7f5 = 1;
        }
        const JGeometry::TVec3f& pos40 = field_0xfc->field_0x40[field_0xfc->field_0xa4];
        f32 x = dx + pos40.x + lbl_8046F9A8[field_0xfc->field_0xa4][frame];
        f32 y = dy + pos40.y + lbl_8046F9CC[field_0xfc->field_0xa4][frame];
        field_0x21c.set((1.0f - scaleX[0]) * (w * offX + screen.x) + scaleX[0] * x,
                        (1.0f - scaleY[0]) * (h * offY + screen.y) + scaleY[0] * y, w, h);

        width = field_0xfc->field_0x80[field_0xfc->field_0xa4];
        height = field_0xfc->field_0x88[field_0xfc->field_0xa4];
        w = scaleX[0] * width;
        h = scaleY[0] * height;
        field_0x148[0] = 1;
        field_0x150[0].set(0, 0, screenW, screenH);
        dx = ((s32)width - w) >> 1;
        dy = ((s32)height - h) >> 1;
        const JGeometry::TVec3f& pos58 = field_0xfc->field_0x58[field_0xfc->field_0xa4];
        x = dx + pos58.x + lbl_8046F9A8[field_0xfc->field_0xa4][frame];
        y = dy + pos58.y + lbl_8046F9CC[field_0xfc->field_0xa4][frame];
        field_0x190[0].set((1.0f - scaleX[0]) * (w * offX + screen.x) + scaleX[0] * x,
                           (1.0f - scaleY[0]) * (h * offY + screen.y) + scaleY[0] * y, w, h);
        field_0x210[0] = 1;
    }

    if (field_0x214) {
        field_0xfc->fn_80432AF8();
    } else {
        GbaWindow_804B1668* sub = field_0xfc;
        sub->field_0xa0 = 0xFFFF;
        sub->field_0xa4 = 0;
    }
    mAnimTileTimer_0x2394++;
    if (mAnimTileTimer_0x2394 >= 10) {
        mAnimTileTimer_0x2394 = 0;
        mAnimTileFrame_0x2390++;
        if (mAnimTileFrame_0x2390 >= 4) {
            mAnimTileFrame_0x2390 = 0;
        }
        u8* src = mAnimTileData_0x238c + mAnimTileFrame_0x2390 * 0x40;
        u8* dst = mTileImages_0x4[1] + 0x200;
        for (int j = 0; j < 0x40; j++) {
            *dst++ = *src++;
        }
    }
}

// Draws the tile layers: indexed f32 positions / RGBA8 colours of the
// mHeightGridIndex_0x2388 height grid and the texture coordinates of mTileTexCoords_0x110, the
// tile texture times the vertex colour; with mUseFilterTex_0xe450 set, three more TEV
// stages put the player's mFilterTex_0xe428 texture over it. Then each layer whose
// mLayerVisible_0x235c / mLayer2Visible_0x2360 byte is set (layers 0-3 at mLayerOrigin_0x2368, 4-7 at
// mLayer2Origin_0x2374), and with field_0x2365 layer 0 a second time as pass 8.
void TileMap_804AA858::fn_802FC80C() {
    gGameRoot2_8053AB10->fn_8013B1E8();
    gGameRoot2_8053AB10->fn_8013B438();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_POS, mHeightGrid_0x100[mHeightGridIndex_0x2388], sizeof(JGeometry::TVec3f));
    GXSetArray(GX_VA_CLR0, mHeightGridColors_0x108[mHeightGridIndex_0x2388], sizeof(JUtility::TColor));
    GXSetArray(GX_VA_TEX0, mTileTexCoords_0x110, sizeof(JGeometry::TVec2f));
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(2);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_TEXC);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_RASA, GX_CA_TEXA);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevDirect(GX_TEVSTAGE0);
    if (mUseFilterTex_0xe450) {
        s32 player;
        if (isGameModeSet() && gGameRoot_8053AAF8->field_0x4 != NULL) {
            player = getGameView_802D6A9C()->field_0x50;
        } else {
            player = 0;
        }
        mFilterTex_0xe428[player]->load(GX_TEXMAP1);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevDirect(GX_TEVSTAGE1);
        GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_ONE, GX_CC_C0, GX_CC_CPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevDirect(GX_TEVSTAGE2);
        GXSetTevColor(GX_TEVREG1, lbl_805414E8);
        GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_A1, GX_CC_APREV, GX_CC_CPREV, GX_CC_C0);
        GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_COMP_R8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevDirect(GX_TEVSTAGE3);
        GXSetNumTevStages(4);
    } else {
        GXSetNumTevStages(1);
    }
    GXSetNumIndStages(0);
    GXInvalidateVtxCache();
    GXSetCullMode(GX_CULL_NONE);
    for (s32 i = 0; i <= 8; i++) {
        if (i < 4 && mLayerVisible_0x235c[i]) {
            if (i == 0 && field_0x2365) {
                GXSetAlphaCompare(GX_EQUAL, 0xFF, GX_AOP_OR, GX_NEVER, 0);
                GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
            } else {
                GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
                GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
            }
            fn_802FC268(&mLayerOrigin_0x2368, i, mLayerGrid[i]);
        } else if (i >= 4 && i < 8 && mLayer2Visible_0x2360[i - 4]) {
            GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
            fn_802FC268(&mLayer2Origin_0x2374, i - 4, mLayerGrid2[i - 4]);
        } else if (field_0x2365 && i == 8 && mLayerVisible_0x235c[0]) {
            GXSetAlphaCompare(GX_LESS, 0xFF, GX_AOP_AND, GX_GREATER, 0);
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
            fn_802FC268(&mLayerOrigin_0x2368, 0, mLayerGrid[0]);
        }
    }
}

// FIXME: 99.20 %, regalloc-only; behaviour clean.
// Only register allocation differs in the draw loop's quad emission.
// Draws the tile grid `grid` of `layer` (2 x 2 blocks of 16 x 16 tiles, up to
// the mHeightGridCellsX_0x2380 x mHeightGridCellsY_0x2384 cells of the height grid) at origin, raised
// by (layer - 0.5) * 1024 in y and z, one palette at a time (field_0x18[0]):
// each tile's 2 x 2 entries of field_0x24 are quads on the 65-wide height grid
// vertices (position and colour indices), with mTileTexCoords_0x110's corner texture
// coordinates (the entry's tile and flips) and the screen position / 128.
// fn_802FC80C sets up the vertex format.
void TileMap_804AA858::fn_802FC268(const JGeometry::TVec3f* origin, s32 layer, u16* grid) {
    s32 j;
    static const GXTlut lbl_8046F9F0[16] = {
        GX_TLUT0, GX_TLUT1, GX_TLUT2,  GX_TLUT3,  GX_TLUT4,  GX_TLUT5,  GX_TLUT6,  GX_TLUT7,
        GX_TLUT8, GX_TLUT9, GX_TLUT10, GX_TLUT11, GX_TLUT12, GX_TLUT13, GX_TLUT14, GX_TLUT15,
    };
    JGeometry::TVec3f pos(*origin);
    f32 offset = 1024.0f * (layer - 0.5f);
    pos.y += offset;
    pos.z += offset;
    Mtx m;
    PSMTXTrans(m, pos.x, pos.y, pos.z);
    gGameRoot2_8053AB10->fn_8013B3CC(m);
    GXTlutObj tluts[16];
    for (int i = 0; i < 16; i++) {
        GXInitTlutObj(&tluts[i], mTilePalettes_0x18[0] + i * 0x20, GX_TL_RGB5A3, 16);
        GXLoadTlut(&tluts[i], lbl_8046F9F0[i]);
    }
    s32 counts[16];
    for (int i = 0; i < 16; i++) {
        counts[i] = 0;
    }
    for (int by = 0; by < 2; by++) {
        for (int bx = 0; bx < 2; bx++) {
            s32 block = by * 2 + bx;
            for (int y = 0; y < 16 && by * 16 + y < mHeightGridCellsY_0x2384 / 2; y++) {
                for (int x = 0; x < 16 && bx * 16 + x < mHeightGridCellsX_0x2380 / 2; x++) {
                    u16 tile = grid[(block * 16 + y) * 16 + x];
                    if (tile != 0) {
                        for (j = 0; j < 2; j++) {
                            for (int i = 0; i < 2; i++) {
                                counts[(mTileDefs_0x24[tile * 4 + j * 2 + i] >> 12) & 0xF]++;
                            }
                        }
                    }
                }
            }
        }
    }
    GXTexObj tex;
    for (int palette = 0; palette < 16; palette++) {
        if (counts[palette] <= 0) {
            continue;
        }
        GXInitTexObjCI(&tex, mTileImages_0x4[0], 0x80, 0x200, GX_TF_C4, GX_CLAMP, GX_CLAMP, GX_FALSE,
                       lbl_8046F9F0[palette]);
        GXLoadTexObj(&tex, GX_TEXMAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, counts[palette] * 4);
        for (int by = 0; by < 2; by++) {
            for (int bx = 0; bx < 2; bx++) {
                s32 block = by * 2 + bx;
                for (int y = 0; y < 16 && by * 16 + y < mHeightGridCellsY_0x2384 / 2; y++) {
                    for (int x = 0; x < 16 && bx * 16 + x < mHeightGridCellsX_0x2380 / 2; x++) {
                        u16 tile = grid[(block * 16 + y) * 16 + x];
                        if (tile != 0) {
                            for (j = 0; j < 2; j++) {
                                for (int i = 0; i < 2; i++) {
                                    u16 entry = mTileDefs_0x24[tile * 4 + j * 2 + i];
                                    if (((entry >> 12) & 0xF) == palette) {
                                        s32 cx = bx * 32 + x * 2 + i;
                                        s32 cy = by * 32 + y * 2 + j;
                                        u16 v0 = cx + cy * 65;
                                        f32 s = (origin->x + cx * 8) / 128.0f;
                                        f32 t = (origin->y + cy * 8) / 128.0f;
                                        GXPosition1x16(v0);
                                        GXColor1x16(v0);
                                        GXTexCoord1x16(entry & 0xFFF);
                                        GXTexCoord2f32(s, t);
                                        u16 v1 = v0 + 1;
                                        GXPosition1x16(v1);
                                        GXColor1x16(v1);
                                        GXTexCoord1x16((entry & 0xFFF) ^ 0x400);
                                        GXTexCoord2f32(0.0625f + s, t);
                                        u16 v2 = v1 + 65;
                                        GXPosition1x16(v2);
                                        GXColor1x16(v2);
                                        GXTexCoord1x16((entry & 0xFFF) ^ 0xC00);
                                        GXTexCoord2f32(0.0625f + s, 0.0625f + t);
                                        u16 v3 = v2 - 1;
                                        GXPosition1x16(v3);
                                        GXColor1x16(v3);
                                        GXTexCoord1x16((entry & 0xFFF) ^ 0x800);
                                        GXTexCoord2f32(s, 0.0625f + t);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        GXEnd();
    }
}

// FIXME: 89.62 %, missing/extra + reloc-name; behaviour near.
// Structurally close (6 instructions more): in the mosaic the
// original multiplies h * py and w * px per pixel, ours strength-reduces them
// (four more registers, so flag / alpha live on the stack: lbz 0x8 / 0x9);
// read from rect2 inside the loops instead it is 89.1 with 6 fewer (reloads).
// The two mode-11 tests are isGameMode (the byte, as the original); the first
// tint stores its colour bytes before its box; mode goes through r0; stack
// slots differ; the literals are reloc-name.
// One player's panel (drawPlayerPanels_802FF0EC): the ortho box rect and viewport / scissor
// rect2; with flag the record's tile layer mValid - 1 (on its palette set's
// first colour, mPaletteFirstColor_0x114) and, when the overlay flag (mEntries[3].mScrollBit) is set and the pause screen
// (lbl_8053AEC8's alpha) is not fully up, layer mValid + 7 too, tinted by
// field_0x130[player] (1 half grey, 2 black at 0xC0) and with the player's
// line shifts (cls_804AA8D8::fn_8030B1E8); without flag a black quad of
// mCircleTex_0xe454. While paused a black box at the pause screen's alpha; count:
// a mosaic of the panel (points of count + 1 pixels from the EFB); alpha: a
// black box at 0xFF - alpha.
void TileMap_804AA858::drawPlayerPanel_802FB69C(s32 player, cls_804AA858Sub11C* record, IntRect_803004C0* rect,
                                   IntRect_803004C0* rect2, u8 flag, s32 count, u8 alpha) {
    JGeometry::TBox2f box(rect->field_0x0, rect->field_0x4, rect->field_0x0 + rect->field_0x8,
                          rect->field_0x4 + rect->field_0xc);
    gGameRoot2_8053AB10->fn_8013B414(&box, false);
    GXSetViewport(rect2->field_0x0, rect2->field_0x4, rect2->field_0x8, rect2->field_0xc, 0.0f, 1.0f);
    GXSetScissor(rect2->field_0x0, rect2->field_0x4, rect2->field_0x8, rect2->field_0xc);
    s32 scrollX = record->f.mEntries[0].mScroll << 5 | record->f.mEntries[0].mScrollBit << 4 | record->f.mEntries[1].mScroll;
    s32 scrollY = record->f.mEntries[2].mScroll << 5 | record->f.mEntries[2].mScrollBit << 4 | record->f.mEntries[3].mScroll;
    s32* offsets = NULL;
    cls_804AA8D8* shifts = fn_8022BCD4(player);
    if (flag) {
        bool first = ((record->f.mValid - 1) & 7) == 0 || field_0x134[player] != 0;
        u16 c = mPaletteFirstColor_0x114[first ? 1 : 2];
        gGameRoot2_8053AB10->fn_8013B3F0();
        JGeometry::TBox2f fill(rect->field_0x0, rect->field_0x4, rect->field_0x0 + rect->field_0x8,
                               rect->field_0x4 + rect->field_0xc);
        JUtility::TColor color((c & 0x7C00) >> 7 | (c & 0x7C00) >> 12, (c & 0x3E0) >> 2 | (c & 0x3E0) >> 7,
                               (c & 0x1F) << 3 | (c & 0x1F) >> 2, 0xFF);
        fn_8013B004(&fill, &color);
        if (record->f.mEntries[3].mScrollBit) {
            if (!(isGameMode(GAME_MODE_B) || gGameRoot_8053AAF8->field_0x88 != 0) ||
                (u8)(lbl_8053AEC8 != NULL ? lbl_8053AEC8->field_0x5c : 0) < 0xFF) {
                u8 mode = 6;
                if (record->f.mValid <= 1 || field_0x134[player] != 0) {
                    mode = 5;
                } else if (record->f.mMode == 3) {
                    mode = record->f.field_0x4.mOdd.mOffsetMode;
                }
                if (shifts != NULL) {
                    offsets = shifts->fn_8030B1E8(record->f.mValid, mode, scrollY);
                }
                fn_802FAC10(record->f.mValid - 1, scrollX, scrollY, field_0x134[player], 0xFF, 0xFF, offsets);
            }
        }
    } else {
        gGameRoot2_8053AB10->fn_8013B1E8();
        mCircleTex_0xe454->load(GX_TEXMAP0);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GXSetColorUpdate(GX_FALSE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
        GXSetTevColor(GX_TEVREG0, lbl_805414EC);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        s32 left = rect->field_0x0;
        s32 top = rect->field_0x4;
        s32 right = left + rect->field_0x8;
        s32 bottom = top + rect->field_0xc;
        GXPosition3f32(left, top, 0.0f);
        GXTexCoord2f32(-1.0f, -1.0f);
        GXPosition3f32(right, top, 0.0f);
        GXTexCoord2f32(1.0f, -1.0f);
        GXPosition3f32(right, bottom, 0.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(left, bottom, 0.0f);
        GXTexCoord2f32(-1.0f, 1.0f);
        GXEnd();
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    }
    fn_8030275C(record, player, flag, field_0x134[player] != 0);
    if (flag) {
        gGameRoot2_8053AB10->fn_8013B3F0();
        if (record->f.mEntries[3].mScrollBit) {
            if (!(isGameMode(GAME_MODE_B) || gGameRoot_8053AAF8->field_0x88 != 0) ||
                (u8)(lbl_8053AEC8 != NULL ? lbl_8053AEC8->field_0x5c : 0) < 0xFF) {
                if (field_0x130[player] == 1) {
                    fn_802FAC10(record->f.mValid + 7, scrollX, scrollY, field_0x134[player], 0x80, 0xFF, offsets);
                } else if (field_0x130[player] == 2) {
                    fn_802FAC10(record->f.mValid + 7, scrollX, scrollY, field_0x134[player], 0, 0xC0, offsets);
                } else {
                    fn_802FAC10(record->f.mValid + 7, scrollX, scrollY, field_0x134[player], 0xFF, 0xFF, offsets);
                }
            }
        }
        bool paused = gGameRoot_8053AAF8->field_0x4c == 11 ? true : gGameRoot_8053AAF8->field_0x88 == 2;
        if (paused) {
            gGameRoot2_8053AB10->fn_8013B3F0();
            JGeometry::TBox2f fill(rect->field_0x0, rect->field_0x4, rect->field_0x0 + rect->field_0x8,
                                   rect->field_0x4 + rect->field_0xc);
            JUtility::TColor color(0, 0, 0, lbl_8053AEC8 != NULL ? lbl_8053AEC8->field_0x5c : 0);
            fn_8013B004(&fill, &color);
        }
    }
    fn_803022C4(record, player, flag, field_0x134[player] != 0);
    if (count != 0) {
        s32 step = count + 1;
        gGameRoot2_8053AB10->fn_8013B3F0();
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGBA8, 0);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetNumChans(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        GXSetNumTevStages(1);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GXSetZCompLoc(GX_FALSE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetCullMode(GX_CULL_NONE);
        GXSetPointSize(rect2->field_0x8 * step * 6 / 240.0f, GX_TO_ZERO);
        GXDrawDone();
        GXBegin(GX_POINTS, GX_VTXFMT0, (s32)(0.9999f + 160.0f / step) * (s32)(0.9999f + 240.0f / step));
        s32 half = step >> 1;
        for (s32 py = half; py < half + 0xA0; py += step) {
            u16 sy = 0.00625f * (rect2->field_0xc * py) + rect2->field_0x4;
            for (s32 px = half; px < half + 0xF0; px += step) {
                u16 sx = 0.004166667f * (rect2->field_0x8 * px) + rect2->field_0x0;
                u8 argb[4];
                GXPeekARGB(sx, sy, (u32*)argb);
                GXPosition3f32(px, py, 0.0f);
                GXColor4u8(argb[1], argb[2], argb[3], argb[0]);
            }
        }
        GXEnd();
    }
    if (flag && alpha < 0xFF) {
        gGameRoot2_8053AB10->fn_8013B3F0();
        JGeometry::TBox2f fill(rect->field_0x0, rect->field_0x4, rect->field_0x0 + rect->field_0x8,
                               rect->field_0x4 + rect->field_0xc);
        JUtility::TColor color(0, 0, 0, 0xFF - alpha);
        fn_8013B004(&fill, &color);
    }
    gGameRoot2_8053AB10->field_0x24->loadGXState_8030DFE8(true);
}

// Draws the panel tile grid field_0x48[layer] (2 x 2 blocks of 16 x 16) scrolled
// by (x, y): only the 8-unit rows on screen (and, without offsets, the columns),
// one palette at a time of field_0x18[1] (layers 0 / 8 or flag) or
// field_0x18[2], tinted grey / alpha unless both are 0xFF. With offsets, each
// 8-line row is shifted by the average of its screen lines' offsets, wrapped by
// 512 when the whole row is off one side.
void TileMap_804AA858::fn_802FAC10(s32 layer, s32 x, s32 y, s32 flag, u8 grey, u8 alpha, const s32* offsets) {
    static const GXTlut lbl_8046FA30[16] = {
        GX_TLUT0, GX_TLUT1, GX_TLUT2,  GX_TLUT3,  GX_TLUT4,  GX_TLUT5,  GX_TLUT6,  GX_TLUT7,
        GX_TLUT8, GX_TLUT9, GX_TLUT10, GX_TLUT11, GX_TLUT12, GX_TLUT13, GX_TLUT14, GX_TLUT15,
    };
    s32 scrollX = x;
    s32 scrollY = y;
    if (scrollX > 0x180) {
        scrollX -= 0x200;
    }
    if (scrollY > 0x180) {
        scrollY -= 0x200;
    }
    f32 originX = -scrollX;
    f32 originY = -scrollY;
    gGameRoot2_8053AB10->fn_8013B1E8();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_TEX0, mTileTexCoords_0x110, sizeof(JGeometry::TVec2f));
    if (grey == 0xFF && alpha == 0xFF) {
        GXSetTevColor(GX_TEVREG0, lbl_805414F0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_TEXA, GX_CA_A0, GX_CA_KONST, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_COMP_A8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    } else {
        GXSetTevColor(GX_TEVREG0, (GXColor){grey, grey, grey, alpha});
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevDirect(GX_TEVSTAGE1);
        GXSetNumTevStages(2);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_SRCALPHA, GX_LO_NOOP);
    }
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    u16* grid = field_0x48[layer];
    s32 set;
    if ((layer & 7) == 0 || flag != 0) {
        set = 1;
    } else {
        set = 2;
    }
    GXTlutObj tluts[16];
    for (int i = 0; i < 16; i++) {
        GXInitTlutObj(&tluts[i], mTilePalettes_0x18[set] + i * 0x20, GX_TL_RGB5A3, 16);
        GXLoadTlut(&tluts[i], lbl_8046FA30[i]);
    }
    s32 counts[16];
    for (int i = 0; i < 16; i++) {
        counts[i] = 0;
    }
    for (int by = 0; by < 2; by++) {
        for (int bx = 0; bx < 2; bx++) {
            int block = by * 2 + bx;
            for (int ty = 0; ty < 16; ty++) {
                int dy = (by * 32 + ty * 2) * 8 - scrollY;
                if (dy <= -16 || dy >= 0xA0) {
                    continue;
                }
                for (int tx = 0; tx < 16; tx++) {
                    int dx = (bx * 32 + tx * 2) * 8 - scrollX;
                    if (offsets == NULL && (dx <= -16 || dx >= 0xF0)) {
                        continue;
                    }
                    u16 tile = grid[(block * 16 + ty) * 16 + tx];
                    if (tile != 0) {
                        for (int j = 0; j < 2; j++) {
                            for (int i = 0; i < 2; i++) {
                                counts[(mTileDefs_0x24[tile * 4 + j * 2 + i] >> 12) & 0xF]++;
                            }
                        }
                    }
                }
            }
        }
    }
    GXTexObj tex;
    for (int palette = 0; palette < 16; palette++) {
        if (counts[palette] <= 0) {
            continue;
        }
        GXInitTexObjCI(&tex, mTileImages_0x4[1], 0x80, 0x200, GX_TF_C4, GX_CLAMP, GX_CLAMP, GX_FALSE,
                       lbl_8046FA30[palette]);
        GXLoadTexObj(&tex, GX_TEXMAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, counts[palette] * 4);
        for (int by = 0; by < 2; by++) {
            for (int bx = 0; bx < 2; bx++) {
                int block = by * 2 + bx;
                for (int ty = 0; ty < 16; ty++) {
                    int dy = (by * 32 + ty * 2) * 8 - scrollY;
                    if (dy <= -16 || dy >= 0xA0) {
                        continue;
                    }
                    if (offsets != NULL) {
                        f32 shifts[3];
                        for (int j = 0; j < 3; j++) {
                            shifts[j] = 0.0f;
                            for (int k = 0; k < 8; k++) {
                                int line = dy + j * 8 + k;
                                int clamped;
                                if (line < 0) {
                                    clamped = 0;
                                } else if (line > 0x9F) {
                                    clamped = 0x9F;
                                } else {
                                    clamped = line;
                                }
                                shifts[j] -= offsets[clamped];
                            }
                            shifts[j] *= 0.125f;
                        }
                        for (int tx = 0; tx < 16; tx++) {
                            u16 tile = grid[(block * 16 + ty) * 16 + tx];
                            if (tile == 0) {
                                continue;
                            }
                            f32 px = originX + (bx * 32 + tx * 2) * 8;
                            if (px + shifts[0] < -16.0f && px + shifts[1] < -16.0f && px + shifts[2] < -16.0f) {
                                px += 512.0f;
                            } else if (px + shifts[0] > 240.0f && px + shifts[1] > 240.0f &&
                                       px + shifts[2] > 240.0f) {
                                px -= 512.0f;
                            }
                            for (int j = 0; j < 2; j++) {
                                for (int i = 0; i < 2; i++) {
                                    u16 entry = mTileDefs_0x24[tile * 4 + j * 2 + i];
                                    if (((entry >> 12) & 0xF) != palette) {
                                        continue;
                                    }
                                    u16 corner = entry & 0xFFF;
                                    f32 left = px + i * 8;
                                    f32 py = originY + (by * 32 + ty * 2 + j) * 8;
                                    GXPosition3f32(left + shifts[j], py, 0.0f);
                                    GXTexCoord1x16(corner);
                                    GXPosition3f32(8.0f + left + shifts[j], py, 0.0f);
                                    GXTexCoord1x16(corner ^ 0x400);
                                    GXPosition3f32(8.0f + left + shifts[j + 1], 8.0f + py, 0.0f);
                                    GXTexCoord1x16(corner ^ 0xC00);
                                    GXPosition3f32(left + shifts[j + 1], 8.0f + py, 0.0f);
                                    GXTexCoord1x16(corner ^ 0x800);
                                }
                            }
                        }
                    } else {
                        for (int tx = 0; tx < 16; tx++) {
                            int dx = (bx * 32 + tx * 2) * 8 - scrollX;
                            if (dx <= -16 || dx >= 0xF0) {
                                continue;
                            }
                            u16 tile = grid[(block * 16 + ty) * 16 + tx];
                            if (tile == 0) {
                                continue;
                            }
                            for (int j = 0; j < 2; j++) {
                                for (int i = 0; i < 2; i++) {
                                    u16 entry = mTileDefs_0x24[tile * 4 + j * 2 + i];
                                    if (((entry >> 12) & 0xF) != palette) {
                                        continue;
                                    }
                                    u16 corner = entry & 0xFFF;
                                    f32 left = originX + (bx * 32 + tx * 2 + i) * 8;
                                    f32 py = originY + (by * 32 + ty * 2 + j) * 8;
                                    GXPosition3f32(left, py, 0.0f);
                                    GXTexCoord1x16(corner);
                                    GXPosition3f32(8.0f + left, py, 0.0f);
                                    GXTexCoord1x16(corner ^ 0x400);
                                    GXPosition3f32(8.0f + left, 8.0f + py, 0.0f);
                                    GXTexCoord1x16(corner ^ 0xC00);
                                    GXPosition3f32(left, 8.0f + py, 0.0f);
                                    GXTexCoord1x16(corner ^ 0x800);
                                }
                            }
                        }
                    }
                }
            }
        }
        GXEnd();
    }
}

// FIXME: 98.98 %, regalloc-only; behaviour drift.
// Register allocation, stack slots and data offsets only (try.py
// "operands + reloc-name"): the tables and "circle.bti" sit 0x70 / 0x1D8 too
// early in our .rodata (fn_802FCE74's tables and addFadeSprite_802F6800's five are not
// written), the GXColor temporaries' stack slots differ, and registers
// r16-r29 / f20-f31 rotate.
// Draws the stage's tile shades: for layer 0 at mLayerOrigin_0x2368 (when
// mLayerVisible_0x235c[0] is set) and layer 4 at mLayer2Origin_0x2374 (mLayer2Visible_0x2360[1]), every
// tile of the 2 x 2 blocks of 16 x 16 (up to half the height grid's cells) whose
// code has entries in the stage's table (by the first letter of the stage name)
// gets those shapes of "circle.bti" in black with the entry's alpha (TEV
// swap: the texture's alpha from its red), at z 614.4.
void TileMap_804AA858::fn_802FA3FC() {
    // stage 'f' (alpha * 0.85) and every stage without its own table.
    static const TileShade_802FA3FC lbl_8046FA70[34] = {
        {0x36C, {0}, 0, 95, 11.0f, 8.0f, 1, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x36A, {0}, 0, 95, 8.0f, 11.0f, 1, {0.0f, 1.0f}, {1.0f, 0.0f}},
        {0x362, {0x36A, 0x36C}, 0, 31, 11.0f, 11.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x363, {0x36A, 0x37D}, 0, 31, 5.0f, 11.0f, 0, {-1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x372, {0x37B, 0x36C}, 0, 31, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x373, {0x37B, 0x37D}, 0, 31, 5.0f, 5.0f, 0, {-1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x34D, {0}, 0, 95, 5.0f, 5.0f, 1, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x36E, {0}, 0, 95, 11.0f, 5.0f, 1, {0.0f, 1.0f}, {1.0f, 1.0f}},
        {0x35D, {0}, 0, 95, 5.0f, 11.0f, 1, {1.0f, 0.0f}, {1.0f, 1.0f}},
        {0x121, {0}, 0, 95, 8.0f, -1.0f, 2, {0.0f, -1.0f}, {1.0f, 0.0f}},
        {0x11B, {0}, 0, 95, 17.0f, 8.0f, 2, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x120, {0}, 0, 79, 5.0f, 5.0f, 2, {-1.0f, -1.0f}, {-1.0f, 1.0f}},
        {0x105, {0}, 0, 79, 13.0f, 13.0f, 2, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x122, {0}, 0, 119, 13.0f, 5.0f, 2, {1.0f, -1.0f}, {-1.0f, -1.0f}},
        {0x169, {0}, 0, 95, 8.0f, -1.0f, 2, {0.0f, -1.0f}, {1.0f, 0.0f}},
        {0x16B, {0}, 0, 95, 17.0f, 8.0f, 2, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x160, {0}, 0, 79, 5.0f, 5.0f, 2, {-1.0f, -1.0f}, {-1.0f, 1.0f}},
        {0x167, {0}, 0, 79, 13.0f, 13.0f, 2, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x163, {0}, 0, 119, 13.0f, 5.0f, 2, {1.0f, -1.0f}, {-1.0f, -1.0f}},
        {0x14A, {0}, 0, 95, 8.0f, -1.0f, 2, {0.0f, -1.0f}, {1.0f, 0.0f}},
        {0x15C, {0}, 0, 95, 17.0f, 8.0f, 2, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x140, {0}, 0, 79, 5.0f, 5.0f, 2, {-1.0f, -1.0f}, {-1.0f, 1.0f}},
        {0x155, {0}, 0, 79, 13.0f, 13.0f, 2, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x145, {0}, 0, 119, 13.0f, 5.0f, 2, {1.0f, -1.0f}, {-1.0f, -1.0f}},
        {0x19B, {0}, 0, 135, 16.0f, 24.0f, 1, {0.7f, 0.0f}, {0.0f, 1.0f}},
        {0x189, {0}, 0, 135, 16.0f, 24.0f, 1, {0.7f, 0.0f}, {0.0f, 1.0f}},
        {0x194, {0}, 0, 135, 16.0f, 24.0f, 1, {0.7f, 0.0f}, {0.0f, 1.0f}},
        {0x367, {0}, 1, 119, 5.0f, 11.0f, 0, {-0.4f, 0.4f}, {0.0f, 1.0f}},
        {0x367, {0}, 0, 119, 5.0f, 11.0f, 0, {0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x376, {0}, 1, 95, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.4f, -0.4f}},
        {0x376, {0}, 0, 95, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.0f, 0.4f}},
        {0x366, {0}, 1, 135, 11.0f, 11.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 1, 135, 11.0f, 11.0f, 0, {-0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 0, 135, 11.0f, 11.0f, 0, {1.0f, 0.0f}, {0.0f, -0.4f}},
    };
    // stage 'b' (moved 3 towards the tile centre).
    static const TileShade_802FA3FC lbl_8046FFC0[33] = {
        {0x36C, {0}, 1, 95, 18.0f, 8.0f, 1, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x36C, {0}, 0, 95, 18.0f, 8.0f, 1, {-0.2f, 0.0f}, {0.0f, 1.0f}},
        {0x36A, {0}, 1, 95, 8.0f, 18.0f, 1, {0.0f, 1.0f}, {1.0f, 0.0f}},
        {0x36A, {0}, 0, 95, 8.0f, 18.0f, 1, {0.0f, -0.2f}, {1.0f, 0.0f}},
        {0x362, {0x36A, 0x36C}, 1, 31, 20.0f, 20.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x362, {0x36A, 0x36C}, 1, 31, 20.0f, 20.0f, 0, {-0.2f, 0.0f}, {0.0f, 1.0f}},
        {0x362, {0x36A, 0x36C}, 1, 31, 20.0f, 20.0f, 0, {1.0f, 0.0f}, {0.0f, -0.2f}},
        {0x362, {0x36A, 0x36C}, 0, 31, 20.0f, 20.0f, 0, {-0.2f, 0.0f}, {0.0f, -0.2f}},
        {0x363, {0x36A, 0x37D}, 1, 31, -4.0f, 20.0f, 0, {-1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x363, {0x36A, 0x37D}, 1, 31, -4.0f, 20.0f, 0, {0.2f, 0.0f}, {0.0f, 1.0f}},
        {0x363, {0x36A, 0x37D}, 1, 31, -4.0f, 20.0f, 0, {-1.0f, 0.0f}, {0.0f, -0.2f}},
        {0x363, {0x36A, 0x37D}, 0, 31, -4.0f, 20.0f, 0, {0.2f, 0.0f}, {0.0f, -0.2f}},
        {0x372, {0x37B, 0x36C}, 1, 31, 20.0f, -4.0f, 0, {1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x372, {0x37B, 0x36C}, 1, 31, 20.0f, -4.0f, 0, {-0.2f, 0.0f}, {0.0f, -1.0f}},
        {0x372, {0x37B, 0x36C}, 1, 31, 20.0f, -4.0f, 0, {1.0f, 0.0f}, {0.0f, 0.2f}},
        {0x372, {0x37B, 0x36C}, 0, 31, 20.0f, -4.0f, 0, {-0.2f, 0.0f}, {0.0f, 0.2f}},
        {0x373, {0x37B, 0x37D}, 1, 31, -4.0f, -4.0f, 0, {-1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x373, {0x37B, 0x37D}, 1, 31, -4.0f, -4.0f, 0, {0.2f, 0.0f}, {0.0f, -1.0f}},
        {0x373, {0x37B, 0x37D}, 1, 31, -4.0f, -4.0f, 0, {-1.0f, 0.0f}, {0.0f, 0.2f}},
        {0x373, {0x37B, 0x37D}, 0, 31, -4.0f, -4.0f, 0, {0.2f, 0.0f}, {0.0f, 0.2f}},
        {0x367, {0}, 1, 119, 5.0f, 18.0f, 0, {-0.4f, 0.4f}, {0.0f, 1.0f}},
        {0x367, {0}, 1, 119, 5.0f, 18.0f, 0, {-0.4f, 0.4f}, {0.0f, -0.2f}},
        {0x367, {0}, 1, 119, 5.0f, 18.0f, 0, {0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x367, {0}, 0, 119, 5.0f, 18.0f, 0, {0.4f, 0.0f}, {0.0f, -0.2f}},
        {0x376, {0}, 1, 95, 18.0f, 5.0f, 0, {1.0f, 0.0f}, {0.4f, -0.4f}},
        {0x376, {0}, 1, 95, 18.0f, 5.0f, 0, {-0.2f, 0.0f}, {0.4f, -0.4f}},
        {0x376, {0}, 1, 95, 18.0f, 5.0f, 0, {1.0f, 0.0f}, {0.0f, 0.4f}},
        {0x376, {0}, 0, 95, 18.0f, 5.0f, 0, {-0.2f, 0.0f}, {0.0f, 0.4f}},
        {0x366, {0}, 1, 135, 18.0f, 18.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 1, 135, 18.0f, 18.0f, 0, {-0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 1, 135, 18.0f, 18.0f, 0, {-0.4f, 0.0f}, {0.0f, -0.2f}},
        {0x366, {0}, 1, 135, 18.0f, 18.0f, 0, {1.0f, 0.0f}, {0.0f, -0.4f}},
        {0x366, {0}, 0, 135, 18.0f, 18.0f, 0, {-0.2f, 0.0f}, {0.0f, -0.4f}},
    };
    // stage 'c'.
    static const TileShade_802FA3FC lbl_804704E8[6] = {
        {0x25B, {0}, 0, 31, 1.0f, -4.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x254, {0}, 0, 31, 15.0f, -4.0f, 0, {-1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x26C, {0}, 0, 31, 16.0f, 3.0f, 0, {1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x263, {0}, 0, 31, 0.0f, 3.0f, 0, {-1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x25C, {0}, 0, 47, 15.0f, 8.0f, 1, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x2A8, {0}, 0, 55, 8.0f, -6.0f, 1, {0.0f, 3.0f}, {1.0f, 0.0f}},
    };
    // stage 'e'.
    static const TileShade_802FA3FC lbl_804705D8[37] = {
        {0x362, {0x36A, 0x36C}, 0, 31, 11.0f, 11.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x363, {0x36A, 0x37D}, 0, 31, 5.0f, 11.0f, 0, {-1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x372, {0x37B, 0x36C}, 0, 31, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x373, {0x37B, 0x37D}, 0, 31, 5.0f, 5.0f, 0, {-1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x36C, {0}, 0, 95, 11.0f, 8.0f, 1, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x36A, {0}, 0, 95, 8.0f, 11.0f, 1, {0.0f, 1.0f}, {1.0f, 0.0f}},
        {0x34D, {0}, 0, 95, 5.0f, 5.0f, 1, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x36E, {0}, 0, 95, 11.0f, 5.0f, 1, {0.0f, 1.0f}, {1.0f, 1.0f}},
        {0x35D, {0}, 0, 95, 5.0f, 11.0f, 1, {1.0f, 0.0f}, {1.0f, 1.0f}},
        {0x121, {0}, 0, 95, 8.0f, -1.0f, 2, {0.0f, -1.0f}, {1.0f, 0.0f}},
        {0x11B, {0}, 0, 95, 17.0f, 8.0f, 2, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x120, {0}, 0, 79, 5.0f, 5.0f, 2, {-1.0f, -1.0f}, {-1.0f, 1.0f}},
        {0x105, {0}, 0, 79, 13.0f, 13.0f, 2, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x122, {0}, 0, 119, 13.0f, 5.0f, 2, {1.0f, -1.0f}, {-1.0f, -1.0f}},
        {0x169, {0}, 0, 95, 8.0f, -1.0f, 2, {0.0f, -1.0f}, {1.0f, 0.0f}},
        {0x16B, {0}, 0, 95, 17.0f, 8.0f, 2, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x160, {0}, 0, 79, 5.0f, 5.0f, 2, {-1.0f, -1.0f}, {-1.0f, 1.0f}},
        {0x167, {0}, 0, 79, 13.0f, 13.0f, 2, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x163, {0}, 0, 119, 13.0f, 5.0f, 2, {1.0f, -1.0f}, {-1.0f, -1.0f}},
        {0x14A, {0}, 0, 95, 8.0f, -1.0f, 2, {0.0f, -1.0f}, {1.0f, 0.0f}},
        {0x15C, {0}, 0, 95, 17.0f, 8.0f, 2, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x140, {0}, 0, 79, 5.0f, 5.0f, 2, {-1.0f, -1.0f}, {-1.0f, 1.0f}},
        {0x155, {0}, 0, 79, 13.0f, 13.0f, 2, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x145, {0}, 0, 119, 13.0f, 5.0f, 2, {1.0f, -1.0f}, {-1.0f, -1.0f}},
        {0x367, {0}, 1, 119, 5.0f, 11.0f, 0, {-0.4f, 0.4f}, {0.0f, 1.0f}},
        {0x367, {0}, 0, 119, 5.0f, 11.0f, 0, {0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x376, {0}, 1, 95, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.4f, -0.4f}},
        {0x376, {0}, 0, 95, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.0f, 0.4f}},
        {0x366, {0}, 1, 135, 11.0f, 11.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 1, 135, 11.0f, 11.0f, 0, {-0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 0, 135, 11.0f, 11.0f, 0, {1.0f, 0.0f}, {0.0f, -0.4f}},
        {0x27D, {0}, 0, 31, 1.0f, -4.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x272, {0}, 0, 31, 15.0f, -4.0f, 0, {-1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x25D, {0}, 0, 31, 16.0f, 3.0f, 0, {1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x252, {0}, 0, 31, 0.0f, 3.0f, 0, {-1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x25B, {0}, 0, 47, 15.0f, 8.0f, 1, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x2A8, {0}, 0, 55, 8.0f, -6.0f, 1, {0.0f, 3.0f}, {1.0f, 0.0f}},
    };
    // stage 'i'.
    static const TileShade_802FA3FC lbl_80470BA0[24] = {
        {0x36C, {0}, 1, 95, 15.0f, 8.0f, 1, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x36C, {0}, 0, 95, 15.0f, 8.0f, 1, {-0.2f, 0.0f}, {0.0f, 1.0f}},
        {0x36A, {0}, 1, 95, 8.0f, 15.0f, 1, {0.0f, 1.0f}, {1.0f, 0.0f}},
        {0x36A, {0}, 0, 95, 8.0f, 15.0f, 1, {0.0f, -0.2f}, {1.0f, 0.0f}},
        {0x362, {0x36A, 0x36C}, 0, 31, 11.0f, 11.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x363, {0x36A, 0x37D}, 0, 31, 5.0f, 11.0f, 0, {-1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x372, {0x37B, 0x36C}, 0, 31, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x373, {0x37B, 0x37D}, 0, 31, 5.0f, 5.0f, 0, {-1.0f, 0.0f}, {0.0f, -1.0f}},
        {0x34D, {0}, 1, 95, 9.0f, 9.0f, 1, {1.0f, 1.0f}, {1.0f, -1.0f}},
        {0x34D, {0}, 0, 95, 9.0f, 9.0f, 1, {-0.2f, -0.2f}, {1.0f, -1.0f}},
        {0x36E, {0}, 1, 95, 7.0f, 9.0f, 1, {0.0f, 1.0f}, {1.0f, 1.0f}},
        {0x36E, {0}, 0, 95, 7.0f, 9.0f, 1, {0.0f, -0.2f}, {1.0f, 1.0f}},
        {0x35D, {0}, 1, 95, 9.0f, 7.0f, 1, {1.0f, 0.0f}, {1.0f, 1.0f}},
        {0x35D, {0}, 0, 95, 9.0f, 7.0f, 1, {-0.2f, 0.0f}, {1.0f, 1.0f}},
        {0x367, {0}, 1, 119, 5.0f, 11.0f, 0, {-0.4f, 0.4f}, {0.0f, 1.0f}},
        {0x367, {0}, 1, 119, 5.0f, 15.0f, 0, {0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x367, {0}, 0, 119, 5.0f, 15.0f, 0, {0.4f, 0.0f}, {0.0f, -0.2f}},
        {0x376, {0}, 1, 95, 11.0f, 5.0f, 0, {1.0f, 0.0f}, {0.4f, -0.4f}},
        {0x376, {0}, 1, 95, 15.0f, 5.0f, 0, {1.0f, 0.0f}, {0.0f, 0.4f}},
        {0x376, {0}, 0, 95, 15.0f, 5.0f, 0, {-0.2f, 0.0f}, {0.0f, 0.4f}},
        {0x366, {0}, 1, 135, 15.0f, 15.0f, 0, {1.0f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 1, 135, 15.0f, 15.0f, 0, {-0.4f, 0.0f}, {0.0f, -0.4f}},
        {0x366, {0}, 1, 135, 15.0f, 15.0f, 0, {-0.4f, 0.0f}, {0.0f, 1.0f}},
        {0x366, {0}, 0, 135, 15.0f, 15.0f, 0, {1.0f, 0.0f}, {0.0f, -0.4f}},
    };

    const TileShade_802FA3FC* table;
    s32 count;
    f32 alphaScale = 1.0f;
    s8 stage = getGameView_802D6A9C()->getStageBgName_802D9C4C()[0];
    JUTTexture tex((const ResTIMG*)gGameRoot_8053AAF8->field_0xa4->getResource('TIMG', "circle.bti"), 0);
    switch (stage) {
    case 'c':
        table = lbl_804704E8;
        count = ARRAY_SIZE(lbl_804704E8);
        break;
    case 'b':
        table = lbl_8046FFC0;
        count = ARRAY_SIZE(lbl_8046FFC0);
        break;
    case 'e':
        table = lbl_804705D8;
        count = ARRAY_SIZE(lbl_804705D8);
        break;
    case 'f':
        alphaScale = 0.85f;
        table = lbl_8046FA70;
        count = ARRAY_SIZE(lbl_8046FA70);
        break;
    case 'i':
        table = lbl_80470BA0;
        count = ARRAY_SIZE(lbl_80470BA0);
        break;
    default:
        table = lbl_8046FA70;
        count = ARRAY_SIZE(lbl_8046FA70);
        break;
    }
    gGameRoot2_8053AB10->fn_8013B438();
    gGameRoot2_8053AB10->fn_8013B1E8();
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP1);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_ALPHA, GX_CH_ALPHA, GX_CH_ALPHA, GX_CH_RED);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET);
    tex.load(GX_TEXMAP0);
    for (s32 pass = 0; pass < 2; pass++) {
        f32 originX;
        f32 originY;
        u16* grid;
        if (pass == 0) {
            originX = mLayerOrigin_0x2368.x;
            originY = mLayerOrigin_0x2368.y;
            grid = mLayerGrid[0];
        } else {
            originX = mLayer2Origin_0x2374.x;
            originY = mLayer2Origin_0x2374.y;
            grid = mLayerGrid2[0];
        }
        if ((pass != 0 || !mLayerVisible_0x235c[0]) && (pass != 1 || !mLayer2Visible_0x2360[1])) {
            continue;
        }
        for (s32 by = 0; by < 2; by++) {
            for (s32 bx = 0; bx < 2; bx++) {
                for (s32 y = 0; y < 16 && by * 16 + y < mHeightGridCellsY_0x2384 / 2; y++) {
                    f32 tileY = 614.4f + (16.0f * (by * 16 + y) + originY);
                    for (s32 x = 0; x < 16 && bx * 16 + x < mHeightGridCellsX_0x2380 / 2; x++) {
                        u16 tile = grid[((by * 2 + bx) * 16 + y) * 16 + x];
                        f32 tileX = 16.0f * (bx * 16 + x) + originX;
                        for (s32 i = 0; i < count; i++) {
                            const TileShade_802FA3FC* shade = &table[i];
                            if (shade->mTile != tile) {
                                continue;
                            }
                            f32 px = tileX + shade->mX;
                            f32 py = tileY + shade->mY;
                            s32 alpha = shade->mAlpha * alphaScale;
                            if (stage == 'b') {
                                if (shade->mX < 8.0f) {
                                    px += 3.0f;
                                } else {
                                    px -= 3.0f;
                                }
                                if (shade->mY < 8.0f) {
                                    py += 3.0f;
                                } else {
                                    py -= 3.0f;
                                }
                            }
                            switch (shade->mKind) {
                            case 0: {
                                f32 ux = shade->mU[0];
                                f32 uy = shade->mU[1];
                                f32 vx = shade->mV[0];
                                f32 vy = shade->mV[1];
                                ux *= 96.0f;
                                uy *= 96.0f;
                                vx *= 96.0f;
                                vy *= 96.0f;
                                GXSetTevColor(GX_TEVREG0, (GXColor){0, 0, 0, alpha});
                                GXBegin(GX_QUADS, GX_VTXFMT0, 4);
                                GXPosition3f32(px, py, 614.4f);
                                GXTexCoord2f32(0.0f, 0.0f);
                                GXPosition3f32(px + ux, py + uy, 614.4f);
                                GXTexCoord2f32(1.0f, 0.0f);
                                GXPosition3f32(vx + (px + ux), vy + (py + uy), 614.4f);
                                GXTexCoord2f32(1.0f, 1.0f);
                                GXPosition3f32(px + vx, py + vy, 614.4f);
                                GXTexCoord2f32(0.0f, 1.0f);
                                GXEnd();
                                break;
                            }
                            case 1: {
                                f32 ux = shade->mU[0];
                                f32 uy = shade->mU[1];
                                f32 vx = shade->mV[0];
                                f32 vy = shade->mV[1];
                                ux *= 64.0f;
                                uy *= 64.0f;
                                vx *= 24.0f;
                                vy *= 24.0f;
                                GXSetTevColor(GX_TEVREG0, (GXColor){0, 0, 0, alpha});
                                GXBegin(GX_QUADS, GX_VTXFMT0, 4);
                                f32 x0 = px - vx;
                                f32 y0 = py - vy;
                                f32 x1 = px + vx;
                                f32 y1 = py + vy;
                                GXPosition3f32(x0, y0, 614.4f);
                                GXTexCoord2f32(0.0f, -1.0f);
                                GXPosition3f32(ux + x0, uy + y0, 614.4f);
                                GXTexCoord2f32(1.0f, -1.0f);
                                GXPosition3f32(ux + x1, uy + y1, 614.4f);
                                GXTexCoord2f32(1.0f, 1.0f);
                                GXPosition3f32(x1, y1, 614.4f);
                                GXTexCoord2f32(0.0f, 1.0f);
                                GXEnd();
                                break;
                            }
                            case 2: {
                                f32 ux = shade->mU[0];
                                f32 uy = shade->mU[1];
                                f32 backX = ux;
                                f32 backY = uy;
                                f32 vx = shade->mV[0];
                                f32 vy = shade->mV[1];
                                ux *= 64.0f;
                                uy *= 64.0f;
                                backX *= -4.0f;
                                backY *= -4.0f;
                                vx *= 24.0f;
                                vy *= 24.0f;
                                GXSetTevColor(GX_TEVREG0, (GXColor){0, 0, 0, alpha});
                                GXBegin(GX_QUADS, GX_VTXFMT0, 8);
                                f32 x0 = px - vx;
                                f32 y0 = py - vy;
                                f32 x1 = px + vx;
                                f32 y1 = py + vy;
                                GXPosition3f32(x0, y0, 614.4f);
                                GXTexCoord2f32(0.0f, -1.0f);
                                GXPosition3f32(ux + x0, uy + y0, 614.4f);
                                GXTexCoord2f32(1.0f, -1.0f);
                                GXPosition3f32(ux + x1, uy + y1, 614.4f);
                                GXTexCoord2f32(1.0f, 1.0f);
                                GXPosition3f32(x1, y1, 614.4f);
                                GXTexCoord2f32(0.0f, 1.0f);
                                GXPosition3f32(x0, y0, 614.4f);
                                GXTexCoord2f32(0.0f, -1.0f);
                                GXPosition3f32(backX + x0, backY + y0, 614.4f);
                                GXTexCoord2f32(1.0f, -1.0f);
                                GXPosition3f32(backX + x1, backY + y1, 614.4f);
                                GXTexCoord2f32(1.0f, 1.0f);
                                GXPosition3f32(x1, y1, 614.4f);
                                GXTexCoord2f32(0.0f, 1.0f);
                                GXEnd();
                                break;
                            }
                            }
                            if (!shade->mMore) {
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

// FIXME: 88.38 %, scheduling+regalloc; behaviour clean.
// As in loadSpriteImage_802F9714: the original loads the next source bytes of the
// unrolled nibble-swap loop before storing the previous ones; registers differ.
// loadSpriteImage_802F9714 for the 'SCH ' tile images of field_0x4[slot]; for slot 1 it
// also keeps bytes 0x200-0x2FF of that buffer in mAnimTileData_0x238c.
void TileMap_804AA858::loadTileImages_802FA160(void* res, u32 srcOffset, s32 slot, u32 dstOffset, u32 size) {
    u8* dst;
    u8* src;
    u32 len;
    if (size == 0) {
        s32 resSize;
        if (JKRDecomp::checkCompressed((u8*)res)) {
            resSize = JKRDecompExpandSize((u8*)res);
        } else {
            resSize = gGameRoot_8053AAF8->field_0xa4->getResSize((u8*)res);
        }
        if (resSize < 0) {
            len = 0x8000;
        } else {
            len = resSize;
        }
    } else {
        len = size;
    }
    dst = mTileImages_0x4[slot] + dstOffset;
    if (JKRDecomp::checkCompressed((u8*)res)) {
        JKRDecomp::decode((u8*)res, mDecodeBuf_0xf8, 0x8000, 0);
        src = mDecodeBuf_0xf8;
    } else {
        src = (u8*)res;
    }
    src += srcOffset;
    for (u32 i = 0; i < len; i++) {
        u8 b = src[i];
        dst[i] = ((b >> 4) & 0xF) | ((b & 0xF) << 4);
    }
    DCFlushRange(dst, len);
    if (slot == 1) {
        u8* from = mTileImages_0x4[1] + 0x200;
        u8* to = mAnimTileData_0x238c;
        for (int i = 0; i < 0x100; i++) {
            *to++ = *from++;
        }
    }
}

// FIXME: 93.95 %, missing/extra; behaviour near.
// One instruction short: the original stores the high byte of colour
// 0xD8 as clrlwi + srawi 8 (extrwi for 0xD9 / 0xDA; ours extrwi for all three).
// Also moved: the original adds src + srcOffset (add r9, r26, r7) after copying
// len to r4 (mr r4, r24) before the first loop; ours adds it right after the
// decode and copies len after the loops (as in loadSpritePalette_802F93F4). Registers differ.
// The 'SCL ' palettes of the sprite layer `slot` (0-2): loadSpritePalette_802F93F4 into
// field_0xc[slot] (keeping the first colour, made transparent, in
// mPaletteFirstColor_0x114[slot]), colours 0xD8-0xDA made RGB4A3 with alpha 4 / 7, and the
// adjusted copy in field_0x18[slot].
void TileMap_804AA858::fn_802F9DA8(void* res, u32 srcOffset, s32 slot, u32 dstOffset, u32 size, bool flag) {
    s32 i;
    u32 len;
    if (size == 0) {
        s32 resSize;
        if (JKRDecomp::checkCompressed((u8*)res)) {
            resSize = JKRDecompExpandSize((u8*)res);
        } else {
            resSize = gGameRoot_8053AAF8->field_0xa4->getResSize((u8*)res);
        }
        if (resSize < 0) {
            len = 0x200;
        } else {
            len = resSize;
        }
    } else {
        len = size;
    }
    u8* src;
    if (JKRDecomp::checkCompressed((u8*)res)) {
        JKRDecomp::decode((u8*)res, mDecodeBuf_0xf8, 0x8000, 0);
        src = mDecodeBuf_0xf8;
    } else {
        src = (u8*)res;
    }
    src += srcOffset;
    u8* dst = mTilePalettesRaw_0xc[slot] + dstOffset;
    u16 first;
    for (i = 0; i < len; i += 2) {
        u16 color;
        if (i != 0 && (i & 0x1F) == 0) {
            color = 0;
        } else {
            u16 bgr = src[0] | (src[1] << 8);
            color = ((bgr & 0x1F) << 10) | (bgr & 0x3E0) | ((bgr >> 10) & 0x1F) | 0x8000;
            if (i == 0) {
                first = color;
                color = 0;
            }
        }
        dst[i] = color >> 8;
        dst[i + 1] = color;
        src += 2;
    }
    mPaletteFirstColor_0x114[slot] = first;
    for (int j = 0; j < 3; j++) {
        u8* entry = mTilePalettesRaw_0xc[slot] + 0x1B0 + j * 2;
        u16 color = (entry[0] << 8) | entry[1];
        color = 0x4000 | ((color >> 3) & 0xF00) | ((color >> 2) & 0xF0) | ((color >> 1) & 0xF);
        entry[0] = color >> 8;
        entry[1] = color;
    }
    u8* out = mTilePalettes_0x18[slot] + dstOffset;
    u8* in = mTilePalettesRaw_0xc[slot] + dstOffset;
    for (s32 i = 0; i < len; i += 2) {
        u16 color = loadColor(&in[i], flag);
        out[i] = color >> 8;
        out[i + 1] = color;
    }
    DCFlushRange(out, len);
}

// FIXME: 91.69 %, missing/extra; behaviour clean.
// As in fn_802F99DC: one mr fewer in the 4x-unrolled copy loop (the
// original loads the next low byte before the store); registers differ.
// Loads the u16 grid field_0x24 from res like fn_802F99DC (little-endian,
// `size` bytes, else the resource's size), from byte `start` on.
void TileMap_804AA858::fn_802F9BE8(void* res, u32 srcOffset, u32 start, u32 size) {
    u32 len;
    if (size == 0) {
        s32 resSize;
        if (JKRDecomp::checkCompressed((u8*)res)) {
            resSize = JKRDecompExpandSize((u8*)res);
        } else {
            resSize = gGameRoot_8053AAF8->field_0xa4->getResSize((u8*)res);
        }
        if (resSize < 0) {
            len = 0x2000;
        } else {
            len = resSize;
        }
    } else {
        len = size;
    }
    u8* src;
    if (JKRDecomp::checkCompressed((u8*)res)) {
        JKRDecomp::decode((u8*)res, mDecodeBuf_0xf8, 0x8000, 0);
        src = mDecodeBuf_0xf8;
    } else {
        src = (u8*)res;
    }
    u8* data = src + srcOffset;
    u32 index = start / 2;
    for (u32 i = start; i < len; i += 2) {
        mTileDefs_0x24[index++] = (data[i + 1] << 8) | data[i];
    }
}

// FIXME: 89.54 %, missing/extra; behaviour clean.
// In the 4x-unrolled copy loop the original loads the second
// element's low byte before storing the first (one mr more); registers differ.
// Loads the 'SCN ' tile grid of `layer` from res (decoded first when
// compressed; `size` bytes from srcOffset, else the resource's size):
// little-endian u16 tile codes, stored at byte offset dstOffset of the grid.
void TileMap_804AA858::fn_802F99DC(void* res, u32 srcOffset, s32 layer, u32 dstOffset, u32 size) {
    u32 len;
    if (size == 0) {
        s32 resSize;
        if (JKRDecomp::checkCompressed((u8*)res)) {
            resSize = JKRDecompExpandSize((u8*)res);
        } else {
            resSize = gGameRoot_8053AAF8->field_0xa4->getResSize((u8*)res);
        }
        if (resSize < 0) {
            len = 0x2000;
        } else {
            len = resSize;
        }
    } else {
        len = size;
    }
    u8* src;
    if (JKRDecomp::checkCompressed((u8*)res)) {
        JKRDecomp::decode((u8*)res, mDecodeBuf_0xf8, 0x8000, 0);
        src = mDecodeBuf_0xf8;
    } else {
        src = (u8*)res;
    }
    u8* data = src + srcOffset;
    u16* dst;
    if (layer >= 0 && layer < 4) {
        dst = &mLayerGrid[layer][dstOffset / 2];
    } else if (layer >= 4 && layer < 8) {
        dst = &mLayerGrid2[layer - 4][dstOffset / 2];
    } else {
        dst = &mLayerGrid[layer][dstOffset / 2];
    }
    for (u32 i = 0; i < len; i += 2) {
        dst[i / 2] = (data[i + 1] << 8) | data[i];
    }
}

void TileMap_804AA858::setTile_802F9974(s32 layer, s32 index, u16 value) {
    if (layer >= 0 && layer < 4) {
        mLayerGrid[layer][index] = value;
    } else if (layer >= 4 && layer < 8) {
        mLayerGrid2[layer - 4][index] = value;
    } else {
        mLayerGrid[layer][index] = value;
    }
}

// Layers 0-3 and 4-7 have their own grid arrays; any other layer indexes
// the first array as is.
u16 TileMap_804AA858::getTile_802F9908(s32 layer, s32 index) {
    s32 tile;
    if (layer >= 0 && layer < 4) {
        tile = mLayerGrid[layer][index];
    } else if (layer >= 4 && layer < 8) {
        tile = mLayerGrid2[layer - 4][index];
    } else {
        tile = mLayerGrid[layer][index];
    }
    return tile;
}

// FIXME: 84.88 %, scheduling+regalloc; behaviour clean.
// In the unrolled nibble-swap loop the original loads the next
// source byte before storing the previous one (ours stores, then loads), and the
// computed length lives in r26 (ours r31; the parameters move up one register).
void TileMap_804AA858::loadSpriteImage_802F9714(void* res, u32 srcOffset, s32 slot, u32 dstOffset, u32 size) {
    u8* dst;
    u8* src;
    u32 len;
    if (size == 0) {
        s32 resSize;
        if (JKRDecomp::checkCompressed((u8*)res)) {
            resSize = JKRDecompExpandSize((u8*)res);
        } else {
            resSize = gGameRoot_8053AAF8->field_0xa4->getResSize((u8*)res);
        }
        if (resSize < 0) {
            len = 0x8000;
        } else {
            len = resSize;
        }
    } else {
        len = size;
    }
    dst = mSpriteImages_0x88[slot] + dstOffset;
    if (JKRDecomp::checkCompressed((u8*)res)) {
        JKRDecomp::decode((u8*)res, mDecodeBuf_0xf8, 0x8000, 0);
        src = mDecodeBuf_0xf8;
    } else {
        src = (u8*)res;
    }
    src += srcOffset;
    for (u32 i = 0; i < len; i++) {
        u8 b = src[i];
        dst[i] = ((b >> 4) & 0xF) | ((b & 0xF) << 4);
    }
    DCFlushRange(dst, len);
}

// FIXME: 95.10 %, scheduling+regalloc; behaviour clean.
// Register allocation (res / srcOffset / dstOffset / len one register
// off) and the original copies len to r4 before the first loop for the second
// loop and DCFlushRange (ours after it); its src + srcOffset is added later.
// Converts the 'SCL ' palette resource res (little-endian BGR555, decoded
// first when compressed; `size` bytes from srcOffset, else the resource's
// size) into the GX RGB5A3 palettes mSpritePalettesRaw_0x98[slot] + dstOffset, the first
// colour of every 16 transparent; then copies them to mSpritePalettes_0xc8[slot] with
// each opaque colour's channels adjusted (rotated to b, r, g with `flag`) and
// flushes that copy.
void TileMap_804AA858::loadSpritePalette_802F93F4(void* res, u32 srcOffset, s32 slot, u32 dstOffset, u32 size, bool flag) {
    u32 len;
    if (size == 0) {
        s32 resSize;
        if (JKRDecomp::checkCompressed((u8*)res)) {
            resSize = JKRDecompExpandSize((u8*)res);
        } else {
            resSize = gGameRoot_8053AAF8->field_0xa4->getResSize((u8*)res);
        }
        if (resSize < 0) {
            len = 0x200;
        } else {
            len = resSize;
        }
    } else {
        len = size;
    }
    u8* dst = mSpritePalettesRaw_0x98[slot] + dstOffset;
    u8* src;
    if (JKRDecomp::checkCompressed((u8*)res)) {
        JKRDecomp::decode((u8*)res, mDecodeBuf_0xf8, 0x8000, 0);
        src = mDecodeBuf_0xf8;
    } else {
        src = (u8*)res;
    }
    for (s32 i = 0; i < len; i += 2) {
        u16 color;
        if (i != 0 && (i & 0x1F) == 0) {
            color = 0;
        } else {
            u16 bgr = src[srcOffset + i] | (src[srcOffset + i + 1] << 8);
            color = ((bgr & 0x1F) << 10) | (bgr & 0x3E0) | ((bgr >> 10) & 0x1F) | 0x8000;
            if (i == 0) {
                color = 0;
            }
        }
        dst[i] = color >> 8;
        dst[i + 1] = color;
    }
    u8* out = mSpritePalettes_0xc8[slot] + dstOffset;
    u8* in = mSpritePalettesRaw_0x98[slot] + dstOffset;
    for (s32 i = 0; i < len; i += 2) {
        u16 color = loadColor(&in[i], flag);
        out[i] = color >> 8;
        out[i + 1] = color;
    }
    DCFlushRange(out, len);
}

// The view matrix of a sprite at pos (raised by offset): params' matrix (a
// zero diagonal made 1) or the identity, scaled for the height like
// fn_802F5FF4 and moved to pos, when params has a matrix or pos is off the
// ground; *loaded says whether it was loaded (else the plain camera matrix).
void TileMap_804AA858::fn_802F91AC(const JGeometry::TVec3f* pos, SpriteParams_801F5AE0* params, bool* loaded,
                               f32 offset) {
    *loaded = false;
    if ((params != NULL && params->mMtx != NULL) ||
        (0.0f != pos->z && (params == NULL || params->field_0x1f)))
    {
        Mtx m;
        if (params != NULL && params->mMtx != NULL) {
            JMath::gekko_ps_copy12(m, params->mMtx);
            if (0.0f == m[0][0] && 0.0f == m[1][1] && 0.0f == m[2][2]) {
                m[0][0] = 1.0f;
                m[1][1] = 1.0f;
                m[2][2] = 1.0f;
            }
        } else {
            PSMTXIdentity(m);
        }
        if (0.0f != pos->z && (params == NULL || params->field_0x1f)) {
            f32 scale = fn_802F5FF4(pos->z);
            m[0][0] *= scale;
            m[1][0] *= scale;
            m[2][0] *= scale;
            m[0][1] *= scale;
            m[1][1] *= scale;
            m[2][1] *= scale;
            m[0][2] *= scale;
            m[1][2] *= scale;
            m[2][2] *= scale;
            m[0][3] *= scale;
            m[1][3] *= scale;
            m[2][3] *= scale;
        }
        m[0][3] += pos->x;
        m[1][3] += pos->y + offset;
        m[2][3] += pos->z + offset;
        gGameRoot2_8053AB10->fn_8013B3CC(m);
        *loaded = true;
    } else {
        gGameRoot2_8053AB10->fn_8013B3F0();
    }
}

// The GX state of a textured sprite quad (direct f32 position and texture
// coordinates, one TEV stage of the texture times the register colours): the
// TEV colours, blend mode, z mode and alpha update of params, else white /
// zero, the plain blend and the default z mode. drawSobSprite_802F86CC calls it after
// fn_802F91AC.
void TileMap_804AA858::fn_802F8F0C(SpriteParams_801F5AE0* params) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    if (params != NULL) {
        GXSetTevColor(GX_TEVREG0, params->field_0x10);
        GXSetTevColor(GX_TEVREG1, params->field_0x14);
    } else {
        GXSetTevColor(GX_TEVREG0, lbl_805414F4);
        GXColor zero = {0, 0, 0, 0};
        GXSetTevColor(GX_TEVREG1, zero);
    }
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_C1);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_A1);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    if (params != NULL && params->field_0x34 == 1) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    } else if (params != NULL && params->field_0x34 == 2) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_DSTALPHA, GX_BL_INVDSTALPHA, GX_LO_NOOP);
    } else {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    if (params != NULL) {
        GXSetZMode(params->field_0x26, (GXCompare)params->field_0x28, params->field_0x2c);
    } else {
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    }
    GXSetZCompLoc(GX_FALSE);
    GXSetColorUpdate(GX_TRUE);
    if (params != NULL) {
        GXSetAlphaUpdate(params->field_0x2d);
        GXSetAlphaCompare(GX_GREATER, params->field_0x2e, GX_AOP_AND, GX_ALWAYS, 0);
    } else {
        GXSetAlphaUpdate(GX_FALSE);
        GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    }
    GXSetCullMode(GX_CULL_NONE);
}

// FIXME: 96.59 %, different; behaviour near.
// obj is filled and read through a pointer: the original keeps every
// bit-field store (byte 0x11 after each field, the unused mAffineParam = 0 too).
// Left: the low byte of mX is extracted from the halfword again (extrwi 8, 17)
// where ours reuses the 9-bit value; tmp's constructor stores are scheduled
// later. The three tables are at .rodata + 0x40 / 0x60 / 0xA0 here, + 0x1620 /
// 0x1640 / 0x1680 in the original (the local tables of the later fn_802FA3FC ...
// fn_802FCE74 come first and are not written yet).
// Draws frame `frame` of the "SOB " resource res at pos: res + 2 holds the
// little-endian start offsets of the frames, each frame 6-byte GBA OAM
// entries, drawn last to first as quads of the 4-bit tile images (mSpriteTexObjs_0xb5c,
// palettes mSpriteTluts_0x25c; the set is params' field_0x1e) scaled by (scaleX,
// scaleY). params' bytes 0x21 / 0x22 queue the sprite instead (fn_802F654C /
// fn_802F6298); field_0x30 adds the effect of addFadeSprite_802F6800.
void TileMap_804AA858::drawSobSprite_802F86CC(const JGeometry::TVec3f* pos, void* res, s32 frame,
                                   SpriteParams_801F5AE0* params, f32 scaleX, f32 scaleY) {
    s32 i;
    // The GX texture maps of the (palette & 1, priority) images.
    static const GXTexMapID lbl_80470F60[8] = {
        GX_TEXMAP4, GX_TEXMAP5, GX_TEXMAP6, GX_TEXMAP7, GX_TEXMAP0, GX_TEXMAP1, GX_TEXMAP2, GX_TEXMAP3,
    };
    static const GXTlut lbl_80470F80[16] = {
        GX_TLUT0, GX_TLUT1, GX_TLUT2,  GX_TLUT3,  GX_TLUT4,  GX_TLUT5,  GX_TLUT6,  GX_TLUT7,
        GX_TLUT8, GX_TLUT9, GX_TLUT10, GX_TLUT11, GX_TLUT12, GX_TLUT13, GX_TLUT14, GX_TLUT15,
    };
    // The GBA sprite sizes in 8-pixel tiles (width, height) by shape and size.
    static const s32 lbl_80470FC0[3][4][2] = {
        {{1, 1}, {2, 2}, {4, 4}, {8, 8}},
        {{2, 1}, {4, 1}, {4, 2}, {8, 4}},
        {{1, 2}, {1, 4}, {2, 4}, {4, 8}},
    };

    if (!mDrawSprites_0x2364) {
        return;
    }
    if (params != NULL && params->field_0x21 && fn_802F654C(pos, res, frame, NULL, NULL, params)) {
        return;
    }
    if (params != NULL && params->field_0x22 && fn_802F6298(pos, res, frame, NULL, NULL, params)) {
        return;
    }
    u8* data = (u8*)res;
    s32 start = data[frame * 2 + 2] | data[frame * 2 + 3] << 8;
    s32 end = data[frame * 2 + 4] | data[frame * 2 + 5] << 8;
    s32 count = (end - start) / 6;
    Mtx mtx;
    SpriteParams_801F5AE0 tmp;
    JGeometry::TVec3f out;
    SpriteObj_802F86CC obj;
    SpriteObj_802F86CC* oam = &obj;
    SpriteParams_801F5AE0* outParams;
    bool loaded;
    s32 lastPriority = -1;
    s32 lastPalette = -1;
    fn_802F5570(pos, params, &out, &outParams, mtx, &tmp);
    f32 offset;
    if (outParams != NULL) {
        offset = getDrawOffset(outParams, &out);
    } else {
        offset = 0.0f;
    }
    fn_802F91AC(&out, outParams, &loaded, offset);
    fn_802F8F0C(outParams);
    s32 dy = 4.0f * (1.0f - scaleY);
    s32 dx = 4.0f * (1.0f - scaleX);
    for (i = count - 1; i >= 0; i--) {
        SobObj_802F86CC* entry = (SobObj_802F86CC*)(data + start) + i;
        oam->mY = entry->mY;
        oam->mAffine = entry->affine();
        oam->mMode = entry->mode();
        oam->mMosaic = entry->mosaic();
        oam->mColor256 = entry->color256();
        oam->mShape = entry->shape();
        oam->mX = entry->mX | (entry->mX & 0x80) << 1;
        if (i != 0) {
            oam->mY += dy;
            oam->mX += dx;
        }
        oam->mAffineIndex = entry->affineIndex();
        oam->mHFlip = entry->hflip();
        oam->mVFlip = entry->vflip();
        oam->mSize = entry->size();
        oam->mTile = entry->mTileLow | entry->tileHigh() << 8;
        oam->mPriority = entry->priority();
        if (outParams != NULL) {
            oam->mPalette = outParams->field_0x0[entry->palette()];
        } else {
            oam->mPalette = entry->palette();
        }
        oam->mAffineParam = 0;
        s32 priority = oam->mPriority;
        if (lastPriority != priority || lastPalette != oam->mPalette) {
            lastPriority = priority;
            lastPalette = oam->mPalette;
            s32 set = 0;
            if (outParams != NULL) {
                set = outParams->field_0x1e;
            }
            GXLoadTlut(&mSpriteTluts_0x25c[set][priority][lastPalette], lbl_80470F80[lastPalette]);
            GXLoadTexObj(&mSpriteTexObjs_0xb5c[set][priority][lastPalette], lbl_80470F60[(lastPalette & 1) << 2 | priority]);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, lbl_80470F60[(lastPalette & 1) << 2 | priority], GX_COLOR_NULL);
        }
        f32 x, y, z, u0, v0, u1, v1, w, h;
        w = lbl_80470FC0[oam->mShape][oam->mSize][0] * 8;
        h = lbl_80470FC0[oam->mShape][oam->mSize][1] * 8;
        if (oam->mX & 0x100) {
            x = (s16)(oam->mX | 0xFE00);
        } else {
            x = (u8)oam->mX;
        }
        y = 0.0f;
        z = -(f32)(s8)oam->mY;
        if (!loaded) {
            x += out.x;
            y += out.y + offset;
            z += out.z + offset;
        }
        u0 = (8.0f * (oam->mTile & 0x1F) + 0.5f) / 256.0f;
        v0 = (8.0f * (oam->mTile & 0x3E0) / 32.0f + 0.5f) / 256.0f;
        if (oam->mHFlip) {
            u1 = u0;
            u0 = (w - 1.0f) / 256.0f + u0;
        } else {
            u1 = (w - 1.0f) / 256.0f + u0;
        }
        if (oam->mVFlip) {
            v1 = v0;
            v0 = (h - 1.0f) / 256.0f + v0;
        } else {
            v1 = (h - 1.0f) / 256.0f + v0;
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(x, y, z);
        GXTexCoord2f32(u0, v0);
        GXPosition3f32(x + w * scaleX, y, z);
        GXTexCoord2f32(u1, v0);
        GXPosition3f32(x + w * scaleX, y, z - h * scaleY);
        GXTexCoord2f32(u1, v1);
        GXPosition3f32(x, y, z - h * scaleY);
        GXTexCoord2f32(u0, v1);
        GXEnd();
    }
    if (params != NULL && params->field_0x30 != -1) {
        addFadeSprite_802F6800(pos, res, frame, NULL, NULL, params);
    }
}

// Whether pos lies in the visible area (top-down x, y - z) of the game view.
static inline bool isOnScreen(const JGeometry::TVec3f* pos) {
    f32 x = pos->x;
    f32 y = pos->y - pos->z;
    GameView_804A9950* view = getGameView_802D6A9C();
    bool onScreen = false;
    if (x >= view->mVisibleBox.i.x && y >= view->mVisibleBox.i.y && x < view->mVisibleBox.f.x &&
        y < view->mVisibleBox.f.y)
    {
        onScreen = true;
    }
    return onScreen;
}

// Draws the "TIMG" image res centred on pos. With params' field_0x23 (and no
// matrix, on screen) it is drawn as 8 x 8 cells lit by the ground grid
// mHeightGrid_0x100 / mHeightGridColors_0x108; with a matrix and field_0x25 as a quad turned by
// the matrix and tilted by 45 degrees; else as an upright quad. With params'
// field_0x24 and mUseFilterTex_0xe450 a further TEV stage multiplies in the player's
// mFilterTex_0xe428 texture. params' bytes 0x21 / 0x22 queue it instead;
// field_0x30 adds the effect of addFadeSprite_802F6800.
// FIXME: 92.76 %, missing/extra; behaviour near.
void TileMap_804AA858::drawTimgImage_802F745C(const JGeometry::TVec3f* pos, void* res, SpriteParams_801F5AE0* params) {
    if (!mDrawSprites_0x2364) {
        return;
    }
    if (params != NULL && params->field_0x21 && fn_802F654C(pos, NULL, 0, res, NULL, params)) {
        return;
    }
    if (params != NULL && params->field_0x22 && fn_802F6298(pos, NULL, 0, res, NULL, params)) {
        return;
    }
    JUTTexture tex((const ResTIMG*)res, 0);
    f32 w = tex.getWidth();
    f32 h = tex.getHeight();
    bool multiply = false;
    bool shaded = false;
    if (params != NULL && params->field_0x24) {
        shaded = true;
    }
    if (shaded && mUseFilterTex_0xe450) {
        multiply = true;
    }
    gGameRoot2_8053AB10->fn_8013B1E8();
    tex.load(GX_TEXMAP0);
    JGeometry::TVec3f out;
    fn_802F5040(pos, params, &out);
    f32 halfW = 0.5f * w;
    f32 halfH = 0.5f * h;
    f32 s0 = pos->x - halfW;
    f32 t0 = pos->y - halfH;
    if (params != NULL && params->mMtx != NULL) {
        s0 += params->mMtx[0][3];
        t0 += params->mMtx[1][3];
    }
    s0 /= 128.0f;
    t0 /= 128.0f;

    if (params != NULL && params->field_0x23 && params->mMtx == NULL &&
        !getGameView_802D6A9C()->isInTransition_802DCD0C() && isOnScreen(pos))
    {
        f32 du = 8.0f / w;
        s32 cols = 0.125f * w;
        s32 rows = 0.125f * h;
        out.x -= halfW;
        f32 dv = 8.0f / h;
        out.y -= halfH;
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetNumChans(1);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_CPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_KONST, GX_CA_RASA, GX_CA_APREV);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevDirect(GX_TEVSTAGE1);
        GXSetNumTevStages(2);
        if (multiply) {
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
            GXSetNumTexGens(2);
            s32 player;
            if (isGameModeSet() && gGameRoot_8053AAF8->field_0x4 != NULL) {
                player = getGameView_802D6A9C()->field_0x50;
            } else {
                player = 0;
            }
            mFilterTex_0xe428[player]->load(GX_TEXMAP1);
            GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
            GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
            GXSetTevDirect(GX_TEVSTAGE2);
            GXSetNumTevStages(3);
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, cols * rows * 4);
        for (s32 j = 0; j < rows; j++) {
            f32 v0 = j * dv;
            s32 gy = 0.125f * (out.y + j * 8 - out.z - mLayerOrigin_0x2368.y);
            if (gy < 0) {
                gy = 0;
            } else if (gy > 64) {
                gy = 64;
            }
            // the original scales row (gy * 65) and gx separately; it recomputes pt's
            // offset where ours copies it (the 2 extra instructions left)
            s32 row = gy * 65;
            f32 v1 = v0 + dv;
            f32 t2 = (j * 8) / 128.0f + t0;
            f32 t3 = 0.0625f + t2;
            for (s32 i = 0; i < cols; i++) {
                f32 u0 = i * du;
                s32 gx = 0.125f * (out.x + i * 8 - mLayerOrigin_0x2368.x);
                if (gx < 0) {
                    gx = 0;
                } else if (gx > 64) {
                    gx = 64;
                }
                JGeometry::TVec3f* pt = *mHeightGrid_0x100[mHeightGridIndex_0x2388] + row + gx;
                JUtility::TColor* color = mHeightGridColors_0x108[mHeightGridIndex_0x2388] + row + gx;
                f32 s2 = (i * 8) / 128.0f + s0;
                f32 s3 = 0.0625f + s2;
                GXPosition3f32(pt->x + mLayerOrigin_0x2368.x, out.z + (pt->y + mLayerOrigin_0x2368.y), pt->z + out.z);
                GXColor4u8(color->r, color->g, color->b, color->a);
                GXTexCoord2f32(u0, v0);
                GXTexCoord2f32(s2, t2);
                pt = *mHeightGrid_0x100[mHeightGridIndex_0x2388] + row + gx + 1;
                color = mHeightGridColors_0x108[mHeightGridIndex_0x2388] + row + gx + 1;
                GXPosition3f32(pt->x + mLayerOrigin_0x2368.x, out.z + (pt->y + mLayerOrigin_0x2368.y), pt->z + out.z);
                GXColor4u8(color->r, color->g, color->b, color->a);
                f32 u1 = u0 + du;
                GXTexCoord2f32(u1, v0);
                GXTexCoord2f32(s3, t2);
                pt = *mHeightGrid_0x100[mHeightGridIndex_0x2388] + row + gx + 66;
                color = mHeightGridColors_0x108[mHeightGridIndex_0x2388] + row + gx + 66;
                GXPosition3f32(pt->x + mLayerOrigin_0x2368.x, out.z + (pt->y + mLayerOrigin_0x2368.y), pt->z + out.z);
                GXColor4u8(color->r, color->g, color->b, color->a);
                GXTexCoord2f32(u1, v1);
                GXTexCoord2f32(s3, t3);
                pt = *mHeightGrid_0x100[mHeightGridIndex_0x2388] + row + gx + 65;
                color = mHeightGridColors_0x108[mHeightGridIndex_0x2388] + row + gx + 65;
                GXPosition3f32(pt->x + mLayerOrigin_0x2368.x, out.z + (pt->y + mLayerOrigin_0x2368.y), pt->z + out.z);
                GXColor4u8(color->r, color->g, color->b, color->a);
                GXTexCoord2f32(u0, v1);
                GXTexCoord2f32(s2, t3);
            }
        }
        GXEnd();
    } else if (params != NULL && params->mMtx != NULL && params->field_0x25) {
        f32 q = 0.5f * halfH;
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        if (multiply) {
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
            GXSetNumTexGens(2);
            s32 player;
            if (isGameModeSet() && gGameRoot_8053AAF8->field_0x4 != NULL) {
                player = getGameView_802D6A9C()->field_0x50;
            } else {
                player = 0;
            }
            mFilterTex_0xe428[player]->load(GX_TEXMAP1);
            GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
            GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
            GXSetTevDirect(GX_TEVSTAGE1);
            GXSetNumTevStages(2);
        }
        JGeometry::TVec3f corners[4];
        JGeometry::TVec3f r;
        JGeometry::TVec3f c0(-halfW, -q, q);
        PSMTXMultVecSR(params->mMtx, &c0, &corners[0]);
        JGeometry::TVec3f c1(halfW, -q, q);
        PSMTXMultVecSR(params->mMtx, &c1, &corners[1]);
        JGeometry::TVec3f c2(halfW, q, -q);
        PSMTXMultVecSR(params->mMtx, &c2, &corners[2]);
        JGeometry::TVec3f c3(-halfW, q, -q);
        PSMTXMultVecSR(params->mMtx, &c3, &corners[3]);
        f32 x = out.x + params->mMtx[0][3];
        f32 y = out.y + params->mMtx[1][3];
        f32 s2 = (x - halfW) / 128.0f;
        f32 t2 = (y - q) / 128.0f;
        f32 s3 = (halfW + x) / 128.0f;
        f32 t3 = (q + y) / 128.0f;
        Mtx rot;
        rot[0][3] = 0.0f;
        rot[1][3] = 0.0f;
        rot[2][3] = 0.0f;
        f32 tilt = 0.7853982f;
        f32 sn = sin(tilt);
        f32 cs = cos(tilt);
        rot[0][0] = 1.0f;
        rot[0][1] = 0.0f;
        rot[0][2] = 0.0f;
        rot[1][0] = 0.0f;
        rot[1][1] = cs;
        rot[1][2] = -sn;
        rot[2][0] = 0.0f;
        rot[2][1] = sn;
        rot[2][2] = cs;
        for (s32 i = 0; i < 4; i++) {
            PSMTXMultVecSR(rot, &corners[i], &r);
            f32 d = 128.0f - r.z;
            d = d >= 1.0f ? d : 1.0f;
            f32 scale = 128.0f / d;
            corners[i].x = out.x + (scale * corners[i].x + params->mMtx[0][3]);
            corners[i].y = out.y + (corners[i].y + params->mMtx[1][3]);
            corners[i].z = out.z + (corners[i].z + params->mMtx[2][3]);
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(corners[0].x, corners[0].y, corners[0].z);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(s2, t2);
        GXPosition3f32(corners[1].x, corners[1].y, corners[1].z);
        GXTexCoord2f32(1.0f, 0.0f);
        GXTexCoord2f32(s3, t2);
        GXPosition3f32(corners[2].x, corners[2].y, corners[2].z);
        GXTexCoord2f32(1.0f, 1.0f);
        GXTexCoord2f32(s3, t3);
        GXPosition3f32(corners[3].x, corners[3].y, corners[3].z);
        GXTexCoord2f32(0.0f, 1.0f);
        GXTexCoord2f32(s2, t3);
        GXEnd();
    } else {
        out.x -= halfW;
        out.z -= halfH;
        GXSetClipMode(GX_CLIP_ENABLE);
        if (multiply) {
            GXClearVtxDesc();
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
            GXSetNumTexGens(2);
            s32 player;
            if (isGameModeSet() && gGameRoot_8053AAF8->field_0x4 != NULL) {
                player = getGameView_802D6A9C()->field_0x50;
            } else {
                player = 0;
            }
            mFilterTex_0xe428[player]->load(GX_TEXMAP1);
            GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
            GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
            GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
            GXSetTevDirect(GX_TEVSTAGE1);
            GXSetNumTevStages(2);
            f32 s1 = w / 128.0f + s0;
            f32 t1 = h / 128.0f + t0;
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(out.x, out.y, out.z + h);
            GXTexCoord2f32(0.0f, 0.0f);
            GXTexCoord2f32(s0, t0);
            GXPosition3f32(out.x + w, out.y, out.z + h);
            GXTexCoord2f32(1.0f, 0.0f);
            GXTexCoord2f32(s1, t0);
            GXPosition3f32(out.x + w, out.y, out.z);
            GXTexCoord2f32(1.0f, 1.0f);
            GXTexCoord2f32(s1, t1);
            GXPosition3f32(out.x, out.y, out.z);
            GXTexCoord2f32(0.0f, 1.0f);
            GXTexCoord2f32(s0, t1);
            GXEnd();
        } else {
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(out.x, out.y, out.z + h);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(out.x + w, out.y, out.z + h);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(out.x + w, out.y, out.z);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(out.x, out.y, out.z);
            GXTexCoord2f32(0.0f, 1.0f);
            GXEnd();
        }
        GXSetClipMode(GX_CLIP_DISABLE);
    }
    if (params != NULL && params->field_0x30 != -1) {
        addFadeSprite_802F6800(pos, NULL, 0, res, NULL, params);
    }
}

// Draws the 16 x 16 block map res (little-endian u16 block numbers, 0 empty)
// at pos: block n is the 2 x 2 tiles field_0x24[n * 4 ...] (GBA BG entries:
// tile column / row of field_0x4[0], flips, palette), drawn one palette at a
// time (field_0x18[0]) as 8 x 8 quads; with mUseFilterTex_0xe450 a second TEV stage
// multiplies in the player's mFilterTex_0xe428 texture. params' bytes 0x21 / 0x22
// queue it instead; field_0x30 adds the effect of addFadeSprite_802F6800.
void TileMap_804AA858::drawBlockMap_802F6CF4(const JGeometry::TVec3f* pos, void* res, SpriteParams_801F5AE0* params) {
    static const GXTlut lbl_80471020[16] = {
        GX_TLUT0, GX_TLUT1, GX_TLUT2,  GX_TLUT3,  GX_TLUT4,  GX_TLUT5,  GX_TLUT6,  GX_TLUT7,
        GX_TLUT8, GX_TLUT9, GX_TLUT10, GX_TLUT11, GX_TLUT12, GX_TLUT13, GX_TLUT14, GX_TLUT15,
    };
    GXTlutObj tluts[16];
    s32 counts[16];
    GXTexObj tex;
    JGeometry::TVec3f out;

    if (!mDrawSprites_0x2364) {
        return;
    }
    if (params != NULL && params->field_0x21 && fn_802F654C(pos, NULL, 0, NULL, res, params)) {
        return;
    }
    if (params != NULL && params->field_0x22 && fn_802F6298(pos, NULL, 0, NULL, res, params)) {
        return;
    }
    gGameRoot2_8053AB10->fn_8013B1E8();
    fn_802F5040(pos, params, &out);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(2);
    if (mUseFilterTex_0xe450) {
        s32 player;
        if (isGameModeSet() && gGameRoot_8053AAF8->field_0x4 != NULL) {
            player = getGameView_802D6A9C()->field_0x50;
        } else {
            player = 0;
        }
        mFilterTex_0xe428[player]->load(GX_TEXMAP1);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevDirect(GX_TEVSTAGE1);
        GXSetNumTevStages(2);
    }
    for (int i = 0; i < 16; i++) {
        GXInitTlutObj(&tluts[i], mTilePalettes_0x18[0] + i * 0x20, GX_TL_RGB5A3, 16);
        GXLoadTlut(&tluts[i], lbl_80471020[i]);
    }
    for (int i = 0; i < 16; i++) {
        counts[i] = 0;
    }
    u8* data = (u8*)res;
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            s32 index = y * 16 + x;
            u16 block = data[index * 2] | data[index * 2 + 1] << 8;
            if (block != 0) {
                for (int j = 0; j < 2; j++) {
                    for (int i = 0; i < 2; i++) {
                        counts[(mTileDefs_0x24[block * 4 + j * 2 + i] >> 12) & 0xF]++;
                    }
                }
            }
        }
    }
    for (int palette = 0; palette < 16; palette++) {
        if (counts[palette] > 0) {
            GXInitTexObjCI(&tex, mTileImages_0x4[0], 0x80, 0x200, GX_TF_C4, GX_CLAMP, GX_CLAMP, GX_FALSE,
                           lbl_80471020[palette]);
            GXLoadTexObj(&tex, GX_TEXMAP0);
            GXBegin(GX_QUADS, GX_VTXFMT0, counts[palette] * 4);
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 16; x++) {
                    s32 index = y * 16 + x;
                    u16 block = data[index * 2] | data[index * 2 + 1] << 8;
                    if (block == 0) {
                        continue;
                    }
                    for (int j = 0; j < 2; j++) {
                        for (int i = 0; i < 2; i++) {
                            u16 tile = mTileDefs_0x24[block * 4 + j * 2 + i];
                            if (((tile >> 12) & 0xF) != palette) {
                                continue;
                            }
                            f32 x0 = (x * 2 + i) * 8;
                            f32 y0 = (y * 2 + j) * 8;
                            f32 z0 = out.z;
                            x0 += out.x;
                            y0 += out.y;
                            f32 u0 = (8.0f * (tile & 0xF) + 0.501f) / 128.0f;
                            f32 v0 = (8.0f * ((tile >> 4) & 0x3F) + 0.501f) / 512.0f;
                            f32 u1;
                            f32 v1;
                            f32 sOffset = 0.0f;
                            f32 s0 = ((x * 2 + i) * 8) / 128.0f + sOffset;
                            f32 t0 = ((y * 2 + j) * 8) / 128.0f + sOffset;
                            f32 s1 = 0.0625f + s0;
                            f32 t1 = 0.0625f + t0;
                            if (tile & 0x400) {
                                u1 = u0;
                                u0 = 0.05453125f + u0;
                            } else {
                                u1 = 0.05453125f + u0;
                            }
                            if (tile & 0x800) {
                                v1 = v0;
                                v0 = 0.013632813f + v0;
                            } else {
                                v1 = 0.013632813f + v0;
                            }
                            GXPosition3f32(x0, y0, z0);
                            GXTexCoord2f32(u0, v0);
                            GXTexCoord2f32(s0, t0);
                            GXPosition3f32(8.0f + x0, y0, z0);
                            GXTexCoord2f32(u1, v0);
                            GXTexCoord2f32(s1, t0);
                            GXPosition3f32(8.0f + x0, 8.0f + y0, z0);
                            GXTexCoord2f32(u1, v1);
                            GXTexCoord2f32(s1, t1);
                            GXPosition3f32(x0, 8.0f + y0, z0);
                            GXTexCoord2f32(u0, v1);
                            GXTexCoord2f32(s0, t1);
                        }
                    }
                }
            }
            GXEnd();
        }
    }
    if (params != NULL && params->field_0x30 != -1) {
        addFadeSprite_802F6800(pos, NULL, 0, NULL, res, params);
    }
}

// Copies the tiles of layer src to layer dst.
void TileMap_804AA858::fn_802F6BBC(s32 src, s32 dst) {
    u16* from;
    if (src >= 0 && src < 4) {
        from = mLayerGrid[src];
    } else if (src >= 4 && src < 8) {
        from = mLayerGrid2[src - 4];
    } else {
        from = mLayerGrid[src];
    }
    u16* to;
    if (dst >= 0 && dst < 4) {
        to = mLayerGrid[dst];
    } else if (dst >= 4 && dst < 8) {
        to = mLayerGrid2[dst - 4];
    } else {
        to = mLayerGrid[dst];
    }
    for (int i = 0; i < 0x1000; i++) {
        to[i] = from[i];
    }
}

// FIXME: 57.44 %, missing/extra; same loads/stores, but the original reuses the already loaded params bytes 0x1c/0x1d
// (two fewer lbz), keeps six registers live (stmw r26) and schedules differently, which shifts every later row.
u8 TileMap_804AA858::addFadeSprite_802F6800(const JGeometry::TVec3f* pos, void* res, s32 frame, void* image,
                                 void* res3, SpriteParams_801F5AE0* params) {
    static const GXColor lbl_80471060[18] = {
        {0xFF, 0xFF, 0xFF, 0xBF}, {0xFF, 0xFF, 0xFF, 0xBF}, {0xFF, 0xFF, 0xFF, 0xBF},
        {0xFF, 0xFF, 0xFF, 0xBF}, {0xFF, 0xFF, 0xFF, 0xBF}, {0xFF, 0xFF, 0xFF, 0xBF},
        {0xFF, 0xFF, 0xFF, 0xBF}, {0xFF, 0xFF, 0xFF, 0xBF}, {0xFF, 0xFF, 0xFF, 0xBF},
        {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0x78}, {0xFF, 0xFF, 0xFF, 0x7F},
        {0xFF, 0xFF, 0xFF, 0xBF}, {0xFF, 0xFF, 0xFF, 0xBF}, {0x00, 0x00, 0x00, 0xBF},
        {0x96, 0x96, 0x96, 0xFF}, {0xFF, 0x7F, 0x00, 0xFF}, {0xFF, 0xFF, 0xFF, 0xBF},
    };
    static const GXColor lbl_804710A8[18] = {
        {0x3F, 0x9F, 0x3F, 0x00}, {0x9F, 0x3F, 0x3F, 0x00}, {0x3F, 0x3F, 0x9F, 0x00},
        {0x8F, 0x2F, 0x8F, 0x00}, {0x3F, 0x9F, 0x3F, 0x00}, {0x9F, 0x3F, 0x3F, 0x00},
        {0x3F, 0x3F, 0x9F, 0x00}, {0x8F, 0x2F, 0x8F, 0x00}, {0x9F, 0x7F, 0x7F, 0x00},
        {0x00, 0x7F, 0xFF, 0x00}, {0x32, 0x32, 0x32, 0x00}, {0x7F, 0x7F, 0x7F, 0x00},
        {0x7F, 0x7F, 0x7F, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00},
        {0x64, 0x64, 0x46, 0x00}, {0xFF, 0x27, 0x00, 0x00}, {0x7F, 0x7F, 0x7F, 0x00},
    };
    static const s32 lbl_804710F0[18] = {
        20, 20, 20, 20, 45, 45, 45, 45, 20, 30, 20, 20, 35, 45, 20, 10, 30, 20,
    };
    static const f32 lbl_80471138[18] = {
        1.0f, 1.0f, 1.0f, 1.0f, 2.2f, 2.2f, 2.2f, 2.2f, 1.0f,
        0.7f, 1.0f, 1.0f, 0.1f, 2.5f, 1.0f, 1.0f, 1.3f, 1.0f,
    };
    static const s32 lbl_80471180[18] = {
        4, 4, 4, 4, 4, 4, 4, 4, 4, 8, 4, 4, 4, 4, 4, 1, 4, 4,
    };

    s32 kind = params->field_0x30;
    bool result = false;
    s32 period = lbl_80471180[kind];
    if (field_0xbf98 && ((u32)res + (u32)image + (u32)res3) % (u32)period == (u32)(gGameRoot_8053AAF8->field_0x5c % period)) {
        for (int i = 0; i < 0x100; i++) {
            TimedSpriteEffect_803003AC* effect = &mFadeSprites_0x2398[i];
            if (effect->mTimer == 0) {
                effect->mTimer = lbl_804710F0[kind];
                effect->mScale = lbl_80471138[params->field_0x30];
                effect->mDuration = effect->mTimer;
                effect->mPos.set(*pos);
                effect->mRes = res;
                effect->mFrame = frame;
                effect->mImage = image;
                effect->field_0x24 = res3;
                const GXColor* c = &lbl_80471060[kind];
                effect->mColor.set(
                    (params->field_0x10.r * c->r) / 255,
                    (params->field_0x10.g * c->g) / 255,
                    (params->field_0x10.b * c->b) / 255,
                    (params->field_0x10.a * c->a) / 255);
                const GXColor* add = &lbl_804710A8[kind];
                effect->mAddColor.set(
                    params->field_0x14.r + add->r < 0xFF ? params->field_0x14.r + add->r : 0xFF,
                    params->field_0x14.g + add->g < 0xFF ? params->field_0x14.g + add->g : 0xFF,
                    params->field_0x14.b + add->b < 0xFF ? params->field_0x14.b + add->b : 0xFF,
                    params->field_0x14.a + add->a < 0xFF ? params->field_0x14.a + add->a : 0xFF);
                effect->mParams = *params;
                effect->mParams.field_0x2c = 0;
                effect->mParams.field_0x2d = 1;
                effect->mParams.field_0x2e = 0;
                effect->mParams.field_0x30 = -1;
                effect->mParams.field_0x38 = 0;
                effect->mParams.field_0x1c = params->field_0x1c;
                effect->mParams.field_0x1d = params->field_0x1d - 1;
                if (params->mMtx != NULL) {
                    JMath::gekko_ps_copy12(effect->mMtx, params->mMtx);
                    effect->mParams.mMtx = effect->mMtx;
                } else if (1.0f != effect->mScale) {
                    PSMTXIdentity(effect->mMtx);
                    effect->mParams.mMtx = effect->mMtx;
                }
                result = true;
                break;
            }
        }
    }
    return result;
}

// The same for mQueuedSprites_0xc220 (drawn by fn_802FF3F0), clearing byte 0x21.
// The u8 return with a bool local gives the original's final clrlwi (both bool and both u8 measured as different).
u8 TileMap_804AA858::fn_802F654C(const JGeometry::TVec3f* pos, void* res, s32 frame, void* image,
                                   void* res3, SpriteParams_801F5AE0* params) {
    bool result = false;
    if (mQueuedSpriteNum_0xd320 < 0x20) {
        QueuedSprite_8030029C* sprite = &mQueuedSprites_0xc220[mQueuedSpriteNum_0xd320];
        sprite->mPos.set(*pos);
        sprite->mRes = res;
        sprite->mFrame = frame;
        sprite->mImage = image;
        sprite->field_0x18 = res3;
        if (params != NULL) {
            sprite->mParams = *params;
            sprite->mParams.field_0x21 = 0;
            if (params->mMtx != NULL) {
                JMath::gekko_ps_copy12(sprite->mMtx, params->mMtx);
                sprite->mParams.mMtx = sprite->mMtx;
            }
        } else {
            sprite->mParams.reset();
        }
        mQueuedSpriteNum_0xd320++;
        result = true;
    }
    return result;
}

// Queues a sprite on mLateQueuedSprites_0xd324 (drawn by fn_802FF2D8) with a copy of params
// (its byte 0x22 cleared, its matrix copied into the entry), else the default
// parameters; false when the queue is full.
// The u8 return with a bool local gives the original's final clrlwi (both bool and both u8 measured as different).
u8 TileMap_804AA858::fn_802F6298(const JGeometry::TVec3f* pos, void* res, s32 frame, void* image,
                                   void* res3, SpriteParams_801F5AE0* params) {
    bool result = false;
    if (mLateQueuedSpriteNum_0xe424 < 0x20) {
        QueuedSprite_8030029C* sprite = &mLateQueuedSprites_0xd324[mLateQueuedSpriteNum_0xe424];
        sprite->mPos.set(*pos);
        sprite->mRes = res;
        sprite->mFrame = frame;
        sprite->mImage = image;
        sprite->field_0x18 = res3;
        if (params != NULL) {
            sprite->mParams = *params;
            sprite->mParams.field_0x22 = 0;
            if (params->mMtx != NULL) {
                JMath::gekko_ps_copy12(sprite->mMtx, params->mMtx);
                sprite->mParams.mMtx = sprite->mMtx;
            }
        } else {
            sprite->mParams.reset();
        }
        mLateQueuedSpriteNum_0xe424++;
        result = true;
    }
    return result;
}

// Starts an effect of `kind` at pos in a free slot of mHeightGridEffects_0xbf9c, else in
// the one with the smallest timer; kind 3 also keeps the normalized dir.
void TileMap_804AA858::startHeightGridEffect_802F601C(const JGeometry::TVec3f* pos, s32 kind, const JGeometry::TVec3f* dir,
                               f32 scaleX, f32 scaleY) {
    s32 minTimer = -1;
    s32 minIndex = 0;
    s32 index = -1;
    for (s32 i = 0; i < 16; i++) {
        cls_803003A8* slot = &mHeightGridEffects_0xbf9c[i];
        if (slot->mKind == 0) {
            index = i;
            break;
        }
        if (minTimer < 0 || minTimer > slot->mTimer) {
            minTimer = slot->mTimer;
            minIndex = i;
        }
    }
    if (index < 0) {
        index = minIndex;
    }
    cls_803003A8* slot = &mHeightGridEffects_0xbf9c[index];
    slot->mKind = kind;
    slot->mPos.set(*pos);
    slot->field_0x14 = scaleX;
    slot->field_0x18 = scaleY;
    switch (kind) {
    case 2:
        slot->mTimer = 60;
        break;
    case 1:
        slot->mTimer = 5;
        break;
    case 3:
        slot->mTimer = 18;
        slot->field_0x1c.set(dir->x, dir->y, dir->z);
        slot->field_0x1c.normalize();
        break;
    case 4:
        slot->mKind = 5;
        slot->field_0x14 = -slot->field_0x14;
        slot->mTimer = 1;
        break;
    case 5:
        slot->mTimer = 1;
        break;
    case 6:
        slot->mTimer = 300;
        break;
    }
}

// The scale of a sprite at height z (callers pass mPos.z; fn_802F5040 inlines it).
f32 fn_802F5FF4(f32 z) {
    f32 h;
    if (z >= 96.0f) {
        h = 96.0f;
    } else {
        h = z;
    }
    return 192.0f / (192.0f - h);
}

// FIXME: 99.01 %, regalloc-only; behaviour clean.
// Register allocation only: the 8.0f literal and mLayerOrigin_0x2368.y swap f5/f6 (and fy is in f6, not f7).
f32 TileMap_804AA858::getHeightAt_802F5E9C(const JGeometry::TVec3f* pos) {
    f32 z = pos->z;
    if (mHeightGridEffectNum_0xc21c > 0 && pos->x >= mLayerOrigin_0x2368.x &&
        pos->x < mLayerOrigin_0x2368.x + 8.0f * mHeightGridCellsX_0x2380 && pos->y >= mLayerOrigin_0x2368.y &&
        pos->y < mLayerOrigin_0x2368.y + 8.0f * mHeightGridCellsY_0x2384)
    {
        f32 dx = pos->x - mLayerOrigin_0x2368.x;
        f32 dy = pos->y - mLayerOrigin_0x2368.y;
        s32 ix = 0.125f * dx;
        s32 iy = 0.125f * dy;
        f32 fx = 0.125f * (dx - 8.0f * ix);
        f32 fy = 0.125f * (dy - 8.0f * iy);
        JGeometry::TVec3f* p = &mHeightGrid_0x100[mHeightGridIndex_0x2388][iy][ix];
        f32 top = p[0].z * (1.0f - fx) + p[1].z * fx;
        f32 bottom = (1.0f - fx) * p[65].z + fx * p[66].z;
        z += (1.0f - fy) * top + fy * bottom;
    }
    return z;
}

// The twelve elements of m, row by row.
static inline void setMtxElements(Mtx m, f32 xx, f32 xy, f32 xz, f32 tx, f32 yx, f32 yy, f32 yz, f32 ty,
                                  f32 zx, f32 zy, f32 zz, f32 tz) {
    m[0][0] = xx;
    m[0][1] = xy;
    m[0][2] = xz;
    m[0][3] = tx;
    m[1][0] = yx;
    m[1][1] = yy;
    m[1][2] = yz;
    m[1][3] = ty;
    m[2][0] = zx;
    m[2][1] = zy;
    m[2][2] = zz;
    m[2][3] = tz;
}

u8 TileMap_804AA858::fn_802F58A8(const JGeometry::TVec3f* pos, Mtx mtx) {
    bool result = false;
    if (mHeightGridEffectNum_0xc21c > 0 && pos->x >= mLayerOrigin_0x2368.x &&
        pos->x < mLayerOrigin_0x2368.x + 8.0f * mHeightGridCellsX_0x2380 && pos->y >= mLayerOrigin_0x2368.y &&
        pos->y < mLayerOrigin_0x2368.y + 8.0f * mHeightGridCellsY_0x2384)
    {
        f32 dx = pos->x - mLayerOrigin_0x2368.x;
        f32 dy = pos->y - mLayerOrigin_0x2368.y;
        s32 ix = 0.125f * dx;
        s32 iy = 0.125f * dy;
        f32 fx = 0.125f * (dx - 8.0f * ix);
        f32 fy = 0.125f * (dy - 8.0f * iy);
        f32 invFx = 1.0f - fx;
        f32 invFy = 1.0f - fy;
        JGeometry::TVec3f* p = &mHeightGrid_0x100[mHeightGridIndex_0x2388][iy][ix];
        JGeometry::TVec3f v;
        v.set(p[0]);
        v.scale(invFx);
        JGeometry::TVec3f top;
        top.set(p[1]);
        top.scale(fx);
        top.add(v);
        top.scale(invFy);
        v.set(p[65]);
        v.scale(invFx);
        JGeometry::TVec3f point;
        point.set(p[66]);
        point.scale(fx);
        point.add(v);
        point.scale(fy);
        point.add(top);
        v.sub(p[1], p[0]);
        JGeometry::TVec3f side;
        side.cross(v, JGeometry::TVec3f(0.0f, 1.0f, 0.0f));
        side.normalize();
        side.scale(invFy);
        v.sub(p[66], p[65]);
        JGeometry::TVec3f front;
        front.cross(v, JGeometry::TVec3f(0.0f, 1.0f, 0.0f));
        front.normalize();
        front.scale(fy);
        front.add(side);
        front.y = 0.0f;
        front.normalize();
        side.cross(JGeometry::TVec3f(0.0f, 1.0f, 0.0f), front);
        setMtxElements(mtx, side.x, 0.0f, front.x, point.x - dx,
                       side.y, 1.0f, front.y, point.y - dy,
                       side.z, 0.0f, front.z, point.z);
        result = true;
    }
    return result;
}

// FIXME: 99.34 %, regalloc-only; behaviour clean.
// Register allocation only, as in getHeightAt_802F5E9C (inlined here):
// 8.0f and pos->x swap f5/f6.
// The position (out) and parameters (*outParams) a sprite at pos is drawn
// with: on the height grid's tilt (fn_802F58A8, params' matrix concatenated
// into tmp) for field_0x38 2 or no params, raised by the height (getHeightAt_802F5E9C)
// for 1, else unchanged.
void TileMap_804AA858::fn_802F5570(const JGeometry::TVec3f* pos, SpriteParams_801F5AE0* params,
                                    JGeometry::TVec3f* out, SpriteParams_801F5AE0** outParams, Mtx mtx,
                                    SpriteParams_801F5AE0* tmp) {
    if (params == NULL || params->field_0x38 == 2) {
        if (fn_802F58A8(pos, mtx)) {
            if (params != NULL) {
                *tmp = *params;
                if (tmp->mMtx != NULL) {
                    PSMTXConcat(tmp->mMtx, mtx, mtx);
                }
            }
            tmp->mMtx = mtx;
            *outParams = tmp;
        } else {
            *outParams = params;
        }
        out->set(*pos);
    } else if (params->field_0x38 == 1) {
        out->set(pos->x, pos->y, pos->z + getHeightAt_802F5E9C(pos));
        *outParams = params;
    } else {
        out->set(*pos);
        *outParams = params;
    }
}

// FIXME: 92.05 %, missing/extra + reloc-name; behaviour near.
// Still differs: the table loop's setup (the original keeps slot * 4 in r25 and
// adds it to each table base) and register allocation.
void TileMap_804AA858::fn_802F53F4(const s32 slot, const cls_804AA858Sub11C* record) {
    if (record->f.mValid == 0) {
        return;
    }
    if (record->f.mKind == 5 || record->f.mKind == 14) {
        *field_0x11c[slot] = *record;
        if (record->f.mMode == 2) {
            field_0x134[slot] = record->f.field_0x4.mOdd.field_0x5_7;
        } else if (record->f.mMode == 3) {
            field_0x130[slot] = record->f.field_0x4.mOdd.field_0x4_5;
        }
        if (record->f.mMode & 1) {
            for (int i = 0; i < 4; i++) {
                lbl_80506DA8[slot][i] = (record->f.field_0x4.mOdd.field_0x6 >> (i * 2)) & 3;
                lbl_80506DB8[slot][i] = (record->f.field_0x4.mOdd.field_0x7_4 >> i) & 1;
                lbl_80506DC8[slot][i] = (record->f.field_0x4.mOdd.field_0x7_0 >> i) & 1;
                lbl_80506DD8[slot] = getRepresentativePlayer_8022EA0C(slot);
            }
        }
    }
    field_0x12c[slot] = 1;
    fn_803068D0(field_0x11c[slot]);
}

void fn_802F5040(const JGeometry::TVec3f* pos, SpriteParams_801F5AE0* params, JGeometry::TVec3f* out) {
    f32 offset;
    if (params != NULL) {
        offset = getDrawOffset(params, pos);
    } else {
        offset = 0.0f;
    }
    if ((params == NULL || params->mMtx == NULL || !params->field_0x25) &&
        ((params != NULL && params->mMtx != NULL) ||
         (0.0f != pos->z && (params == NULL || params->field_0x1f))))
    {
        Mtx m;
        if (params != NULL && params->mMtx != NULL) {
            JMath::gekko_ps_copy12(m, params->mMtx);
        } else {
            PSMTXIdentity(m);
        }
        if (0.0f != pos->z && (params == NULL || params->field_0x1f)) {
            f32 scale = fn_802F5FF4(pos->z);
            m[0][0] *= scale;
            m[1][0] *= scale;
            m[2][0] *= scale;
            m[0][1] *= scale;
            m[1][1] *= scale;
            m[2][1] *= scale;
            m[0][2] *= scale;
            m[1][2] *= scale;
            m[2][2] *= scale;
            m[0][3] *= scale;
            m[1][3] *= scale;
            m[2][3] *= scale;
        }
        m[0][3] += pos->x;
        m[1][3] += pos->y + offset;
        m[2][3] += pos->z + offset;
        gGameRoot2_8053AB10->fn_8013B3CC(m);
        out->x = out->y = out->z = 0.0f;
    } else {
        gGameRoot2_8053AB10->fn_8013B3F0();
        out->set(pos->x, pos->y + offset, pos->z + offset);
    }
    gGameRoot2_8053AB10->fn_8013B1E8();
    if (params != NULL && params->field_0x34 == 1) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    } else if (params != NULL && params->field_0x34 == 2) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_DSTALPHA, GX_BL_INVDSTALPHA, GX_LO_NOOP);
    } else {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    if (params != NULL) {
        GXSetTevColor(GX_TEVREG0, params->field_0x10);
        GXSetTevColor(GX_TEVREG1, params->field_0x14);
        GXSetZMode(params->field_0x26, GX_LEQUAL, params->field_0x2c);
    }
    if (params != NULL && params->field_0x2d) {
        GXSetAlphaUpdate(GX_TRUE);
    }
}
