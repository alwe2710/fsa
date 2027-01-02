#include "game/GameAudio.h"
#include "game/ActorManager.h"
#include "game/GameView.h"
#include "game/Map.h"
#include "game/act/tu_801F9484.h"
#include "game/GameGlobals.h"
#include "game/RotMatrix.h"
#include "game/BgRewrite.h"
#include "game/Player.h"
#include "game/VecEpsilon.h"
#include "JSystem/JMath/JMath.h"
#include <float.h>

// 0x8033571C.
void IronBallHoming_804AB9C0::init() {
    mLife = 0x80;
    field_0xb0 = 0x42304;
    if (mSpawnParam_0x90 & 1) {
        field_0x250 = 1;
        mBox.set(-8.0f, -4.0f, 8.0f, 12.0f);
        mMapBox_0x80.set(-14.0f, -8.0f, 14.0f, 20.0f);
    } else {
        field_0x250 = 0;
        mBox.set(-4.0f, -3.0f, 4.0f, 5.0f);
        mMapBox_0x80.set(-7.0f, -6.0f, 7.0f, 8.0f);
    }
    field_0x94 = (mSpawnParam_0x90 >> 4) & 1;
    field_0x234 = 0.0f;
    field_0x238 = 0.0f;
    field_0x23c = 0.0f;
    field_0x240 = 1.0f;
    field_0x260.z = 0.0f;
    field_0x260.y = 0.0f;
    field_0x260.x = 0.0f;
    if (field_0x94 == 0) {
        field_0x230 = 0;
    } else {
        field_0x230 = 5;
        mPos.z = 100.0f;
    }
    field_0x24c = 0;
    field_0x248 = 10;
    field_0x244 = 100;
    field_0x254 = 0;
    field_0x258 = 0;
    field_0x25c = 0;
    field_0x26c = 0;
    field_0xb8 = 1;
}

// 0x80335688.
bool IronBallHoming_804AB9C0::isBlocked_0x4C(s32 layer, const JGeometry::TVec3f* pos) {
    s32 tile = getTileCollisionCode_8022461C(pos, layer);
    if (field_0x230 != 3 && (tile == 0xC || tile == 3 || tile == 0xE)) {
        if (field_0x230 != 7) {
            field_0x25c = 30;
        }
        field_0x230 = 7;
        return false;
    }
    if (tile != 0 && tile != 0x22) {
        return true;
    }
    return false;
}

// 0x80334A04.
void IronBallHoming_804AB9C0::update() {
    u16 angle = 0;
    s32 player;
    JGeometry::TVec3f pos;
    JGeometry::TVec3f offset;
    mPos.add(mVel_0x3c);
    // Breaks the 'SBAL' tiles ahead of the ball along three angles. The original never sets
    // offset.z: 0x80334A78 reads it (psq_l f0, 0x18(r1)) and nothing in update writes
    // sp+0x18. Harmless, because fn_802A1688 only uses x and y.
    if (mSpawnParam_0x90 & 1) {
        pos = mPos;
        offset.x = 25.0f * JMath::sincosTable_.sinShort(field_0x26c);
        offset.y = 25.0f * JMath::sincosTable_.cosShort(field_0x26c);
        pos.add(offset);
        gBgRewrite_8053AC98->fn_802A1688(&pos, mLayer_0x4, 'SBAL');
        pos = mPos;
        offset.x = 25.0f * JMath::sincosTable_.sinShort((u16)(field_0x26c + 0x1500));
        offset.y = 25.0f * JMath::sincosTable_.cosShort((u16)(field_0x26c + 0x1500));
        pos.add(offset);
        gBgRewrite_8053AC98->fn_802A1688(&pos, mLayer_0x4, 'SBAL');
        pos = mPos;
        offset.x = 25.0f * JMath::sincosTable_.sinShort((u16)(field_0x26c - 0x1500));
        offset.y = 25.0f * JMath::sincosTable_.cosShort((u16)(field_0x26c - 0x1500));
        pos.add(offset);
        gBgRewrite_8053AC98->fn_802A1688(&pos, mLayer_0x4, 'SBAL');
    } else {
        pos = mPos;
        offset.x = 13.0f * JMath::sincosTable_.sinShort(field_0x26c);
        offset.y = 13.0f * JMath::sincosTable_.cosShort(field_0x26c);
        pos.add(offset);
        gBgRewrite_8053AC98->fn_802A1688(&pos, mLayer_0x4, 'SBAL');
        pos = mPos;
        offset.x = 13.0f * JMath::sincosTable_.sinShort((u16)(field_0x26c + 0x1500));
        offset.y = 13.0f * JMath::sincosTable_.cosShort((u16)(field_0x26c + 0x1500));
        pos.add(offset);
        gBgRewrite_8053AC98->fn_802A1688(&pos, mLayer_0x4, 'SBAL');
        pos = mPos;
        offset.x = 13.0f * JMath::sincosTable_.sinShort((u16)(field_0x26c - 0x1500));
        offset.y = 13.0f * JMath::sincosTable_.cosShort((u16)(field_0x26c - 0x1500));
        pos.add(offset);
        gBgRewrite_8053AC98->fn_802A1688(&pos, mLayer_0x4, 'SBAL');
    }
    u8 hitWall = sweepMapBox_801F2618(NULL, false);
    findTargetPlayer_801EEC98(mSerial, &angle, NULL, NULL, &player, 0, 1);
    if (player >= 0) {
        field_0x260 = *getPlayerPos_8023E724(player);
    }
    if (0.0f == mPos.z && field_0x230 != 7) {
        bool hit;
        if (field_0x250 == 1) {
            hit = damagePlayersInBox_801F2B7C(mParamAtcp_0x114, -1, 5) != 0;
        } else {
            hit = damagePlayersInBox_801F2B7C(mParamAtcp_0x114, -1, 4) != 0;
        }
        if (hit) {
            mVel_0x3c.set(-mVel_0x3c.x, -mVel_0x3c.y, 0.0f);
            field_0x244 = 20;
            field_0x230 = 3;
        }
    }
    switch (field_0x230) {
    case 0:
        field_0x244--;
        if (field_0x244 <= 0) {
            field_0x230 = 1;
            field_0x244 = 0;
        }
        break;
    case 1:
        angle = 0;
        // Turn toward the last player position seen, or away from a wall for 10 frames.
        if (field_0x254 == 0 && player >= 0) {
            if (hitWall) {
                field_0x26c += 0x2000;
                field_0x254 = 10;
            }
        } else if (epsilonEquals(field_0x260, JGeometry::TVec3f(0.0f, 0.0f, 0.0f), 32.0f * FLT_EPSILON)) {
            field_0x26c = 0;
        } else {
            field_0x26c = (s32)(JMath::atanTable_.atan2_(field_0x260.x - mPos.x, field_0x260.y - mPos.y) *
                                (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
        }
        field_0x254--;
        field_0x244++;
        field_0x23c = (f32)(field_0x244 * field_0x244) / 25.0f;
        if (field_0x244 >= 5) {
            field_0x230 = 2;
        }
        if (player >= 0 ||
            !epsilonEquals(field_0x260, JGeometry::TVec3f(0.0f, 0.0f, 0.0f), 32.0f * FLT_EPSILON)) {
            mVel_0x3c.x = field_0x23c * JMath::sincosTable_.sinShort(field_0x26c);
            mVel_0x3c.y = field_0x23c * JMath::sincosTable_.cosShort(field_0x26c);
        } else {
            mVel_0x3c.x = 0.0f;
            mVel_0x3c.y = 0.0f;
        }
        field_0x248--;
        break;
    case 2:
        angle = 0;
        if (field_0x254 == 0 && player >= 0) {
            if (hitWall) {
                field_0x26c += 0x2000;
                field_0x254 = 10;
            }
        } else if (epsilonEquals(field_0x260, JGeometry::TVec3f(0.0f, 0.0f, 0.0f), 32.0f * FLT_EPSILON)) {
            field_0x26c = 0;
        } else {
            field_0x26c = (s32)(JMath::atanTable_.atan2_(field_0x260.x - mPos.x, field_0x260.y - mPos.y) *
                                (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
        }
        field_0x254--;
        if (player >= 0 ||
            !epsilonEquals(field_0x260, JGeometry::TVec3f(0.0f, 0.0f, 0.0f), 32.0f * FLT_EPSILON)) {
            mVel_0x3c.x = JMath::sincosTable_.sinShort(field_0x26c);
            mVel_0x3c.y = JMath::sincosTable_.cosShort(field_0x26c);
        } else {
            mVel_0x3c.x = 0.0f;
            mVel_0x3c.y = 0.0f;
        }
        field_0x248--;
        break;
    case 3:
    case 4:
        field_0x244--;
        if (mVel_0x3c.squared() > 0.01f) {
            addCalc2_801F71A4(&mVel_0x3c.x, 0.0f, 0.05f, 0.05f);
            addCalc2_801F71A4(&mVel_0x3c.y, 0.0f, 0.05f, 0.05f);
        }
        if (field_0x244 <= 0) {
            field_0x230 = 0;
            mVel_0x3c.x = mVel_0x3c.y = mVel_0x3c.z = 0.0f;
            field_0x244 = 90;
        }
        break;
    case 5:
        if (isScreenFlagSet_0x34()) {
            mPos.z = 100.0f;
            field_0x230 = 6;
        }
        break;
    case 6:
        mVel_0x3c.z -= 0.5f;
        if (mVel_0x3c.z <= -6.0f) {
            mVel_0x3c.z = -6.0f;
        }
        if (mPos.z <= 0.0f && mVel_0x3c.z < 0.0f) {
            mPos.z = mVel_0x3c.x = mVel_0x3c.y = mVel_0x3c.z = 0.0f;
            field_0x230 = 0;
            field_0x244 = 40;
            if (mSpawnParam_0x90 & 1) {
                getGameView_802D6A9C()->fn_802D79E8(mLayer_0x4, 8.0f, 0.0f, false);
            } else {
                getGameView_802D6A9C()->fn_802D79E8(mLayer_0x4, 4.0f, 0.0f, false);
            }
            startSound_801F0E34(0x3000F, 0);
        }
        break;
    case 7:
        if (field_0x25c > 0) {
            field_0x25c--;
        } else {
            field_0x240 -= 0.02f;
            mVel_0x3c.scale(0.98f);
            if (field_0x240 < 0.1f) {
                mVel_0x3c.x = mVel_0x3c.y = mVel_0x3c.z = 0.0f;
                if (vfunc_0x54() < 0) {
                    markDead_801F3668();
                } else {
                    field_0x240 = 1.0f;
                    mPos.z = 1000.0f;
                    field_0x230 = 6;
                }
            }
        }
        break;
    }
    if (field_0x230 == 1 || field_0x230 == 2) {
        if (field_0x248 <= 5) {
            field_0x24c = 1;
            if (field_0x248 <= 0) {
                field_0x248 = 10;
                field_0x24c = 0;
            }
        }
        if (field_0x258 <= 0) {
            startSound_801F0E34(0x30019, 0);
            field_0x258 = 70;
        }
        field_0x258--;
    }
}

// 0x80334488.
void IronBallHoming_804AB9C0::draw() {
    if (field_0x230 == 5) {
        return;
    }
    SpriteParams_801F5AE0 shadow;
    SpriteParams_801F5AE0 params;
    Mtx mtx;
    PSMTXIdentity(mtx);
    shadow.field_0x1d = -1;
    if (field_0x230 == 7) {
        JGeometry::TVec3f rot(0.0f, 0.0f, 0.0f);
        setRotScaleMtx(mtx, field_0x240, rot);
        params.mMtx = mtx;
    }
    if (field_0x250 == 0) {
        if (field_0x230 != 7) {
            JGeometry::TVec3f pos(mPos.x, 3.0f + mPos.y, 0.0f);
            if (mLayer_0x4 < 8) {
                void* res = gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SOB ', "kage_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, 0, &shadow, 1.0f, 1.0f);
            }
        }
        s32 frame = field_0x24c + 0x25;
        if (mLayer_0x4 < 8) {
            void* res = gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SOB ', "enemy_both_sob.bin");
            gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&mPos, res, frame, &params, 1.0f, 1.0f);
        }
        fn_80307AC8(mSerial, mLayer_0x4, &mPos, field_0x24c + 0x25, 0, 0, -1);
    } else {
        if (field_0x230 != 7) {
            JGeometry::TVec3f pos(mPos.x, 12.0f + mPos.y, 0.0f);
            if (mLayer_0x4 < 8) {
                void* res = gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SOB ', "kage_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, 3, &shadow, 2.0f, 1.0f);
            }
        }
        s32 frame = field_0x24c + 0x27;
        if (mLayer_0x4 < 8) {
            void* res = gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SOB ', "enemy_both_sob.bin");
            gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&mPos, res, frame, &params, 1.0f, 1.0f);
        }
        fn_80307AC8(mSerial, mLayer_0x4, &mPos, field_0x24c + 0x27, 0, 0, -1);
    }
}

// 0x80334378.
s32 IronBallHoming_804AB9C0::vfunc_0x54() {
    s32 serial = -1;
    while (true) {
        serial = getActorManager_801F856C()->findNextActorById_801F78F4('WARP', serial);
        if (serial < 0) {
            break;
        }
        ActorBase_804A5770* warp = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
        if (warp == NULL) {
            continue;
        }
        u32 param = warp->mSpawnParam_0x90;
        if ((param & 0xFF) != 7) {
            continue;
        }
        s32 layer = (param >> 24) & 7;
        f32 baseX;
        f32 baseY;
        if (layer == 0) {
            GameView_804A9950* view = getGameView_802D6A9C();
            baseX = view->mVisibleBox.i.x;
            baseY = view->mVisibleBox.i.y;
        } else {
            baseY = 0.0f;
            baseX = 0.0f;
            layer += 7;
        }
        JGeometry::TVec3f dest(8.0f + ((f32)((param >> 13) & 0x1F8) + baseX), 8.0f + ((f32)((param >> 5) & 0x1F8) + baseY), 0.0f);
        fn_801F349C(layer, &dest);
        break;
    }
    return serial;
}

// Destructor at 0x80334318.
IronBallHoming_804AB9C0::~IronBallHoming_804AB9C0() {}
