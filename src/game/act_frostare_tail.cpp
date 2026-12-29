#include "game/GameAudio.h"
#include "game/ActorManager.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "game/ViewLayer.h"
#include "game/act/act_frostare_tail.h"
#include "game/act/singleton_801DAC6C.h"

// Two animations: (cel, duration) pairs, ended by a cel of -1.
static const s16 lbl_80469AB8[] = {0, 6, 1, 6, 2, 6, 3, 6, -1, -1};
static const s16 lbl_80469ACC[] = {0, 4, 4, 4, 5, 4, 6, 3, 4, 4, -1, -1};
static const s16* lbl_8053A150[] = {lbl_80469AB8, lbl_80469ACC};

FrostareTail_804A4F90::FrostareTail_804A4F90() {
    mHitCount = 0;
}

FrostareTail_804A4F90::~FrostareTail_804A4F90() {
    // The singleton in a local: the original sets r0 to -1 after the call.
    Singleton_801DAC6C* frostare = fn_801DAC6C();
    frostare->mSerial4 = -1;
}

void FrostareTail_804A4F90::init() {
    EnemyBase_804A4808::init();
    mBox.set(-12.0f, -16.0f, 8.0f, 8.0f);
    mMapBox_0x80.set(1.0f, 1.0f, -1.0f, -1.0f);
    field_0xb0 = 0x40004;
    mDir_0x98 = 2;
    mFlags |= 0x2A0;
    mLife = 1000;
    mLifeBackup = mLife;
    mParamAtcp_0x114 = 2;
    field_0x196 = 1;
    mState = 0;
    mStateTimer = 0;
    field_0x250 = -1;
    mSpeed = 0.0f;
    mTargetSpeed = 0.0f;
    mAnim.setKeyTables_801D2608(lbl_8053A150, 2);
    mAnim.startAnim_801D22DC(0, 2, false);
    mAnim.setRandomFrame_801D1D60();
    fn_801DAC6C()->fn_801DAF3C(mSerial);
}

void FrostareTail_804A4F90::updateState_0x90(u8 mapHit) {
    switch (mState) {
    case 0:
        break;
    case 1:
        getGameView_802D6A9C()->fn_802D79E8(mLayer_0x4, 4.0f, 0.5f, false);
        gGameRoot_8053AAF8->startRumble_80134DE4(1, 0);
        if (mStateTimer >= 60) {
            startSound_801F0E34(0x40055, 0);
            fn_801DAC6C()->field_0x84 &= ~1;
            fn_801DAC6C()->fn_801DAD88();
            mStateTimer = 0;
            mState = 2;
        }
        break;
    case 2:
        if (mStateTimer >= 120) {
            markDead_801F3668();
        }
        break;
    }
}

void FrostareTail_804A4F90::updateBehavior_0x9C(u8 mapHit) {
    if ((mFlags & (ENEMY_FLAG_HIT | ENEMY_FLAG_HIT_PLAYER | ENEMY_FLAG_HIT_ACTOR)) == 0) {
        fn_801CE2BC(mapHit);
    } else {
        updateAnim_0x94();
    }
}

// FIXME: 97.86 %, regalloc-only; behaviour clean.
// Register swap only: the original loads lbl_8053EFB8 into f1 and
// mVel_0x3c.y into f0 (fadds f0, f0, f1); ours uses f0 / f1.
void FrostareTail_804A4F90::calcVelocity_0x88() {
    mVel_0x3c.x = 0.0f;
    mVel_0x3c.z = 0.0f;
    if (mState == 2) {
        mVel_0x3c.y += JMAAbs(lbl_8053EFB8);
    } else {
        mVel_0x3c.y = 0.0f;
    }
}

void FrostareTail_804A4F90::onHitReactionEnd_0x74() {
    mAnim.startAnimIfChanged_801D22A0(0, 2);
    if (mHitCount >= 10) {
        mBox.set(1.0f, 1.0f, -1.0f, -1.0f);
        mBox2.set(mBox);
        field_0xb0 = 0;
        fn_801DAC6C()->field_0x84 |= 1;
        mStateTimer = 0;
        mState = 1;
    }
}

// FIXME: 98.34 %, regalloc and stack slots; behaviour clean.
// Same instructions; the original puts the upper-layer velocity temporary at sp+0x20
// and the other at sp+0x2C; ours swaps them, and the random terms' scratch registers differ.
u8 FrostareTail_804A4F90::checkHitByPlayer_0x5C() {
    u8 hit = 0;
    if (mBox.getWidth() > 0.0f && mBox.getHeight() > 0.0f) {
        for (s32 i = 0; i < 4; i++) {
            s32 flag;
            if (i == findOverlappingPlayer_801F285C(NULL, &flag, true, i)) {
                fn_8023B6CC(i);
                if (takeHit_801F37AC(0, getPlayerPos_8023E724(i), 0, flag, i)) {
                    hit = 1;
                    mHitCount++;
                    u8 upper = viewLayerFlag(mLayer_0x4);
                    // A count of one: the original hoists the 'RUPY' tag as out of a loop (compare act_snowball).
                    for (s32 j = 0; j < 1; j++) {
                        s32 serial =
                            getActorManager_801F856C()->spawnActorSimple_801F8544('RUPY', mLayer_0x4, &mPos, 2);
                        if (serial >= 0) {
                            ActorBase_804A5770* rupee =
                                getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                            if (rupee != NULL) {
                                if (upper) {
                                    rupee->mVel_0x3c = JGeometry::TVec3f(
                                        1.5f * (2.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() - 1.0f),
                                        -4.0f - 2.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1(),
                                        0.0f);
                                } else {
                                    rupee->mVel_0x3c = JGeometry::TVec3f(
                                        1.2f * (2.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() - 1.0f),
                                        1.2f * (2.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() - 1.0f),
                                        3.0f + 3.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1());
                                }
                            }
                        }
                    }
                }
            }
        }
        if (hit) {
            mKnockbackKind_0xf8 = 0;
            mVel_0x3c.set(0.0f, 0.0f, 0.0f);
            mPos.z = 0.0f;
            mAnim.startAnim_801D22DC(1, 0, false);
            startSound_801F0E34(0x40054, 0);
            fn_801DAC6C()->fn_801DADD0();
        }
    }
    return hit;
}

u8 FrostareTail_804A4F90::checkHitByActor_0x60() {
    if (mBox.getWidth() > 0.0f && mBox.getHeight() > 0.0f) {
        checkActorHit_801F2DB4(mActorId, 'NULL', NULL);
    }
    return 0;
}

void FrostareTail_804A4F90::draw() {
    if (isUpperLayer_801CD2F8(mLayer_0x4)) {
        fn_80307AC8(mSerial, mLayer_0x4, &mPos, mAnim.mCel + 0xE3, 0, 0, -1);
    } else {
        drawSpriteScaled_801F02BC("enemy_both_sob.bin", mAnim.mCel + 0xE3, NULL, -1, 0, false, 1.0f, 1.0f);
    }
}

u8 FrostareTail_804A4F90::fn_801DC264() {
    s32 length;
    u8 alpha = 0;
    if (mAnim.mAnim == 1) {
        length = mHitTimerStart_0xdc;
        s32 time = mHitTimer_0xd8;
        s32 fadeStart = length - 25;
        if (time > fadeStart || length < 25) {
            if (length < 25) {
                alpha = time * 255 / length;
            } else {
                alpha = (time - fadeStart) * 255 / 25;
            }
        }
    }
    return alpha;
}
