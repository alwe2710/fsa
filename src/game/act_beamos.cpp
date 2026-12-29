#include "game/GameAudio.h"
#include "game/Effect.h"
#include "game/ActorManager.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/Map.h"
#include "game/Player.h"
#include "JSystem/JMath/JMath.h"
#include "std/math.h"
#include "game/act/act_beamos.h"

Beamos_804A40E0::Beamos_804A40E0() {
    field_0x2a8 = 0;
    field_0x2aa = 0;
    field_0x2ac = 0;
    field_0x2b0 = 0;
    field_0x2b4 = 0;
}

void Beamos_804A40E0::init() {
    EnemyBase_804A4808::init();
    u32 count = mSpawnParam_0x90 & 0xFF;
    if (count > 0xF) {
        count = 0xF;
    } else if (count < 1) {
        count = 1;
    }
    field_0x2ac = count;
    field_0x2b0 = (mSpawnParam_0x90 >> 22) & 0x1F;
    field_0x2b4 = mSpawnParam_0x90 >> 27;
    if (field_0x2b0 != 0) {
        mFlags |= 0x2000;
    }
    mBox.set(-8.0f, -16.0f, 8.0f, 8.0f);
    mBox2.set(-8.0f, -20.0f, 8.0f, 8.0f);
    mMapBox_0x80.set(1.0f, 1.0f, -1.0f, -1.0f);
    mDir_0x98 = 2;
    mFlags |= ENEMY_FLAG_NO_HURT | ENEMY_FLAG_NO_ATTACK;
    field_0x2a8 = randInt_801CD664(0x10000);
    mState = 0;
    mStateTimer = 0;
    field_0x250 = randInt_801CD664(1) + 0x5A;
    mSpeed = 0.0f;
    mTargetSpeed = 0.0f;
    if (field_0x2aa != 0) {
        field_0xb0 = 0x40002;
    } else {
        field_0xb0 = 0x40004;
    }
}

// Not auto-inlined: fn_801BE6C4 calls fn_801BE86C out of line in the original, and updateState_0x90
// calls fn_801BE6C4 out of line (bl in its asm); docs/INLINING.md pragma rule 1.
#pragma auto_inline off
// FIXME: 80.85 %, scheduling+regalloc + reloc-name; behaviour clean.
// One instruction short: the original keeps the sincos table
// and its cos half (table + 4) in r30 and loads mPos.y before mPos.x; ours keeps
// only the table base and loads the literals earlier.
void Beamos_804A40E0::fn_801BE86C() {
    JGeometry::TVec3f pos(mPos.x + 10.0f * JMASinShort(field_0x2a8),
                          -15.0f + (6.0f * JMACosShort(field_0x2a8) + mPos.y), mPos.z);
    s32 serial = getActorManager_801F856C()->spawnActor_801F9484('LNBM', mLayer_0x4, &pos, mSerial, -1, -1);
    if (serial < 0) {
        return;
    }
    ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
    if (actor == NULL) {
        return;
    }
    s32 depth = 0;
    if (pos.y >= -15.0f + mPos.y) {
        depth = 1;
    }
    actor->field_0x94 = depth;
    JGeometry::TVec2f dir(10.0f * JMASinShort(field_0x2a8), 6.0f * JMACosShort(field_0x2a8));
    dir.normalize();
    dir.scale(10.5f);
    actor->mVel_0x3c = JGeometry::TVec3f(dir.x, dir.y, 0.0f);
}

void Beamos_804A40E0::fn_801BE6C4(s32 state) {
    switch (state) {
    case 0:
        field_0x250 = randInt_801CD664(1) + 0x5A;
        break;
    case 2: {
        const JMath::TSinCosTable<11, f32>& sincos = JMath::sincosTable_;
        JGeometry::TVec3f pos(mPos.x + 10.0f * sincos.sinShort(field_0x2a8),
                              -15.0f + (6.0f * sincos.cosShort(field_0x2a8) + mPos.y), mPos.z);
        s32 depth = 0;
        if (pos.y >= -15.0f + mPos.y) {
            depth = 1;
        }
        spawnEmitter_8013CC50(mLayer_0x4, &pos, 0x1C, 0, depth, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &pos, 0x1D, 0, depth, NULL, NULL, true, 1.0f);
        startSound_801F0E34(0x30062, 0);
        field_0x2aa = 60;
        break;
    }
    case 3:
        field_0x250 = randInt_801CD664(1) + 0x5A;
        fn_801BE86C();
        startSound_801F0E34(0x30063, 0);
        break;
    }
    mStateTimer = 0;
    mState = state;
    if (field_0x2aa != 0) {
        field_0xb0 = 0x40002;
    } else {
        field_0xb0 = 0x40004;
    }
}
#pragma auto_inline reset

void Beamos_804A40E0::updateState_0x90(u8 mapHit) {
    s16 heading;
    s32 i;
    s32 target;
    if (mFlags & 0x2000) {
        s32 sw = field_0x2b0;
        if (sw != 0 && getGameView_802D6A9C()->isScreenFlagSet_802D800C(sw)) {
            mFlags &= ~0x2000;
            fn_801BE6C4(0);
        }
    }
    if (!(mFlags & 0x2000)) {
        s32 sw = field_0x2b4;
        if (sw != 0 && getGameView_802D6A9C()->isScreenFlagSet_802D800C(sw)) {
            mFlags |= 0x2000;
        }
    }
    if (mFlags & 0x2000) {
        fn_801BE6C4(1);
    } else if (mLife > 0) {
        switch (mState) {
        case 0:
            if (mStateTimer >= field_0x250) {
                fn_801BE6C4(1);
            }
            break;
        case 1:
            if (!(mFlags & 0x2000)) {
                startSound_801F0E34(0x400C1, 0);
            }
            field_0x2a8 += 0x100;
            if (mStateTimer >= 30) {
                target = -1;
                const JMath::TSinCosTable<11, f32>& sincos = JMath::sincosTable_;
                heading = (s32)(JMath::atanTable_.atan2_(10.0f * sincos.sinShort(field_0x2a8),
                                                             6.0f * sincos.cosShort(field_0x2a8)) *
                                    (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                for (i = 0; i < 4; i++) {
                    if (fn_801D08B4(i, &mPos, 16.0f * field_0x2ac)) {
                        f32 dy = getPlayerPos_8023E724(i)->y - (-15.0f + mPos.y);
                        f32 dx = getPlayerPos_8023E724(i)->x - mPos.x;
                        s32 angle = (s32)(JMath::atanTable_.atan2_(dx, dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
                        if (0.000030517578f * JMAAbs((s16)(heading - angle)) <= 0.02f) {
                            target = i;
                            break;
                        }
                    }
                }
                if (target >= 0) {
                    fn_801BE6C4(2);
                }
            }
            break;
        case 2:
            if (mStateTimer >= 15) {
                fn_801BE6C4(3);
            }
            break;
        case 3:
            if (mStateTimer >= field_0x250) {
                fn_801BE6C4(1);
            }
            break;
        }
    }
}

// FIXME: 95.25 %, scheduling+regalloc; behaviour clean.
// FIXME: The original keeps `this` in r30 (ours uses r31), and its box corners
// load mPos.y before 8.0f and add as (y, c) where ours adds (c, y).
void Beamos_804A40E0::updateBehavior_0x9C(u8 mapHit) {
    JGeometry::TBox2f listBox;
    fn_801CE2BC(mapHit);
    if (field_0x2aa != 0) {
        field_0x2aa--;
    }
    JGeometry::TBox2f box(mPos.x - 8.0f, mPos.y - 8.0f, mPos.x + 8.0f, mPos.y + 8.0f);
    fn_80239914(&box, mLayer_0x4, mSerial);
    if (field_0x2aa == 0) {
        listBox.set(mPos.x - 8.0f, mPos.y - 8.0f, mPos.x + 8.0f, mPos.y + 8.0f);
        fn_8020D58C()->addBox(&listBox, getField_0x4(), mSerial);
    }
}

void Beamos_804A40E0::move_0x98() {}

u8 Beamos_804A40E0::checkHitByActor_0x60() {
    u32 includeId = field_0x2aa != 0 ? 'NULL' : mActorId;
    return checkActorHit_801F2DB4(includeId, 'SWBM', NULL);
}

u8 Beamos_804A40E0::checkHitByPlayer_0x5C() {
    u8 hit = 0;
    if (mState == 2) {
        for (s32 i = 0; i < 4; i++) {
            if (i == findOverlappingPlayer_801F285C(NULL, NULL, true, i)) {
                fn_8023B6CC(i);
                if (!fn_8023E854(i)) {
                    JGeometry::TVec2f center;
                    getBoxCenter_801F3128(&center);
                    if (hitPlayerGroup_80238548(i, mParamAtcp_0x114, &center, 10)) {
                        hit = 1;
                    }
                }
            }
        }
        if (hit) {
            startSound_801F0E34(0x4000C, 0);
        }
    } else {
        hit = fn_801CEBD0();
    }
    return hit;
}

void Beamos_804A40E0::die_0x24() {
    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x70, 0, 0, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x71, 0, 0, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x72, 0, 0, NULL, NULL, true, 1.0f);
    ActorBase_804A5770::die_0x24();
}

void Beamos_804A40E0::draw() {
    SpriteParams_801F5AE0 params;
    if (mState == 2) {
        params.field_0x14.r = 0x80;
        params.field_0x14.g = 0x80;
        params.field_0x14.b = 0x80;
    }
    drawSprite_801F06F0("enemy_gc_sob.bin", 0x13C, &params, -1, 1.0f, 1.0f);
    if (mFlags & 0x2000) {
        return;
    }
    static JUtility::TColor lbl_8053AC0C(0xFF, 0xFF, 0xFF, 0xFF);
    const JMath::TSinCosTable<11, f32>& sincos = JMath::sincosTable_;
    JGeometry::TVec3f pos(mPos.x + 10.0f * sincos.sinShort(field_0x2a8),
                          -15.0f + (6.0f * sincos.cosShort(field_0x2a8) + mPos.y), mPos.z);
    s32 depth = 0;
    if (pos.y >= (-15.0f + mPos.y)) {
        depth = 1;
    }
    fn_8013AC90(4.0f, &pos, &lbl_8053AC0C, 0, depth, NULL);
}

Beamos_804A40E0::~Beamos_804A40E0() {}
