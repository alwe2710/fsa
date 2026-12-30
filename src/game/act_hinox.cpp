#include "game/GameAudio.h"
#include "game/ActorManager.h"
#include "game/GameGlobals.h"
#include "game/GameRandom.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "game/act/act_hinox.h"
#include "JSystem/JMath/JMath.h"


// The actor's tables (.data 0x8049F840 on), addressed off one base.
static s32 dropAmounts_8049F840[8] = {1, 5, 20, 50, 100, 150, 200, 300};
static s32 walkFrames_8049F860[10] = {0, 1, 2, 3, 28, 4, 5, 6, 7, 29};
static s32 walkTimers_8049F888[5] = {8, 15, 8, 15, 8};
static s32 laughFrames_8049F89C[4] = {20, 21, 22, 23};
static s32 throwFrames_8049F8AC[22] = {16, 17, 16, 17, 16, 17, 16, 17, 9, 2, 25, 18, 19, 18, 19, 18, 19, 18, 19, 13, 6, 27};
static s32 throwTimers_8049F904[11] = {7, 7, 7, 7, 7, 7, 7, 7, 2, 2, 10};
static s32 chargeFrames_8049F930[12] = {8, 9, 10, 11, 10, 9, 12, 13, 14, 15, 14, 13};
static s32 chargeTimers_8049F960[6] = {5, 2, 2, 5, 2, 2};
static s32 grabFrames_8049F978[10] = {16, 17, 9, 2, 25, 18, 19, 13, 6, 27};
static s32 grabTimers_8049F9A0[5] = {14, 14, 2, 2, 10};

void Hinox_8049F9B4::init() {
    mBox.i.x = -14.0f;
    mBox.i.y = -14.0f;
    mBox.f.x = 14.0f;
    mBox.f.y = 8.0f;
    mMapBox_0x80.i.x = -8.0f;
    mMapBox_0x80.i.y = -8.0f;
    mMapBox_0x80.f.x = 8.0f;
    mMapBox_0x80.f.y = 8.0f;
    field_0x248 = 0;
    field_0x24c = 0;
    field_0x250 = 0;
    field_0x254 = 0;
    field_0x258 = 0;
    field_0x25c = 0;
    field_0x260 = 0;
    field_0x234 = 0;
    field_0x238 = 0;
    field_0x23c = 0;
    field_0x240 = 0;
    field_0x244 = 0;
    mSpawnParam_0x90 &= 1;
    field_0x264 = 0;
    field_0x268 = -1;
    if (mSpawnParam_0x90 != 1) {
        field_0xb0 = 0x9042012;
    }
    field_0xbc = 3;
    field_0xb8 = 1;
    mDir_0x98 = 2;
    if (randomFloat() < 0.5f) {
        mDir_0x98 = 3;
    }
    field_0x26c = 0;
    field_0x278 = 0.0f;
    field_0x274 = 0.0f;
    field_0x270 = 0.0f;
    field_0x284 = 0.0f;
    field_0x280 = 0.0f;
    field_0x27c = 0.0f;
    field_0x26e = 0;
    field_0x250 = -1;
    field_0x254 = -1;
    mState = 0;
}

// The tail repeats vfunc_0x44: calling it instead puts the two vectors in swapped stack slots.
Hinox_8049F9B4::~Hinox_8049F9B4() {
    releasePlayer();
    s32 serial = field_0x250;
    if (serial >= 0) {
        ActorBase_804A5770* held = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
        if (held != NULL) {
            JGeometry::TVec3f vel;
            vel.zero();
            vel.z = 3.0f;
            held->mVel_0x3c = vel;
            field_0x250 = -1;
            startSound_801F0E34(0x40008, 0);
        }
    }
}

void Hinox_8049F9B4::vfunc_0x44() {
    s32 serial = field_0x250;
    if (serial >= 0) {
        ActorBase_804A5770* held = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
        if (held != NULL) {
            JGeometry::TVec3f vel;
            vel.zero();
            vel.z = 3.0f;
            held->mVel_0x3c = vel;
            field_0x250 = -1;
            startSound_801F0E34(0x40008, 0);
        }
    }
}

// Matching-only: the map sweep behind an inline wrapper. With the call written directly the result
// is tested from its copy and takes another register; through an inlined function it matches.
inline u8 Hinox_8049F9B4::sweepWall() {
    return sweepMapBox_801F2618(NULL, false);
}

inline s32 Hinox_8049F9B4::releasePlayer() {
    JGeometry::TVec3f releaseDir;
    releaseDir.zero();
    if (mDir_0x98 == 2) {
        releaseDir.set(0.0f, 15.0f, 0.0f);
    } else {
        releaseDir.set(0.0f, -15.0f, 0.0f);
    }
    if (field_0x254 >= 0) {
        f32 z, y, x;
        x = mPos.x;
        y = mPos.y;
        z = mPos.z;
        mPos.set(*getPlayerPos_8023E724(field_0x254));
        if (sweepMapBox_801F2618(NULL, false)) {
            f32 angle = JMath::atanTable_.atan2_(x - mPos.x, y - mPos.y) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180());
            releaseDir.x = 3.0f * JMath::sincosTable_.sinShort((s16)(s32)angle);
            releaseDir.y = 3.0f * JMath::sincosTable_.cosShort((s16)(s32)angle);
        }
        mPos.x = x;
        mPos.y = y;
        mPos.z = z;
        if (fn_8022F784(field_0x254, mSerial, &releaseDir)) {
            return 1;
        }
    }
    return 0;
}

void Hinox_8049F9B4::update() {
    // Matching-only: these two are declared here (assigned further down) so they are coloured before
    // the other locals; declared at their first use the registers of hitSerial and layer swap.
    s32 layer;
    s32 gemSerial;
    JGeometry::TVec3f pos = mPos;
    s32 playerDir = 0;
    f32 playerDist = 0.0f;

    if (mSpawnParam_0x90 == 1) {
        if (mPos.z > 0.0f) {
            if (mVel_0x3c.z == 0.0f) {
                return;
            }
            mVel_0x3c.z -= 1.0f;
            if (mVel_0x3c.z < -10.0f) {
                mVel_0x3c.z = -10.0f;
            }
            mPos += mVel_0x3c;
            return;
        }
        mPos.z = 0.0f;
        mVel_0x3c.zero();
        field_0xb0 = 0x9042012;
        mSpawnParam_0x90 = 0;
    }

    JGeometry::TVec3f vel;
    vel.set(mVel_0x3c);
    bool dead = true;
    if (mLife > 0) {
        dead = false;
    }
    if (updateHitReaction_801F3D94(dead) != 0 && mLife <= 0) {
        sweepMapBox_801F2618(NULL, false);
        return;
    }

    findTargetPlayer_801EEC98(mSerial, NULL, &playerDir, &playerDist, &field_0x268, 0, 0);

    vel.set(mVel_0x3c);
    s32 hitSerial = field_0x9c;
    bool hitByActor = false;
    if (hitSerial >= 0) {
        ActorBase_804A5770* hitActor = getActorManager_801F856C()->findActorBySerial_801F666C(hitSerial);
        if (hitActor != NULL) {
            hitByActor = true;
            if (hitActor->mActorId == 'BOYO') {
                mVel_0x3c.x *= 0.5f;
                mVel_0x3c.y *= 0.5f;
            }
        }
    }

    if (checkActorHit_801F2DB4('HBMB', 'NULL', NULL) || checkPlayerAttacks_801F2FAC() || hitByActor == true) {
        field_0xbc = 3;
        if (mLife > 0) {
            mVel_0x3c.set(vel);
        }
        if (mState == 9) {
            if (releasePlayer()) {
                field_0x254 = -1;
                field_0x24c = 0;
                mDir_0x98 ^= 1;
                field_0x248 = 4;
                field_0x234 = 8;
                mState = 1;
            }
        }
        findOverlappingPlayer_801F285C(NULL, NULL, true, -1);
        if (mState == 7) {
            s32 serial = field_0x250;
            if (serial >= 0) {
                ActorBase_804A5770* held = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (held != NULL) {
                    vel.zero();
                    vel.z = 3.0f;
                    held->mVel_0x3c = vel;
                    startSound_801F0E34(0x40008, 0);
                }
            }
            if (field_0x258 == 0) {
                field_0x258 = 1;
                if (playerDir != mDir_0x98) {
                    mDir_0x98 ^= 1;
                    playerDir = mDir_0x98;
                    field_0x248 = 4;
                    field_0x234 = 8;
                }
                field_0x24c = 0;
                mState = 1;
            }
        } else if (mState == 1) {
            if (field_0x258 == 0) {
                field_0x258 = 1;
                if (playerDir != mDir_0x98) {
                    mDir_0x98 ^= 1;
                    playerDir = mDir_0x98;
                    field_0x248 = 4;
                    field_0x234 = 8;
                }
            }
        }
        field_0x278 = 0.0f;
        field_0x274 = 0.0f;
        field_0x270 = 0.0f;
    }

    addCalc2_801F71A4(&mVel_0x3c.x, field_0x270, 0.3f, 1.0f);
    addCalc2_801F71A4(&mVel_0x3c.y, field_0x274, 0.3f, 1.0f);
    mPos += mVel_0x3c;

    if (field_0x240 == 0 && field_0x268 >= 0 && playerDist < 24.0f &&
        getPlayerLife_80237774(field_0x268) > 0 && fn_80236228(field_0x268) > 0 &&
        !fn_80236BEC(field_0x268) && mState == 5 && mState != 9) {
        field_0x254 = field_0x268;
        field_0xbc = 4;
        mState = 8;
    }

    if (mState != 8 && mState != 9) {
        if (mState == 5) {
            damagePlayersInBox_801F2B7C(4, -1, 3);
        } else {
            damagePlayersInBox_801F2B7C(mParamAtcp_0x114, -1, 1);
        }
    }

    u8 hitWall = sweepWall();

    switch (mState) {
    case 0:
        field_0x248 = 0;
        field_0x24c = 0;
        field_0x258 = 0;
        mState = 1;
        // fallthrough
    case 1:
        if (hitWall) {
            mDir_0x98 ^= 1;
            field_0x278 = 0.0f;
            field_0x274 = 0.0f;
            field_0x270 = 0.0f;
            mVel_0x3c.x = 0.0f;
            mVel_0x3c.y = 0.0f;
            field_0x248 = 4;
            field_0x234 = 8;
        }
        if (field_0x234 == 0) {
            field_0x248++;
            field_0x248 &= 3;
            startSound_801F0E34(0x400A4, 0);
            field_0x278 = 0.0f;
            field_0x274 = 0.0f;
            field_0x270 = 0.0f;
            if ((getField_0x248() & 1) == 0) {
                s16 moveAngle = (mDir_0x98 & 1) << 15;
                field_0x270 = 1.2f * JMath::sincosTable_.sinShort(moveAngle);
                if (getField_0x248() == 0) {
                    field_0x24c++;
                    if (field_0x24c > 2) {
                        moveAngle += (s16)(12288.0f - 24576.0f * randomFloat());
                        field_0x24c = 0;
                    }
                }
                field_0x274 = 1.2f * JMath::sincosTable_.cosShort(moveAngle);
            }
            field_0x234 = walkTimers_8049F888[getField_0x248()];
        }
        field_0x264 = walkFrames_8049F860[(mDir_0x98 == 2 ? 0 : 5) + getField_0x248()];
        if (field_0x264 == 28 || field_0x264 == 29) {
            break;
        }
        if ((field_0x240 == 0 && playerDir == mDir_0x98 && playerDist < 128.0f) || field_0x258 != 0) {
            field_0x258 = 0;
            if (playerDist > 48.0f && randomFloat() < 0.5f) {
                field_0x24c = 0;
                mState = 6;
            } else {
                mState = 2;
            }
        }
        break;

    case 2:
        field_0x234 = 5;
        field_0x248 = 0;
        field_0x24c = 0;
        field_0x278 = 0.0f;
        field_0x274 = 0.0f;
        field_0x270 = 0.0f;
        mVel_0x3c.x = 0.0f;
        mVel_0x3c.y = 0.0f;
        startSound_801F0E34(0x40092, 0);
        mState = 3;
        // fallthrough
    case 3:
        if (field_0x234 == 0) {
            field_0x234 = 5;
            field_0x248++;
            field_0x248 &= 1;
            if (getField_0x248() == 0) {
                field_0x24c++;
                if (field_0x24c > 3) {
                    mState = 4;
                }
            }
        }
        field_0x264 = laughFrames_8049F89C[(mDir_0x98 == 2 ? 0 : 2) + getField_0x248()];
        break;

    case 4:
        field_0x234 = 0;
        field_0x248 = 0;
        field_0x24c = 0;
        field_0x278 = 0.0f;
        field_0x274 = 0.0f;
        field_0x270 = 0.0f;
        mVel_0x3c.x = 0.0f;
        mVel_0x3c.y = 0.0f;
        findTargetPlayer_801EEC98(mSerial, &field_0x26c, &playerDir, &playerDist, NULL, field_0x268, 2);
        if (playerDir == -1) {
            hitWall = 1;
        } else {
            if (field_0x26c > 0x4000 && field_0x26c < 0xC000) {
                mDir_0x98 = 3;
            } else {
                mDir_0x98 = 2;
            }
            field_0x23c = 70;
            mState = 5;
        }
        // fallthrough
    case 5:
        if (field_0x23c == 0 || hitWall) {
            field_0x234 = 0;
            if (randomFloat() < 0.5f) {
                mDir_0x98 ^= 1;
                field_0x248 = 4;
                field_0x234 = 8;
            }
            field_0x24c = 0;
            field_0x240 = 100;
            field_0x278 = 0.0f;
            field_0x274 = 0.0f;
            field_0x270 = 0.0f;
            mVel_0x3c.x = 0.0f;
            mVel_0x3c.y = 0.0f;
            mState = 1;
            break;
        }
        field_0x270 = 2.0f * JMath::sincosTable_.sinShort(field_0x26c);
        field_0x274 = 2.0f * JMath::sincosTable_.cosShort(field_0x26c);
        if (field_0x234 == 0) {
            field_0x248++;
            if (getField_0x248() > 5) {
                startSound_801F0E34(0x40093, 0);
                field_0x248 = 0;
            }
            field_0x234 = chargeTimers_8049F960[getField_0x248()];
        }
        field_0x264 = chargeFrames_8049F930[(mDir_0x98 == 2 ? 0 : 6) + getField_0x248()];
        break;

    case 6:
        field_0x248 = 0;
        field_0x250 = -1;
        field_0x234 = throwTimers_8049F904[getField_0x248()];
        field_0x278 = 0.0f;
        field_0x274 = 0.0f;
        field_0x270 = 0.0f;
        mVel_0x3c.x = 0.0f;
        mVel_0x3c.y = 0.0f;
        findTargetPlayer_801EEC98(mSerial, &field_0x26c, &playerDir, &playerDist, &field_0x268, 0, 0);
        mState = 7;
        // fallthrough
    case 7:
        if (field_0x234 == 0) {
            if (getField_0x248() == 0) {
                pos.set(mPos);
                if (mDir_0x98 == 2) {
                    pos.x += -8.0f;
                    pos.y += -21.0f;
                    pos.z += 25.0f;
                } else {
                    pos.x += 8.0f;
                    pos.y += -31.0f;
                    pos.z += 15.0f;
                }
                field_0x250 = getActorManager_801F856C()->spawnActor_801F9484('OIWA', mLayer_0x4, &pos, 1, -1, -1);
            }
            field_0x248++;
            if (getField_0x248() == 8) {
                ActorBase_804A5770* rock = getActorManager_801F856C()->findActorBySerial_801F666C(field_0x250);
                if (rock != NULL) {
                    s16 throwAngle = dirToAngle_801F6874(mDir_0x98);
                    f32 speed = 2.0f + 2.0f * randomFloat();
                    throwAngle += (s32)(8192.0f - 16384.0f * randomFloat());
                    vel.set(speed * JMath::sincosTable_.sinShort(throwAngle),
                            speed * JMath::sincosTable_.cosShort(throwAngle),
                            3.0f);
                    rock->mVel_0x3c = vel;
                    startSound_801F0E34(0x40093, 0);
                    startSound_801F0E34(0x40008, 0);
                }
            }
            if (getField_0x248() > 10) {
                field_0x240 = 100;
                field_0x24c++;
                if (field_0x24c < 3) {
                    mState = 6;
                } else {
                    mDir_0x98 ^= 1;
                    field_0x248 = 4;
                    field_0x250 = -1;
                    field_0x234 = 8;
                    mState = 1;
                }
                return;
            }
            field_0x234 = throwTimers_8049F904[getField_0x248()];
        }
        field_0x264 = throwFrames_8049F8AC[(mDir_0x98 == 2 ? 0 : 11) + getField_0x248()];
        break;

    case 8:
        if (field_0x254 >= 0 && !fn_8022F948(field_0x254, mSerial)) {
            field_0x248 = 0;
            field_0x240 = 100;
            field_0xbc = 3;
            mState = 0;
            break;
        }
        field_0x248 = 0;
        field_0x24c = 0;
        field_0x25c = 0;
        field_0x260 = 0;
        field_0x234 = grabTimers_8049F9A0[getField_0x248()];
        field_0x238 = 0;
        field_0x284 = 0.0f;
        field_0x280 = 0.0f;
        field_0x27c = 0.0f;
        if (isOutsideView_801F6758(-130.0f, &mPos, mLayer_0x4)) {
            layer = mLayer_0x4;
            GameView_804A9950* view = getGameView_802D6A9C();
            const JGeometry::TBox2f* boxp = layer < 8 ? &view->mVisibleBox : &view->field_0xdc;
            JGeometry::TBox2f box;
            box = *boxp;
            pos.x = (box.i.x + box.f.x) / 2.0f;
            pos.y = (box.i.y + box.f.y) / 2.0f;
            field_0x26e = (s16)(s32)(JMath::atanTable_.atan2_(pos.x - mPos.x, pos.y - mPos.y) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
            field_0x27c = 15.0f * JMath::sincosTable_.sinShort(field_0x26e);
            field_0x280 = 15.0f * JMath::sincosTable_.cosShort(field_0x26e);
            if (mPos.y < pos.y) {
                mDir_0x98 = 2;
            } else {
                mDir_0x98 = 3;
            }
        }
        field_0x278 = 0.0f;
        field_0x274 = 0.0f;
        field_0x270 = 0.0f;
        mVel_0x3c.x = 0.0f;
        mVel_0x3c.y = 0.0f;
        startSound_801F0E34(0x40094, 0);
        mState = 9;
        // fallthrough
    case 9:
        pos.set(mPos);
        if (mDir_0x98 == 2) {
            pos.x += -8.0f;
            pos.y += -21.0f;
            pos.z += 25.0f;
        } else {
            pos.x += 8.0f;
            pos.y += -31.0f;
            pos.z += 15.0f;
        }
        pos.x += 4.0f - (f32)(field_0x24c * 8);
        if (field_0x254 >= 0 && fn_8022C5EC(field_0x254, 0xF) != 0 && field_0x25c < 10) {
            field_0x25c++;
        }
        if (field_0x238 == 0) {
            field_0x238 = 12;
            field_0x24c++;
            field_0x24c &= 1;
            if (field_0x25c < 10 && field_0x254 >= 0 && fn_80236228(field_0x254) > 0) {
                s16 dropAngle = dirToAngle_801F6874(mDir_0x98);
                s32 dropIdx = (s32)(7.99f * randomFloat());
                dropAngle -= (s16)(0x1000 - (field_0x24c << 13));
                dropAngle -= (s16)(1280.0f - 4096.0f * randomFloat());
                vel.x = 1.0f + 1.99f * randomFloat();
                vel.y = 1.0f + 1.99f * randomFloat();
                vel.z = 2.0f;
                for (s32 i = 0; i < 8; i++) {
                    if (field_0x254 >= 0 && fn_80236228(field_0x254) >= dropAmounts_8049F840[dropIdx]) {
                        gemSerial = getActorManager_801F856C()->spawnActorSimple_801F8544('RUPY', mLayer_0x4, &pos, dropIdx);
                        if (gemSerial >= 0) {
                            ActorBase_804A5770* gem = getActorManager_801F856C()->findActorBySerial_801F666C(gemSerial);
                            if (gem != NULL) {
                                if (!field_0x27c && !field_0x280) {
                                    vel.x *= JMath::sincosTable_.sinShort(dropAngle);
                                    vel.y *= JMath::sincosTable_.cosShort(dropAngle);
                                } else {
                                    vel.x *= JMath::sincosTable_.sinShort(field_0x26e);
                                    vel.y *= JMath::sincosTable_.cosShort(field_0x26e);
                                }
                                gem->mVel_0x3c = vel;
                            }
                            fn_802362C4(field_0x254, -dropAmounts_8049F840[dropIdx]);
                            break;
                        }
                    }
                    dropIdx++;
                    dropIdx &= 7;
                }
            }
        }
        if (field_0x254 >= 0) {
            if (isPlayerDead_80236B50(field_0x254) || fn_80230188(field_0x254) ||
                fn_8022DCD8(field_0x254) || fn_8022F478(field_0x254) ||
                getPlayerLife_80237774(field_0x254) <= 0 || fn_8022D534(field_0x254)) {
                if (releasePlayer()) {
                    field_0x254 = -1;
                    field_0x234 = 0;
                    field_0x248 = 5;
                    field_0x25c = 11;
                }
            }
            if (field_0x254 >= 0 && !fn_8022F8AC(field_0x254, mSerial)) {
                field_0x254 = -1;
                field_0x234 = 0;
                field_0x248 = 5;
                field_0x25c = 11;
            }
        }
        if (field_0x234 == 0) {
            field_0x248++;
            if ((getField_0x248() & 1) == 0 && field_0x25c < 10 && field_0x254 >= 0 && fn_80236228(field_0x254) > 0) {
                field_0x248 = 0;
            }
            if (getField_0x248() > 2) {
                if (mDir_0x98 == 2) {
                    vel.set(0.0f, 15.0f, 0.0f);
                } else {
                    vel.set(0.0f, -15.0f, 0.0f);
                }
                if (field_0x254 >= 0) {
                    pos.set(mPos);
                    mPos.set(*getPlayerPos_8023E724(field_0x254));
                    if (sweepMapBox_801F2618(NULL, false)) {
                        vel.zero();
                    }
                    mPos.set(pos);
                }
                if (releasePlayer()) {
                    field_0x254 = -1;
                }
            }
            if (getField_0x248() > 4) {
                field_0x248 = 4;
                if (field_0x254 >= 0) {
                    if (releasePlayer()) {
                        field_0x254 = -1;
                    }
                }
                if (field_0x254 < 0) {
                    field_0x24c = 0;
                    field_0x254 = -1;
                    mDir_0x98 ^= 1;
                    field_0x248 = 4;
                    field_0x234 = 8;
                    field_0xbc = 3;
                    mState = 1;
                    break;
                }
            }
            field_0x234 = grabTimers_8049F9A0[getField_0x248()];
        }
        if (getField_0x248() <= 2 && field_0x254 >= 0) {
            fn_8022F820(field_0x254, mSerial, &pos);
        }
        field_0x264 = grabFrames_8049F978[(mDir_0x98 == 2 ? 0 : 5) + getField_0x248()];
        break;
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
}

void Hinox_8049F9B4::draw() {
    drawSprite_801F06F0("enemy_gc_sob.bin", field_0x264 + 0x2B, NULL, 7, 1.0f, 1.0f);
}
