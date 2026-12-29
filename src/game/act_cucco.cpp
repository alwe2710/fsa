#include "game/ActorId.h"
#include "portable/FloatConv.h"
#include "game/ActorManager.h"
#include "game/Effect.h"
#include "game/GameView.h"
#include "game/GameGlobals.h"
#include "game/GameAudio.h"
#include "game/Map.h"
#include "game/Player.h"
#include "game/PlayerBit.h"
#include "game/SpriteParams.h"
#include "JSystem/JMath/JMath.h"
#include "std/math.h"
#include "game/ViewLayer.h"
#include "game/act/act_cucco.h"
#include "game/act/act_magic_circle.h"
#include "game/act/act_warp.h"
#include "game/act/act_wizzrobe.h"
#include "game/GameMath.h"

// Cucco's Vec members are plain (see act_cucco.h).
static inline void setVec(Vec& dst, const JGeometry::TVec3f& src) {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

Cucco_804AB8C0::~Cucco_804AB8C0() {
    releaseEmitter_801EE434(mEmitter2f4);
    releaseEmitter_801EE434(mEmitter2f8);
    releaseEmitter_801EE434(mEmitter2fc);
    releaseEmitter_801EE434(mEmitter300);
}

// FIXME(shotgun): 94.63 %, scheduling+regalloc; behaviour clean.
void Cucco_804AB8C0::init() {
    u16 angle = 0;
    mBox.i.x = -7.0f;
    mBox.i.y = -7.0f;
    mBox.f.x = 7.0f;
    mBox.f.y = 7.0f;
    mMapBox_0x80.i.x = -7.0f;
    mMapBox_0x80.i.y = -7.0f;
    mMapBox_0x80.f.x = 7.0f;
    mMapBox_0x80.f.y = 7.0f;
    field_0x254 = 0;
    field_0x258 = 0;
    field_0x25c = 0;
    field_0x260 = 0;
    field_0x234 = 0;
    field_0x238 = 0;
    field_0x23c = 0;
    field_0x240 = 0;
    field_0x244 = 0;
    field_0x248 = 0;
    field_0x24c = 0;
    field_0x250 = 0;
    field_0x94 = (mSpawnParam_0x90 >> 4) & 0xF;
    field_0x25c = (mSpawnParam_0x90 >> 8) & 3;
    field_0x2a1 = (mSpawnParam_0x90 >> 12) & 1;
    field_0x2a2 = (mSpawnParam_0x90 >> 13) & 1;
    field_0x2a3 = (mSpawnParam_0x90 >> 15) & 1;
    field_0x2a7 = (mSpawnParam_0x90 >> 14) & 1;
    field_0x2a8 = 0;
    if (isScreenFlagSet_0x34() == true) {
        field_0x2a7 = 0;
    }
    field_0x2a4[0] = 1;
    field_0x2a4[1] = 1;
    field_0x290 = mSpawnParam_0x90 & 0xF;
    setVec(field_0x2d0, mPos);
    mLife = 1000;
    field_0x264 = 0;
    field_0x26c = 0;
    field_0x29c = (s32)(65536.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1());
    field_0x29e = 0;
    field_0x288 = 0xFF;
    field_0x2b0 = 0.0f;
    field_0x2ac = 0;
    field_0x298 = 0;
    field_0x270 = 0;
    field_0x274 = 0;
    field_0x278 = 0;
    field_0x27c = 0x32;
    field_0x280 = 0;
    field_0x2dc = mPos;
    field_0x294 = mLayer_0x4;
    field_0x268 = 10;
    mEmitter2f4 = NULL;
    mEmitter2f8 = NULL;
    mEmitter2fc = NULL;
    mEmitter300 = NULL;
    field_0x2a0 = 1;
    field_0x2a9 = 1;
    field_0x2b4 = 0.3f;
    field_0x28c = 1;
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        field_0x28c = 4;
        s32 players = gGameRoot_8053AAF8->getPlayerCount_80138A30();
        for (s32 i = 0; i < players; i++) {
            u32 bits = (gGameRoot_8053AAF8->field_0x83 >> (i * 2)) & 3;
            if (bits == 2) {
                field_0x2a0 = 0;
                break;
            }
        }
    }
    field_0x2a4[2] = 0;
    field_0x2b8.x = 0.0f;
    field_0x2b8.y = 0.0f;
    field_0x2b8.z = 0.0f;
    mVel_0x3c.set(0.0f, 0.0f, 0.0f);
    field_0x2c4.x = field_0x2c4.y = field_0x2c4.z = 0.0f;
    field_0x184 = 20.0f;
    field_0x284 = 0;
    field_0x2e8 = mPos;
    switch (field_0x290) {
    case 1: {
        s32 player;
        findTargetPlayer_801EEC98(mSerial, &angle, NULL, NULL, &player, 0, field_0x28c);
        field_0x240 = 10;
        if (player == -1) {
            GameView_804A9950* view = getGameView_802D6A9C();
            f32 midX = 0.5f * (view->mVisibleBox.i.x - view->mVisibleBox.f.x) + view->mVisibleBox.f.x;
            f32 midY = 0.5f * (view->mVisibleBox.i.y - view->mVisibleBox.f.y) + view->mVisibleBox.f.y;
            angle = (s32)(JMath::atanTable_.atan2_(midX - mPos.x, midY - mPos.y) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
        }
        field_0x2b8.x = 3.0f * JMath::sincosTable_.sinShort(angle);
        field_0x2b8.y = 3.0f * JMath::sincosTable_.cosShort(angle);
        if (field_0x2b8.x >= 0.0f) {
            mDir_0x98 = 0;
        } else {
            mDir_0x98 = 1;
        }
        field_0x2a4[2] = 1;
        field_0x230 = 7;
        break;
    }
    case 2:
    case 3:
    case 8:
        field_0x230 = 3;
        break;
    case 4:
        field_0x290 = 1;
        field_0x240 = 1000;
        field_0x230 = 6;
        break;
    case 5:
        field_0xb8 = 2;
        field_0x290 = 0;
        fn_8023061C(field_0x25c, false);
        if (fn_8022F9E4(field_0x25c, mSerial, false, false) == 1) {
            field_0x230 = 3;
        } else {
            field_0x230 = 2;
        }
        break;
    case 6:
    case 7:
        field_0x230 = 0;
        field_0xb8 = 2;
        if (field_0x290 == 7) {
            field_0x290 = 6;
            field_0x230 = 1;
            if (field_0x2a2 == 1) {
                field_0x240 = (s32)(200.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0xC8;
            } else {
                field_0x240 = (s32)(100.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0x64;
            }
        }
        break;
    default:
        field_0x230 = 0;
        field_0xb8 = 2;
        break;
    }
}

void Cucco_804AB8C0::vfunc_0x10() {
    s32 next;
    ActorBase_804A5770* other;
    s32 serial = -1;
    if (field_0x16c == -1) {
        return;
    }
    while (true) {
        next = getActorManager_801F856C()->findNextActorById_801F78F4(ACTOR_NIWA, serial);
        serial = next;
        if (next < 0) {
            return;
        }
        other = getActorManager_801F856C()->findActorBySerial_801F666C(next);
        if (other == NULL) {
            continue;
        }
        if (other->mSerial == mSerial) {
            continue;
        }
        if (other->field_0x16c != field_0x16c) {
            continue;
        }
        if (isOutsideView_801F6758(16.0f, &other->mPos, other->mLayer_0x4) && other->field_0xc4 != 1) {
            continue;
        }
        mAlive = false;
        return;
    }
}

// Not in the binary: fn_80332A60 inlines it.
inline bool Cucco_804AB8C0::checkActorHit() {
    ActorBase_804A5770* other;
    s32 serial;
    bool hit = false;
    serial = getActorManager_801F856C()->findOverlappingActor_801F82CC(this, field_0x195, 32.0f);
    if (serial >= 0 && serial != mSerial) {
        other = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
        bool isFlame = false;
        if (other == NULL) {
            return false;
        }
        if (other->mActorId == ACTOR_FLME) {
            isFlame = true;
        }
        if (isFlame) {
            JGeometry::TVec3f from;
            from.zero();
            other->getBoxCenter_801F3128((JGeometry::TVec2f*)&from);
            from -= other->mVel_0x3c;
            hit = takeHit_801F37AC(other->mParamAtcn_0x118, &from, 0, other->field_0x168, other->field_0x110);
        }
        if (hit) {
            other->field_0x164 = 1;
        }
    }
    return hit;
}

void Cucco_804AB8C0::fn_80332A60() {
    if (updateHitReaction_801F3D94(true) == 0 && field_0x284 <= 0 && !field_0xc4) {
        field_0xb0 = 0x41302;
        if (field_0x268 > 0) {
            JGeometry::TBox2f box = mBox;
            JGeometry::TVec2f center;
            center.x = mPos.x;
            center.y = mPos.y;
            box.addPos(center);
            s32 result = 0;
            if (checkActorHit()) {
                result = 2;
            } else if (checkActorHit_801F2DB4('NULL', ACTOR_FLME, NULL) || checkPlayerAttacks_801F2FAC() ||
                       fn_801A4D1C(mSerial, &box, &center) || fn_801A6108(mSerial, &box, &center) ||
                       fn_801A4F5C(mSerial, &box, &center) || fn_801A46FC(mSerial, &box, &center))
            {
                result = 1;
            }
            if (result > 0) {
                if (field_0x2a2 == 1) {
                    field_0x240 = (s32)(200.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0xC8;
                } else {
                    field_0x240 = (s32)(100.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0x64;
                }
                if (!(getGameView_802D6A9C()->mStage_0x4 == 1 && getGameView_802D6A9C()->mLevel_0x8 == 2)) {
                    field_0x268--;
                }
                if (field_0x2a1 == 0) {
                    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x348, 0, 0, NULL, NULL, true, 1.0f);
                } else {
                    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0xD2, 0, 0, NULL, NULL, true, 1.0f);
                }
                startSound_801F0E34(0x40001, 0);
                if (field_0x268 == 0) {
                    field_0x240 = (s32)(200.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0xC8;
                }
                if (result == 1 || field_0x268 == 0) {
                    field_0x238 = 0;
                    field_0x258 = 0;
                    mPos.z = 0.0f;
                    mVel_0x3c.z = 0.0f;
                    if (PSVECMag(&mVel_0x3c) > 4.0f) {
                        mVel_0x3c.normalize();
                        mVel_0x3c.scale(4.0f);
                    }
                } else {
                    field_0x238 = field_0x240;
                    field_0x258 = 0;
                    mPos.z = 0.0f;
                    mVel_0x3c.z = 0.0f;
                    field_0x2b8 = mVel_0x3c;
                    field_0x2b8.normalize();
                    f32 speed = 2.0f;
                    if (field_0x2a3 == 1) {
                        speed = 4.0f;
                    }
                    field_0x2b8.scale(speed);
                }
                field_0x230 = 1;
            }
        }
        field_0xb0 = 0x1000;
    }
}

void Cucco_804AB8C0::fn_803324A8() {
    f32 outDist = 0.0f;
    s32 outDir = -1;
    u16 outAngle = 0;
    if (field_0x290 == 6 && field_0x230 == 0 && mPos.z < 8.0f && field_0x284 <= 0) {
        findTargetPlayer_801EEC98(mSerial, NULL, &outDir, &outDist, NULL, 0, 0);
        if (outDist < 48.0f && outDir >= 0) {
            if (field_0x2a2 == 1) {
                field_0x240 = (s32)(200.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0xC8;
            } else {
                field_0x240 = (s32)(100.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0x64;
            }
            if (field_0x2a1 == 0) {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x348, 0, 0, NULL, NULL, true, 1.0f);
            } else {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0xD2, 0, 0, NULL, NULL, true, 1.0f);
            }
            startSound_801F0E34(0x40001, 0);
            field_0x238 = 0;
            field_0x258 = 0;
            mPos.z = 0.0f;
            mVel_0x3c.z = 0.0f;
            field_0x2dc = mPos;
            field_0x294 = mLayer_0x4;
            field_0x230 = 1;
        } else {
            field_0x280 = 0;
        }
    }
    if (field_0x290 == 6 && field_0x230 == 1) {
        field_0x280++;
        if (field_0x240 % 4 == 0 && field_0x290 == 6) {
            f32 dx = mPos.x - field_0x2dc.x;
            f32 dy = mPos.y - field_0x2dc.y;
            field_0x294 = mLayer_0x4;
            field_0x2dc = mPos;
            f32 distSq = square(dx) + square(dy);
            if (field_0x294 != mLayer_0x4 || !(distSq < 5.0f)) {
                field_0x280 = 0;
                return;
            }
        }
        if ((field_0x2a3 == 1 && field_0x280 >= 10) || (field_0x2a3 == 0 && field_0x280 >= 0x2D)) {
            findTargetPlayer_801EEC98(mSerial, &outAngle, &outDir, &outDist, NULL, 0, 0);
            if (outDir >= 0 &&
                ((field_0x2a3 == 0 && outDist < 64.0f) || (field_0x2a3 == 1 && outDist < 96.0f)))
            {
                field_0x238 = 0x32;
                if (field_0x2a2 == 1) {
                    field_0x240 = (s32)(200.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0xC8;
                } else {
                    field_0x240 = (s32)(100.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0x64;
                }
                if (field_0x2a1 == 0) {
                    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x348, 0, 0, NULL, NULL, true, 1.0f);
                } else {
                    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0xD2, 0, 0, NULL, NULL, true, 1.0f);
                }
                startSound_801F0E34(0x40001, 0);
                f32 speed = 2.0f;
                if (field_0x2a3 == 1) {
                    speed = 4.0f;
                }
                if (!viewLayerFlag(mLayer_0x4) || field_0x2b4 == 0.0f) {
                    outAngle += (s32)(5461.0f * (2.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() - 1.0f));
                    field_0x2b8.x = speed * JMath::sincosTable_.sinShort(outAngle);
                    field_0x2b8.y = speed * JMath::sincosTable_.cosShort(outAngle);
                } else {
                    field_0x2b8.x = speed * JMath::sincosTable_.sinShort(outAngle);
                }
            }
            field_0x280 = 0;
        }
    }
}

// Not auto-inlined: update() calls fn_80332378 out of line in the original (docs/INLINING.md, pragma rule 1).
#pragma auto_inline off
u8 Cucco_804AB8C0::fn_80332378() {
    JGeometry::TVec3f out;
    out.z = 0.0f;
    out.y = 0.0f;
    out.x = 0.0f;
    u8 r = sweepMapBox_801F2618(&out, false);
    if (r == 1) {
        fn_801F11B4();
        if (viewLayerFlag(mLayer_0x4) == 1 && out.y < 0.0f) {
            field_0x2b8.y = 0.0f;
        }
    } else {
        if (field_0x270 > 0) {
            if (field_0x270 != field_0x274) {
                field_0x274 = field_0x270;
                field_0x278 = 5;
            } else {
                field_0x278 = field_0x278 - 1;
                if (field_0x278 <= 0) {
                    field_0x270 = 0;
                    field_0x274 = 0;
                }
            }
        }
        if (viewLayerFlag(mLayer_0x4) == 1 && field_0x2a9 == 1 && field_0x2b4 == 0.0f) {
            mVel_0x3c.y = 0.0f;
            field_0x2b8.y = 0.0f;
        }
    }
    return r;
}
#pragma auto_inline reset

// FIXME(shotgun): 99.91 %, scheduling+regalloc; behaviour clean.
void Cucco_804AB8C0::fn_80331E6C() {
    s32 hi;
    if (field_0x2a4[0] == 1) {
    s32 count;
    ActorBase_804A5770* other;
    s32 warpSerial = -1;
    s32 circleSerial = -1;
    if (field_0x230 == 3) {
        return;
    }
    count = getActorManager_801F856C()->mActorEnd;
    for (s32 i = 0; i < count; i++) {
        other = getActorManager_801F856C()->getActor(i);
        if (other != NULL && (other->mActorId == ACTOR_WARP || other->mActorId == ACTOR_CIRC) &&
            getField_0x4() == other->getField_0x4())
        {
            if (JGeometry::TUtil<f32>::sqrt(planarDistSq(other->mPos, mPos)) < 12.0f) {
                if (other->mActorId == ACTOR_WARP) {
                    if (other->getScreenFlagBit_0x3C() == 0 || other->isScreenFlagSet_0x34() == true) {
                        warpSerial = other->mSerial;
                        break;
                    }
                } else if (static_cast<MagicCircle_804A7960*>(other)->field_0x262 == 1) {
                    circleSerial = other->mSerial;
                    break;
                }
            }
        }
    }
    if (warpSerial < 0 && circleSerial < 0) {
        return;
    }
    JGeometry::TVec3f target;
    target.zero();
    s32 newLayer = 0;
    s32 code = 0;
    if (warpSerial >= 0) {
        Warp_804A6DC8* warp = static_cast<Warp_804A6DC8*>(getActorManager_801F856C()->findActorBySerial_801F666C(warpSerial));
        if (warp == NULL) {
            return;
        }
        target = warp->field_0x238;
        if (!viewLayerFlag(getField_0x4())) {
            target.z = mPos.z;
        }
        u32 arg = warp->mSpawnParam_0x90;
        hi = (arg >> 24) & 7;
        newLayer = hi == 0 ? hi : hi + 7;
        code = arg & 0x7F;
    } else if (circleSerial > 0) {
        MagicCircle_804A7960* circle = static_cast<MagicCircle_804A7960*>(getActorManager_801F856C()->findActorBySerial_801F666C(circleSerial));
        if (circle == NULL) {
            return;
        }
        target = circle->field_0x268;
        if (!viewLayerFlag(getField_0x4())) {
            target.z = mPos.z;
        }
        hi = (circle->mSpawnParam_0x90 >> 24) & 7;
        newLayer = hi == 0 ? hi : hi + 7;
        code = 6;
    }
    if (code == 6 || code == 0x14 || code == 4 || code == 0x20 || code == 0x24) {
        if (mPos.z >= 8.0f) {
            return;
        }
    } else {
        if (code == 0 || code == 3 || code == 0x15 || code == 0x23) {
            if (mVel_0x3c.y >= 0.0f) {
                return;
            }
        }
        if (code == 1 || code == 2) {
            if (mVel_0x3c.y <= 0.0f) {
                return;
            }
        }
        if ((code == 0x17 && mVel_0x3c.x <= 0.0f) || (code == 0x18 && mVel_0x3c.x >= 0.0f)) {
            return;
        }
    }
    mPos = target;
    mLayer_0x4 = newLayer;
    field_0x284 = 0x14;
    field_0x2e8 = target;
    field_0x2d0 = target;
    field_0x2a4[0] = 0;
    field_0x2a4[1] = 0;
    f32 mag = PSVECMag(&field_0x2b8);
    if (mag < 1.0f) {
        mag = 1.0f;
    } else if (mag > 3.0f) {
        mag = 3.0f;
    }
    f32 half = mag / 2.0f;
    if (code != 6 && code != 0x14) {
        mVel_0x3c.zero();
        field_0x2b8.zero();
        field_0x238 = 0x14;
        field_0x258 = 0;
    }
    switch (code) {
    case 0:
    case 3:
        mVel_0x3c.y = -half;
        field_0x2b8.y = -mag;
        break;
    case 1:
    case 2:
        mVel_0x3c.y = half;
        field_0x2b8.y = mag;
        break;
    case 0x17:
        mVel_0x3c.x = half;
        field_0x2b8.x = mag;
        break;
    case 0x18:
        mVel_0x3c.x = -half;
        field_0x2b8.x = -mag;
        break;
    }
    if (field_0x23c > 0) {
        field_0x23c = 0x14;
    }
    } else {
        field_0x284--;
        if (field_0x284 <= 0) {
            if (JGeometry::TUtil<f32>::sqrt(planarDistSq(field_0x2e8, mPos)) > 12.0f) {
                field_0x2a4[0] = 1;
            }
        }
    }
}

void Cucco_804AB8C0::fn_80331D38() {
    if (mPos.z < 8.0f && field_0x268 > 0) {
        JGeometry::TBox2f box;
        box.i.x = mBox.i.x;
        box.i.y = mBox.i.y;
        box.f.x = mBox.f.x;
        box.f.y = mBox.f.y;
        box.i.x += mPos.x;
        box.i.y += mPos.y;
        box.f.x += mPos.x;
        box.f.y += mPos.y;
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i) && fn_80239C00(i, &box, mLayer_0x4) && fn_8022F9E4(i, mSerial, true, false)) {
                mPos.z = 0.0f;
                field_0x258 = 0;
                field_0x238 = 0;
                field_0x240 = 0;
                field_0x2b8.x = 0.0f;
                field_0x2b8.y = 0.0f;
                field_0x2b8.z = 0.0f;
                mVel_0x3c.x = 0.0f;
                mVel_0x3c.y = 0.0f;
                mVel_0x3c.z = 0.0f;
                field_0x25c = field_0xc8;
                field_0xb8 = 2;
                field_0x230 = 3;
                break;
            }
        }
    }
}

// Not auto-inlined: update() calls fn_80331C24, fn_80331B40, fn_803319B8 out of line in the original (docs/INLINING.md, pragma rule 1).
#pragma auto_inline off
void Cucco_804AB8C0::fn_80331C24() {
    if (field_0x290 == 0 || field_0x290 == 6) {
        s32 tile = getTileCollisionCode_8022461C(&mPos, mLayer_0x4);
        if (tile == 0x39) {
            if (((field_0x230 == 0 && field_0x258 == 0) || field_0x230 == 1) && mPos.z < 4.0f) {
                startSound_801F0E34(0x4007F, 0);
                if (mEmitter2f8 == NULL) {
                    mEmitter2f8 = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4D2, 0, 3, NULL, NULL, true, 1.0f);
                } else {
                    setEmitterPos_8013CB44(mEmitter2f8, &mPos, 0, 3, true);
                }
                return;
            }
        }
        if (mEmitter2f8 != NULL) {
            mEmitter2f8->becomeInvalidEmitter();
            mEmitter2f8 = NULL;
        }
    }
}

void Cucco_804AB8C0::fn_80331B40() {
    if (field_0x2a3 == 1) {
        if (field_0x230 == 1) {
            if (mEmitter2fc == NULL) {
                mEmitter2fc = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x116, 0, 3, NULL, NULL, true, 1.0f);
            } else {
                setEmitterPos_8013CB44(mEmitter2fc, &mPos, 0, 3, true);
            }
        } else {
            if (mEmitter2fc != NULL) {
                mEmitter2fc->becomeInvalidEmitter();
                mEmitter2fc = NULL;
            }
            if (mEmitter300 != NULL) {
                mEmitter300->becomeInvalidEmitter();
                mEmitter300 = NULL;
            }
        }
    }
}

void Cucco_804AB8C0::fn_803319B8() {
    const s32 tbl[4] = {0, 1, 0, 1};
    field_0x264 = ((mDir_0x98 & 1) << 1) + tbl[field_0x254];
    if (field_0x230 == 9) {
        if (gGameRoot_8053AAF8->field_0x7f == 1) {
            field_0x264 += 4;
        } else {
            field_0x264 += 8;
        }
    } else if (field_0x2a3 == 1 && field_0x2a8 == 0 && (mPos.z > 8.0f || field_0x230 == 1)) {
        if (field_0x254 == 0) {
            if (mDir_0x98 & 1) {
                field_0x264 = 13;
            } else {
                field_0x264 = 12;
            }
            startSound_801F0E34(0x40001, 0);
        }
        if (!(field_0x254 & 1)) {
            if (field_0x2a1 == 0) {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x348, 0, 0, NULL, NULL, true, 1.0f);
            } else {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0xD2, 0, 0, NULL, NULL, true, 1.0f);
            }
        }
    }
}
#pragma auto_inline reset

// Whether the tile stops the Cucco; the edge codes block only the outer part of the tile.
static inline bool isTileBlocked(s32 code, s32 tile, const JGeometry::TVec3f* pos) {
    bool blocked = false;
    if (code == 3 && tile != 0xC) {
        blocked = false;
    } else if (code == 0x27 || code == 2 || code == 0x39) {
    } else if (code == 0x28 && (s32)pos->y % 16 > 4) {
    } else if (code == 0x29 && (s32)pos->y % 16 < 12) {
    } else if (code == 0x2C && (s32)pos->y % 16 > 4) {
    } else if (code == 0x2D && (s32)pos->y % 16 < 12) {
    } else if (code == 0x2A && (s32)pos->x % 16 > 4) {
    } else if (code == 0x2B && (s32)pos->x % 16 < 12) {
    } else if (code == 0x2E && (s32)pos->x % 16 > 4) {
    } else if (code == 0x2F && (s32)pos->x % 16 < 12) {
    } else {
        blocked = true;
    }
    return blocked;
}

// FIXME(shotgun): 99.53 %, missing/extra; behaviour near.
bool Cucco_804AB8C0::isBlocked_0x4C(s32 layer, const JGeometry::TVec3f* pos) {
    s32 serial = mSerial;
    CollisionBoxes_8020D58C* boxes = fn_8020D58C();
    if (boxes->mLists[boxes->field_0x1].containsPointOfOther_8020D6AC(layer, pos, serial, NULL) == 1) {
        return true;
    }
    if (isOutsideView_801F6758(-8.0f, pos, layer)) {
        return true;
    }
    s32 tile = getRawTile_80226850(pos, layer);
    if (tile == 0x19C || tile == 0x19D) {
        return true;
    }
    s32 code = getTileCollisionCode_8022461C(pos, layer);
    if (code == 0x20 && mPos.z > 8.0f) {
        return false;
    }
    if (code == 0x10 || code == 0x11 || code == 0x12 || code == 0x13 || code == 0x14 || code == 0x15 ||
        code == 0x16 || code == 0x17) {
        if (mPos.z > 8.0f) {
            field_0x270 = 300;
            return false;
        }
    }
    if (code == 0) {
        field_0x2b4 = 0.0f;
        return false;
    }
    const bool blocked = isTileBlocked(code, tile, pos);
    if (field_0x270 > 0) {
        if (blocked == 1) {
            field_0x270--;
        }
        return false;
    }
    return blocked;
}

// FIXME(shotgun): 99.67 %, missing/extra + reloc-name; behaviour drift.
void Cucco_804AB8C0::update() {
    if (field_0x230 == 2) {
        if (fn_8022F9E4(field_0x25c, mSerial, false, false) == 1) {
            field_0x230 = 3;
        }
        return;
    }
    if (field_0x2a7 == 1) {
        if (isScreenFlagSet_0x34() == true) {
            field_0x2a7 = 0;
        }
        return;
    }
    f32 outDist = 0.0f;
    s32 outDir = -1;
    s32 hit = 0;
    s32 r29 = -1;
    s32 r28 = -1;
    u16 outAngle = 0;
    s32 outPlayer = -1;
    field_0x26c++;
    mLife = 1000;
    if (mEmitter2f4 != NULL) {
        mEmitter2f4->becomeInvalidEmitter();
        mEmitter2f4 = NULL;
    }
    if (field_0x290 == 0 || field_0x290 == 6) {
        fn_80332A60();
        if (!field_0xc4) {
            fn_803324A8();
        }
    }
    addCalc2_801F71A4(&mVel_0x3c.x, field_0x2b8.x, 0.3f, 1.0f);
    addCalc2_801F71A4(&mVel_0x3c.y, field_0x2b8.y, 0.3f, 1.0f);
    addCalc2_801F71A4(&mVel_0x3c.z, field_0x2b8.z, 0.05f, 1.0f);
    u8 r27 = 0;
    mPos.add(mVel_0x3c);
    if (!field_0xc4 && (field_0x290 == 0 || field_0x290 == 6)) {
        r27 = fn_80332378();
        fn_80331E6C();
        fn_80331D38();
    }
    fn_80331C24();
    fn_80331B40();
    switch (field_0x230) {
    case 0:
        if (field_0x23c != 0) {
            if (field_0x23c < 10 && damagePlayersInBox_801F2B7C(mParamAtcp_0x114, -1, 5)) {
                if (mVel_0x3c.x != 0.0f) {
                    field_0x2b8.y = -3.0f;
                    field_0x2b8.z = 3.0f;
                } else if (mVel_0x3c.y != 0.0f) {
                    if ((s32)(2.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) != 0) {
                        field_0x2b8.x = 3.0f;
                    } else {
                        field_0x2b8.x = -3.0f;
                    }
                    field_0x2b8.z = 3.0f;
                }
                field_0x2c4 = field_0x2b8;
                field_0x2b8.z = 0.0f;
                field_0x2b8.y = 0.0f;
                field_0x2b8.x = 0.0f;
                mVel_0x3c.z = 0.0f;
                mVel_0x3c.y = 0.0f;
                mVel_0x3c.x = 0.0f;
                setVec(field_0x2d0, mPos);
                field_0x23c = 0x14;
                if (field_0x290 != 6) {
                    field_0x290 = 0xFFFF;
                    field_0x230 = 11;
                } else {
                    field_0x23c = 0;
                }
            } else if (r27) {
                field_0x23c = 0;
                setVec(field_0x2d0, mPos);
                field_0x2b8.x = 0.0f;
                field_0x2b8.y = 0.0f;
                field_0x2b8.z = 0.0f;
                field_0x2a4[1] = 1;
            }
        } else {
            if (field_0x238 == 0) {
                field_0x238 = (s32)(50.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0x32;
                field_0x258++;
                field_0x258 &= 1;
                field_0x2b8.x = 0.0f;
                field_0x2b8.y = 0.0f;
                field_0x2b8.z = 0.0f;
                if (field_0x2a4[1] == 0) {
                    setVec(field_0x2d0, mPos);
                    field_0x2a4[1] = 1;
                }
                if (field_0x258 == 0) {
                    f32 dx = mPos.x - field_0x2d0.x;
                    f32 dy = mPos.y - field_0x2d0.y;
                    if (sqrtf_80154378(dx * dx + dy * dy) > 48.0f && field_0x290 == 0) {
                        outAngle = (s32)(JMath::atanTable_.atan2_(-dx, -dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                    } else {
                        outAngle = (s32)(65536.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1());
                    }
                    f32 speed = 1.0f;
                    if (field_0x2a3 == 1) {
                        speed = 2.0f;
                    }
                    if (viewLayerFlag(mLayer_0x4) == 0 || field_0x2b4 == 0.0f) {
                        field_0x2b8.x = speed * JMath::sincosTable_.sinShort(outAngle);
                        field_0x2b8.y = speed * JMath::sincosTable_.cosShort(outAngle);
                    } else {
                        field_0x2b8.x = speed * JMath::sincosTable_.sinShort(outAngle);
                    }
                    if (field_0x2b8.x >= 0.0f) {
                        mDir_0x98 = 0;
                    } else {
                        mDir_0x98 = 1;
                    }
                }
            }
            if (mPos.z > 0.0f) {
                mVel_0x3c.z -= 1.0f;
            }
            if (mPos.z <= 0.0f) {
                mPos.z = 0.0f;
                setVec(field_0x2d0, mPos);
                field_0xb8 = 2;
                fn_803319B8();
                if (field_0x258 == 0) {
                    mVel_0x3c.z = 3.0f;
                }
            }
            s32 layer = mLayer_0x4;
            if (viewLayerFlag(layer) == 1) {
                if (field_0x23c <= 0) {
                    field_0x2b8.y += field_0x2b4;
                }
                if (field_0x2b4 == 0.0f) {
                    field_0x2a9 = 0;
                } else {
                    field_0x2a9 = 1;
                }
                field_0x2b4 = 0.3f;
                field_0xb8 = 2;
            }
        }
        break;
    case 1:
        if (field_0x240 == 0) {
            if (field_0x268 <= 0 && field_0x290 != 6) {
                findTargetPlayer_801EEC98(mSerial, &outAngle, NULL, NULL, NULL, 0, field_0x28c);
                field_0x240 = 10;
                field_0x2b8.x = -3.0f * JMath::sincosTable_.sinShort(outAngle);
                field_0x2b8.y = -3.0f * JMath::sincosTable_.cosShort(outAngle);
                field_0x2b8.z = 0.3f;
                if (field_0x2b8.x >= 0.0f) {
                    mDir_0x98 = 0;
                } else {
                    mDir_0x98 = 1;
                }
                field_0x230 = 7;
                field_0x290 = 1;
            } else {
                field_0x2b0 = 0.0f;
                field_0x268 = 10;
                field_0x230 = 0;
                fn_803319B8();
                setVec(field_0x2d0, mPos);
            }
        } else {
            if (field_0x238 == 0) {
                f32 dist = 0.0f;
                field_0x238 = 2;
                findTargetPlayer_801EEC98(mSerial, &outAngle, &outDir, &dist, NULL, 0, 0);
                if (outDir < 0 || field_0x174 > 0 || dist > 64.0f) {
                    outAngle = (s32)(JMath::atanTable_.atan2_(-(mPos.x - field_0x2d0.x), -(mPos.y - field_0x2d0.y)) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                }
                outAngle += 0x8000;
                if (r27 == 1) {
                    s32 dir;
                    if (field_0x2ac == 0) {
                        if (gGameRoot_8053AAF8->mRandom.get_ufloat_1() > 0.5f) {
                            dir = 1;
                        } else {
                            dir = -1;
                        }
                    } else {
                        dir = field_0x2ac;
                        if (field_0x2b0 >= dist) {
                            dir = -dir;
                        }
                    }
                    if (dir == 1) {
                        outAngle += 0x2000;
                        field_0x2ac = 1;
                    } else {
                        outAngle -= 0x2000;
                        field_0x2ac = -1;
                    }
                    field_0x2b0 = dist;
                    field_0x238 = 3;
                } else {
                    field_0x2b0 = 0.0f;
                }
                f32 speed = 2.0f;
                if (field_0x2a3 == 1) {
                    speed = 4.0f;
                }
                if (viewLayerFlag(mLayer_0x4) == 0 || field_0x2b4 == 0.0f) {
                    field_0x2b8.x = speed * JMath::sincosTable_.sinShort(outAngle);
                    field_0x2b8.y = speed * JMath::sincosTable_.cosShort(outAngle);
                } else {
                    field_0x2b8.x = speed * JMath::sincosTable_.sinShort(outAngle);
                }
            }
            if (field_0x250 <= 0) {
                if (field_0x2b8.x >= 0.0f) {
                    mDir_0x98 = 0;
                } else {
                    mDir_0x98 = 1;
                }
                field_0x250 = 10;
            }
            if (field_0x268 <= 0 && field_0x240 % 2 == 1) {
                if (field_0x2a0 == 1) {
                    lbl_8053AED0->requestMessage_8043D67C(0x1B6, 0, 0);
                    field_0x2a0 = 0;
                }
                GameView_804A9950* view = getGameView_802D6A9C();
                JGeometry::TVec3f spawnPos;
                spawnPos.z = 16.0f;
                switch ((s32)(3.99f * gGameRoot_8053AAF8->mRandom.get_ufloat_1())) {
                case 0:
                    spawnPos.x = view->mVisibleBox.i.x - 16.0f;
                    spawnPos.y = (0.9f * (view->mVisibleBox.f.y - view->mVisibleBox.i.y) + view->mVisibleBox.i.y) * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                    break;
                case 1:
                    spawnPos.x = view->mVisibleBox.f.x + 16.0f;
                    spawnPos.y = (0.9f * (view->mVisibleBox.f.y - view->mVisibleBox.i.y) + view->mVisibleBox.i.y) * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                    break;
                case 2:
                    spawnPos.y = view->mVisibleBox.i.y - 16.0f;
                    spawnPos.x = (0.9f * (view->mVisibleBox.f.x - view->mVisibleBox.i.x) + view->mVisibleBox.i.x) * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                    break;
                case 3:
                    spawnPos.y = view->mVisibleBox.f.y + 16.0f;
                    spawnPos.x = (0.9f * (view->mVisibleBox.f.x - view->mVisibleBox.i.x) + view->mVisibleBox.i.x) * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                    break;
                }
                getActorManager_801F856C()->spawnActor_801F9484(ACTOR_NIWA, 0, &spawnPos, (field_0x2a1 << 12) | 1, -1, -1);
            }
            s32 layer = mLayer_0x4;
            if (viewLayerFlag(layer) == 1) {
                field_0x2b8.y += field_0x2b4;
                if (field_0x2b4 == 0.0f) {
                    field_0x2a9 = 0;
                } else {
                    field_0x2a9 = 1;
                }
                field_0x2b4 = 0.3f;
            }
        }
        break;
    case 2:
        break;
    case 3:
        if (!field_0xc4) {
            switch (field_0x290) {
            case 0:
            case 1:
            case 4:
            case 5:
            case 6:
            case 7:
            default: {
                field_0x23c = 0x12;
                field_0x2b8.x = mVel_0x3c.x;
                field_0x2b8.y = mVel_0x3c.y;
                field_0x2b8.z = mVel_0x3c.z;
                s32 layer = mLayer_0x4;
                if (viewLayerFlag(layer) == 1) {
                    mPos.y -= mPos.z;
                    mPos.z = 0.0f;
                    field_0x2b8.y -= field_0x2b8.z;
                    field_0x2b8.z = 0.0f;
                    mVel_0x3c.y -= mVel_0x3c.z;
                    mVel_0x3c.z = 0.0f;
                }
                if (hasPlayerLeader_8022F514(field_0x25c) == 1) {
                    field_0x25c = getPlayerLeader_8022F3DC(field_0x25c);
                }
                field_0x230 = 0;
                break;
            }
            case 2:
            case 3:
            case 8:
                field_0x238 = 0;
                field_0x240 = 1000;
                field_0x29c = dirToAngle_801F6874((u16)getPlayerFacing_80230CFC(field_0x25c));
                field_0x29e = field_0x29c;
                if (field_0x290 == 2) {
                    field_0x230 = 4;
                } else if (field_0x290 == 8) {
                    field_0x230 = 5;
                } else {
                    field_0x94 = 0xFFFF;
                    s32 shift;
                    s32 i;
                    for (i = 0, shift = 0; i < 4; i++, shift += 0x10) {
                        if (i != field_0x25c && isPlayerActive_8023F264(i)) {
                            if (field_0x94 == 0xFFFF) {
                                field_0x94 = i;
                            } else {
                                getActorManager_801F856C()->spawnActor_801F9484(ACTOR_NIWA, mLayer_0x4, &mPos, (field_0x25c << 8) | shift | 4, -1, -1);
                            }
                        }
                    }
                    field_0x230 = 6;
                }
                break;
            }
        } else {
            if (field_0x2a8 == 0) {
                field_0x25c = getField_0xc8();
            }
            mDir_0x98 = getPlayerFacing_80230CFC(getField_0xc8());
            mPos.set(*fn_8023E7B0(getField_0xc8()));
            mLayer_0x4 = getPlayerLayer_8023DE58(getField_0xc8());
            field_0x288 = fn_8023BCD4(getField_0xc8());
        }
        break;
    case 4:
    case 5:
        if (field_0x238 == 0) {
            field_0x94 = 0xFFFF;
            for (s32 i = 0; i < 4; i++) {
                if (isPlayerActive_8023F264(i) && i != field_0x25c && !arePlayersInSameGroup_8022E438(i, field_0x25c) && !hasPlayerLeader_8022F514(i) &&
                    isPlayerBitSet(gGameRoot_8053AAF8, i) == 1 &&
                    (mLayer_0x4 == getPlayerLayer_8023DE58(i) || getPlayerLayer_8023DE58(i) < 8) && !isPlayerDead_80236B50(i))
                {
                    if (gGameRoot_8053AAF8->field_0x7f == 1) {
                        if (r29 < fn_80236228(i)) {
                            r29 = fn_80236228(i);
                            field_0x94 = i;
                        }
                    } else {
                        if (r28 < getPlayerLife_80237774(i)) {
                            r28 = getPlayerLife_80237774(i);
                            field_0x94 = i;
                        }
                    }
                }
            }
            if (field_0x94 <= 3) {
                if (field_0x25c != getPlayerLeader_8022F3DC(field_0x94)) {
                    fn_8032F148(mSerial, (u16*)&field_0x29e, &outDir, &outDist, &outPlayer, field_0x94);
                }
                if (outPlayer != field_0x94) {
                    if (field_0x25c == fn_8022F340(field_0x94) || field_0x8 < 8 ||
                        (getPlayerLayer_8023DE58(field_0x94) >= 8 && getField_0x8() != getPlayerLayer_8023DE58(field_0x94)))
                    {
                        outDir = -1;
                    } else {
                        field_0x29e = (s32)(JMath::atanTable_.atan2_(-mPos.x, -mPos.y) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                        outDir = -1;
                        outDist = 10000.0f;
                    }
                }
            } else {
                field_0x29e = (s32)(JMath::atanTable_.atan2_(-mPos.x, -mPos.y) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                outDir = -1;
                outDist = 10000.0f;
            }
            if (field_0x230 == 4) {
                field_0x298 = 300;
            } else {
                field_0x298 = 100;
            }
        }
        // fallthrough
    case 6:
        if (field_0x94 <= 3 && field_0x230 == 6 && field_0x238 == 0) {
            if (!hasPlayerLeader_8022F514(field_0x94) && !arePlayersInSameGroup_8022E438(field_0x94, field_0x25c)) {
                fn_8032F148(mSerial, (u16*)&field_0x29e, &outDir, &outDist, &outPlayer, field_0x94);
            }
            field_0x298 = 100;
            if (outPlayer != field_0x94) {
                if (field_0x25c == getPlayerLeader_8022F3DC(field_0x94) || field_0x8 < 8 ||
                    (getPlayerLayer_8023DE58(field_0x94) >= 8 && getField_0x8() != getPlayerLayer_8023DE58(field_0x94)))
                {
                    outDir = -1;
                } else {
                    field_0x29e = (s32)(JMath::atanTable_.atan2_(-mPos.x, -mPos.y) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                    outDir = -1;
                    outDist = 10000.0f;
                }
            }
        }
        if (isOutsideView_801F6758(0.0f, &mPos, mLayer_0x4)) {
            if (field_0x94 <= 3) {
                if (getField_0x4() != getPlayerLayer_8023DE58(field_0x94)) {
                    if (getPlayerLayer_8023DE58(field_0x94) < 8) {
                        mLayer_0x4 = getPlayerLayer_8023DE58(field_0x94);
                        s32 pLayer = getPlayerLayer_8023DE58(field_0x94);
                        GameView_804A9950* view = getGameView_802D6A9C();
                        JGeometry::TBox2f* box = pLayer < 8 ? &view->mVisibleBox : &view->field_0xdc;
                        mPos.x = box->i.x;
                        mPos.y = box->i.y;
                        mVel_0x3c.z = 0.0f;
                        mVel_0x3c.y = 0.0f;
                        mVel_0x3c.x = 0.0f;
                        field_0x238 = 1;
                        field_0x29c = 0;
                        field_0x29e = 0;
                    } else {
                        mAlive = false;
                    }
                }
            } else {
                mAlive = false;
            }
        }
        if (field_0x238 == 0) {
            if (outDir >= 0 && field_0x94 <= 3 && getField_0x4() == getPlayerLayer_8023DE58(field_0x94)) {
                addCalcAngle2_801F714C((u16*)&field_0x29c, field_0x29e, 1, 0x1000);
            }
            field_0x238 = (s32)(8.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 2;
        }
        field_0x23c = 10000;
        field_0x2b8.x = 3.0f * JMath::sincosTable_.sinShort((u16)field_0x29c);
        field_0x2b8.y = 3.0f * JMath::sincosTable_.cosShort((u16)field_0x29c);
        if (field_0x2b8.x >= 0.0f) {
            mDir_0x98 = 0;
        } else {
            mDir_0x98 = 1;
        }
        if (outDir >= 0 && field_0x94 <= 3) {
            u8 mask = getPlayersInBox_801F2740(field_0x25c);
            s32 hitPlayer = -1;
            if (mask != 0) {
                for (s32 i = 0; i < 4; i++) {
                    if (mask & (1 << i)) {
                        s32 p = i;
                        if (hasPlayerLeader_8022F514(i) == 1) {
                            p = getPlayerLeader_8022F3DC(i);
                        }
                        if (field_0x94 == p) {
                            if (field_0x290 == 2 || field_0x290 == 8) {
                                hitPlayer = i;
                                break;
                            }
                            if (field_0x94 == p) {
                                hitPlayer = i;
                                break;
                            }
                        }
                    }
                }
                if (hitPlayer >= 0) {
                    if (gGameRoot_8053AAF8->field_0x7f == 1) {
                        s32 v = fn_80236228(hitPlayer);
                        if (v > getField_0x298()) {
                            fn_802362C4(hitPlayer, -getField_0x298());
                        } else {
                            fn_802362C4(hitPlayer, -v);
                            field_0x298 = v;
                        }
                    } else {
                        field_0x298 = getPlayerLife_80237774(hitPlayer);
                        if (field_0x290 == 2) {
                            if (getField_0x298() >= 4) {
                                field_0x298 = 4;
                            }
                        } else {
                            if (getField_0x298() >= 2) {
                                field_0x298 = 2;
                            }
                        }
                    }
                    if (gGameRoot_8053AAF8->field_0x7f == 0) {
                        if (field_0x290 == 2) {
                            hitPlayerGroup_80238548(hitPlayer, 4, (const JGeometry::TVec2f*)&mPos, 1);
                        } else {
                            hitPlayerGroup_80238548(hitPlayer, 2, (const JGeometry::TVec2f*)&mPos, 1);
                        }
                    } else {
                        damagePlayersInBox_801F2B7C(0, -1, 1);
                    }
                    hit = 1;
                }
            }
        }
        if (hit && getField_0x298() != 0) {
            field_0x244 = 0x32;
            field_0x230 = 9;
            field_0x238 = 1;
        } else if (field_0x240 == 0 || hit) {
            field_0x230 = 8;
        }
        break;
    case 7: {
        s32 dmg = mParamAtcp_0x114;
        if (field_0x2a4[2] == 1) {
            dmg = 1;
        }
        damagePlayersInBox_801F2B7C(dmg, -1, 5);
    }
        // fallthrough
    case 8:
        if (field_0x290 == 0xFFFF) {
            field_0x2b8.z += 0.1;
        }
        if (isOutsideView_801F6758(16.0f, &mPos, mLayer_0x4) || r27) {
            mAlive = false;
        }
        break;
    case 9:
        if (field_0x238 == 0) {
            if (getField_0x4() == getPlayerLayer_8023DE58(field_0x25c) && isPlayerActive_8023F264(field_0x25c) &&
                !fn_8022DCD8(field_0x25c) && !isPlayerDead_80236B50(field_0x25c) && !fn_8022D534(field_0x25c))
            {
                f32 dx = mPos.x - getPlayerPos_8023E724(field_0x25c)->x;
                f32 dy = mPos.y - getPlayerPos_8023E724(field_0x25c)->y;
                outDist = sqrtf_80154378(dx * dx + dy * dy);
                field_0x29e = (s32)(JMath::atanTable_.atan2_(-dx, -dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                outPlayer = field_0x25c;
                outDir = angleToDir_801F681C((u16)field_0x29e);
            } else {
                outDir = -1;
            }
            field_0x238 = (s32)(8.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 2;
            if (outPlayer != field_0x25c) {
                field_0x29e = (s32)(JMath::atanTable_.atan2_(-mPos.x, -mPos.y) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                outDir = 1;
                outDist = 10000.0f;
            }
        }
        if (isOutsideView_801F6758(0.0f, &mPos, mLayer_0x4)) {
            if (getField_0x4() != getPlayerLayer_8023DE58(field_0x25c)) {
                mLayer_0x4 = getPlayerLayer_8023DE58(field_0x25c);
                s32 pLayer = getPlayerLayer_8023DE58(field_0x25c);
                GameView_804A9950* view = getGameView_802D6A9C();
                JGeometry::TBox2f* box = pLayer < 8 ? &view->mVisibleBox : &view->field_0xdc;
                mPos.x = box->i.x;
                mPos.y = box->i.y;
                mVel_0x3c.z = 0.0f;
                mVel_0x3c.y = 0.0f;
                mVel_0x3c.x = 0.0f;
                field_0x238 = 1;
                field_0x29c = 0;
                field_0x29e = 0;
            } else if (isPlayerDead_80236B50(field_0x25c) == 1) {
                mAlive = false;
            }
        }
        if (outDir >= 0) {
            addCalcAngle2_801F714C((u16*)&field_0x29c, field_0x29e, 1, 0x1000);
        }
        field_0x23c = 10000;
        if (field_0x244 == 0) {
            field_0x2b8.x = 3.0f * JMath::sincosTable_.sinShort((u16)field_0x29c);
            field_0x2b8.y = 3.0f * JMath::sincosTable_.cosShort((u16)field_0x29c);
        } else {
            field_0x2b8.x = 0.0f;
            field_0x2b8.y = 0.0f;
        }
        if (field_0x2b8.x >= 0.0f) {
            mDir_0x98 = 0;
        } else {
            mDir_0x98 = 1;
        }
        if (outDir >= 0 && outDist <= 16.0f) {
            if (gGameRoot_8053AAF8->field_0x7f == 1) {
                s32 v = getField_0x298();
                if (v < 100) {
                    fn_802362C4(fn_8022F340(field_0x25c), v);
                } else {
                    lbl_8053AED0->fn_8043D874(fn_8022F340(field_0x25c), v, 0);
                }
            } else {
                healPlayerGroup_80236554(field_0x25c, getField_0x298(), false);
                fn_80230EB8(field_0x25c, 9);
            }
            hit = 1;
        }
        if (hit) {
            field_0x230 = 10;
            field_0x248 = 0x1E;
        }
        break;
    case 10:
        mVel_0x3c.z = 0.0f;
        mVel_0x3c.y = 0.0f;
        mVel_0x3c.x = 0.0f;
        mPos.z = 0.0f;
        if (isPlayerActive_8023F264(field_0x25c)) {
            mPos.x = getPlayerPos_8023E724(field_0x25c)->x;
            mPos.y = getPlayerPos_8023E724(field_0x25c)->y - 24.0f;
        }
        if (field_0x248 == 0) {
            markDead_801F3668();
        }
        break;
    case 11:
        if (field_0x23c <= 0) {
            field_0x2b8 = field_0x2c4;
            field_0x230 = 8;
        }
        break;
    }
    if (field_0x234 == 0 && field_0x258 == 0) {
        field_0x234 = 8;
        if (field_0x230 != 0) {
            field_0x234 = 4;
        }
        field_0x254++;
        field_0x254 &= 3;
        fn_803319B8();
    }
    if (field_0x230 != 0 && field_0x230 != 1 && field_0x24c == 0) {
        startSound_801F0E34(0x40001, 0);
        bool emit = false;
        if (!field_0xc4) {
            emit = true;
        } else {
            s32 p = getField_0xc8();
            if (hasPlayerLeader_8022F514(p) == 1) {
                p = getPlayerLeader_8022F3DC(getField_0xc8());
            }
            if (!fn_8022D75C(p)) {
                emit = true;
            } else if (fn_8022CAF8(getField_0xc8()) == 4 && fn_8022F478(getField_0xc8()) == 1) {
                emit = true;
            }
        }
        if (emit == 1) {
            if (field_0x290 == 2 || field_0x2a1 == 1) {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0xD2, 0, 0, NULL, NULL, true, 1.0f);
            } else {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x348, 0, 0, NULL, NULL, true, 1.0f);
            }
        }
        field_0x24c = 0x1E;
    }
    if (field_0x234 > 0) {
        field_0x234--;
    }
    if (field_0x238 > 0) {
        field_0x238--;
    }
    if (field_0x23c > 0) {
        field_0x23c--;
    }
    if (field_0x240 > 0) {
        field_0x240--;
    }
    if (field_0x244 > 0) {
        field_0x244--;
    }
    if (field_0x248 > 0) {
        field_0x248--;
    }
    if (field_0x24c > 0) {
        field_0x24c--;
    }
    if (field_0x250 > 0) {
        field_0x250--;
    }
}

void Cucco_804AB8C0::draw() {
    if (field_0x2a7 == 1) {
        return;
    }
    if (field_0x288 == 0) {
        return;
    }
    SpriteParams_801F5AE0 params;
    bool held = false;
    s32 flags = 7;
    s32 tint = 0;
    if (mPos.z == 0.0f) {
        s32 ground = getTileCollisionCode_8022461C(&mPos, mLayer_0x4);
        if (ground == 0x39) {
            flags = 0;
        }
    }
    params.field_0x20 = 0;
    if (field_0x2a8 == 1) {
        if (field_0x25c >= 0 && field_0x25c <= 3) {
            tint = field_0x25c + 1;
        }
    }
    switch (tint) {
    case 1:
        params.field_0x14.g = 20;
        params.field_0x10.r = 200;
        params.field_0x10.b = 150;
        break;
    case 2:
        params.field_0x14.r = 20;
        params.field_0x10.g = 200;
        params.field_0x10.b = 170;
        break;
    case 3:
        params.field_0x14.b = 20;
        params.field_0x10.r = 180;
        params.field_0x10.g = 200;
        break;
    case 4:
        params.field_0x14.r = 20;
        params.field_0x14.b = 20;
        params.field_0x10.g = 195;
        break;
    }
    if (field_0x230 == 3) {
        params.field_0x1d = 1;
        params.field_0x1c = 1;
        if (field_0x290 != 0 && !(field_0x26c & 8)) {
            params.field_0x0[0xB] = 9;
        }
    } else {
        if (field_0x290 != 0 && field_0x290 != 6) {
            params.field_0x0[0xB] = 9;
        }
        if (field_0x23c != 0) {
            params.field_0x30 = 0x11;
        }
    }
    if (field_0xc4) {
        params.field_0x10.a = field_0x288;
        flags = -1;
        params.field_0x1d = fn_8023CB24(field_0xc8) + 1;
        params.field_0x1c = fn_8023CA88(field_0xc8);
        held = true;
    }
    if (field_0x230 == 10) {
        if (gGameRoot_8053AAF8->field_0x7f != 1) {
            return;
        }
        params.field_0x1d = fn_8023CB24(field_0x25c) + 1;
        params.field_0x1c = fn_8023CA88(field_0x25c);
        if (field_0x290 != 2) {
            drawSprite_801F06F0("enemy_both2_sob.bin", field_0x264 + 0x11, &params, -1, 1.0f, 1.0f);
            showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, 0x11, 0, 2, -1, 1, 0, 0);
        } else {
            drawSprite_801F06F0("enemy_both2_sob.bin", field_0x264 + 0x1D, &params, -1, 1.0f, 1.0f);
            showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, 0x1D, 0, 2, -1, 1, 0, 0);
        }
        return;
    }
    if (field_0x290 == 2 || ((field_0x290 == 0 || field_0x290 == 6 || field_0x290 == 1) && field_0x2a1 == 1)) {
        drawSprite_801F06F0("enemy_both2_sob.bin", field_0x264 + 0x2C7, &params, flags, 1.0f, 1.0f);
        showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, field_0x264 + 0x2C7, 0, 2, -1, held, 0, 0);
    } else {
        drawSprite_801F06F0("enemy_both2_sob.bin", field_0x264 + 0x2AF, &params, flags, 1.0f, 1.0f);
        showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, field_0x264 + 0x2AF, 0, 2, -1, held, 0, 0);
    }
}

// A one-player version of ActorBase::findTargetPlayer_801EEC98: the angle, direction, distance and
// player of actor `serial` seen from `player`.
void Cucco_804AB8C0::fn_8032F148(s32 serial, u16* outAngle, s32* outDir, f32* outDist, s32* outPlayer, s32 player) {
    ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
    f32 dist = -1.0f;
    s32 angle = 0;
    s32 found = -1;
    if (actor == NULL) {
        if (outDir != NULL) {
            *outDir = -1;
        }
        if (outPlayer != NULL) {
            *outPlayer = -1;
        }
        return;
    }
    s32 onLayer = 0;
    if (getPlayerLayer_8023DE58(player) < 8 && actor->getField_0x4() == 8) {
        onLayer = 2;
    } else if (actor->getField_0x4() == getPlayerLayer_8023DE58(player)) {
        onLayer = 1;
    }
    if (isPlayerActive_8023F264(player) && !fn_8022DCD8(player) && onLayer != 0 && !fn_8022F478(player) &&
        !isPlayerDead_80236B50(player) && !fn_8022D534(player))
    {
        f32 dx;
        f32 dy;
        if (onLayer == 1) {
            dx = actor->mPos.x - getPlayerPos_8023E724(player)->x;
            dy = actor->mPos.y - getPlayerPos_8023E724(player)->y;
        } else {
            s32 layer = getPlayerLayer_8023DE58(player);
            GameView_804A9950* view = getGameView_802D6A9C();
            const JGeometry::TBox2f* boxp = layer < 8 ? &view->mVisibleBox : &view->field_0xdc;
            JGeometry::TBox2f box;
            box = *boxp;
            dx = actor->mPos.x - (getPlayerPos_8023E724(player)->x - box.i.x);
            dy = actor->mPos.y - (getPlayerPos_8023E724(player)->y - box.i.y);
        }
        dist = std::sqrtf(dx * dx + dy * dy);
        angle = gc_f32_to_u16(JMath::atanTable_.atan2_(-dx, -dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
        found = player;
    }
    if (found < 0) {
        if (outDir != NULL) {
            *outDir = -1;
        }
        if (outPlayer != NULL) {
            *outPlayer = -1;
        }
        return;
    }
    if (outAngle != NULL) {
        *outAngle = angle;
    }
    if (outDir != NULL) {
        *outDir = angleToDir_801F681C((u16)angle);
    }
    if (outDist != NULL) {
        *outDist = dist;
    }
    if (outPlayer != NULL) {
        *outPlayer = found;
    }
}
