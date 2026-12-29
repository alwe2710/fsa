#include "game/GameAudio.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/GameGlobals.h"
#include "game/act/act_enemy_spawn_area.h"

// Pairs of (actor ID, mSpawnParam_0x90). init indexes it by pair (mSpawnParam_0x90 & 0xFF);
// update's random pick indexes it by word (so it can straddle two pairs).
static u32 lbl_804A2C80[] = {
    'SLR1', 0x00, 'SLR1', 0x06, 'STAL', 0x04, 'STAL', 0x14, 'KETH', 0x100, 'KETH', 0x110,
};

void EnemySpawnArea_804A2CB0::init() {
    field_0x28c = 0;
    field_0x290 = 0;
    field_0x294 = 0;
    mTimer0 = 0;
    mTimer1 = 0;
    mTimer2 = 0;
    u32 i = (mSpawnParam_0x90 & 0xFF) * 2;
    mEnemyId = 0;
    mEnemyParam = 0;
    if ((mSpawnParam_0x90 & 0xFF) != 0xFF) {
        mEnemyId = lbl_804A2C80[i];
        mEnemyParam = lbl_804A2C80[i + 1];
    }
    if (((mSpawnParam_0x90 >> 8) & 0xF) == 0) {
        mMode = 0;
    } else {
        mMode = 1;
    }
    mCount = (mSpawnParam_0x90 >> 12) & 0xF;
    if (mCount == 0) {
        mCount = 3;
    }
    for (i = 0; i < 15; i++) {
        mSerials[i] = -1;
    }
    mState = 0;
}

// FIXME: 99.73 %, scheduling+regalloc; behaviour clean.
// Register allocation only: the two random-offset sequences use r4/r5
// swapped for the global pointer and the LCG multiplier, and in the second loop the
// counters i and gone are in r31/r30 here, r30/r31 in the original.
void EnemySpawnArea_804A2CB0::update() {
    s32 i;
    switch (mState) {
    case 0:
        if (mTimer0 != 0) {
            break;
        }
        for (i = 0; i < mCount; i++) {
            if (mSerials[i] == -1) {
                u32 id = mEnemyId;
                u32 param = mEnemyParam;
                if (mEnemyId == 0) {
                    s32 pick = (s32)(5.99f * gGameRoot_8053AAF8->mRandom.get_ufloat_1());
                    id = lbl_804A2C80[pick];
                    param = lbl_804A2C80[pick + 1];
                }
                JGeometry::TVec3f pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                if (i & 1) {
                    pos.x -= 16.0f * i;
                } else {
                    pos.x += 16.0f * i;
                }
                pos.x += 8.0f - 16.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                pos.y += 8.0f - 16.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                mSerials[i] = getActorManager_801F856C()->spawnActor_801F9484(id, mLayer_0x4, &pos, param, -1, -1);
                if (mSerials[i] != 0) {
                    getActorManager_801F856C()->spawnActor_801F9484(ACTOR_HBMB, mLayer_0x4, &pos, 0xB, -1, -1);
                }
            }
        }
        mState = 1;
        // fall through
    case 1:
        if (mTimer0 == 0) {
            s32 gone;
            for (i = 0, gone = 0; i < mCount; i++) {
                if (getActorManager_801F856C()->findActorBySerial_801F666C(mSerials[i]) == NULL) {
                    mSerials[i] = -1;
                    if (mMode == 0) {
                        mState = 0;
                        mTimer0 = 0x4B0;
                        return;
                    }
                    gone++;
                }
            }
            mTimer0 = 8;
            if (gone == mCount && mMode == 1) {
                mTimer0 = 0x4B0;
                mState = 0;
            }
        }
        break;
    }
    if (mTimer0 > 0) {
        mTimer0--;
    }
    if (mTimer1 > 0) {
        mTimer1--;
    }
    if (mTimer2 > 0) {
        mTimer2--;
    }
}

void EnemySpawnArea_804A2CB0::draw() {}

EnemySpawnArea_804A2CB0::~EnemySpawnArea_804A2CB0() {}
