#include "game/GameAudio.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/ActorManager.h"
#include "game/ActorId.h"
#include "JSystem/JMath/JMath.h"
#include "game/act/act_fire_bar.h"
#include "game/act/tu_801BD8C0.h"

FireBarManager_804A3F90::FireBarManager_804A3F90() {
    mCount = 0;
    mFlag = 0;
    mFlagBit = 0;
    mStep = 0;
    mSpeed = 0;
    mAngle = 0;
    mTangent = 0;
}

static inline s32 clampInt(s32 value, s32 min, s32 max) {
    if (value > max) {
        value = max;
    } else if (value < min) {
        value = min;
    }
    return value;
}

// Same instructions; saved registers are numbered differently.
// FIXME: 99.53 %, regalloc-only; behaviour clean.
void FireBarManager_804A3F90::init() {
    EnemyBase_804A4808::init();
    if (!((mSpawnParam_0x90 >> 17) & 1)) {
        fn_801D0E58();
    }
    mFlag = (mSpawnParam_0x90 >> 31) ^ 1;
    mFlagBit = (mSpawnParam_0x90 >> 26) & 0x1F;
    s32 speedSel = clampInt((mSpawnParam_0x90 >> 24) & 3, 0, 2);
    mStep = ((mSpawnParam_0x90 >> 20) & 0xF) + 1;
    s32 dir = (mSpawnParam_0x90 >> 8) & 0xFF;
    bool forward = (mSpawnParam_0x90 >> 16) & 1;
    dir = clampInt(dir, 0, 3);
    s32 count = mSpawnParam_0x90 & 0xFF;
    if (count > 16) {
        count = 16;
    } else if (count < 1) {
        count = 1;
    }
    mCount = count;
    mAngle = dirToAngle_801F6874(dir);
    switch (speedSel) {
    case 0:
        mSpeed = 0x80;
        break;
    case 1:
        mSpeed = 0x100;
        break;
    default:
        mSpeed = 0x40;
        break;
    }
    if (!forward) {
        mSpeed = -mSpeed;
    }
    mBox.set(1.0f, 1.0f, -1.0f, -1.0f);
    mBox2.set(mBox);
    mMapBox_0x80.set(1.0f, 1.0f, -1.0f, -1.0f);
    field_0xb0 = 0;
    mDir_0x98 = 2;
    if (getSignedSpeed() < 0) {
        mTangent = mAngle - 0x4000;
    } else {
        mTangent = mAngle + 0x4000;
    }
    JGeometry::TVec2f step(JMASinShort(mAngle), JMACosShort(mAngle));
    step.scale(16.0f);
    JGeometry::TVec3f pos = mPos;
    pos.x += mStep * step.x;
    pos.y += mStep * step.y;
    for (s32 i = 0; i < mCount; i++) {
        mBars[i] = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_FBOB, mLayer_0x4, &pos, mFlag ? 0 : 1, -1, -1);
        static_cast<cls_804A4038*>(getActorManager_801F856C()->findActorBySerial_801F666C(mBars[i]))->fn_801BD8C0(&pos, mTangent);
        pos.x += step.x;
        pos.y += step.y;
    }
}

// FIXME: 99.68 %, scheduling+regalloc; behaviour clean.
// The second getSignedSpeed() gets r30/r29 for bit/speed (target r29/r30).
void FireBarManager_804A3F90::update() {
    mAngle += getSignedSpeed();
    if (getSignedSpeed() < 0) {
        mTangent = mAngle - 0x4000;
    } else {
        mTangent = mAngle + 0x4000;
    }
    JGeometry::TVec2f step(JMASinShort(mAngle), JMACosShort(mAngle));
    step.scale(16.0f);
    JGeometry::TVec3f pos = mPos;
    pos.x += mStep * step.x;
    pos.y += mStep * step.y;
    for (s32 i = 0; i < mCount; i++) {
        static_cast<cls_804A4038*>(getActorManager_801F856C()->findActorBySerial_801F666C(mBars[i]))->fn_801BD8C0(&pos, mTangent);
        pos.x += step.x;
        pos.y += step.y;
    }
}

FireBarManager_804A3F90::~FireBarManager_804A3F90() {}
