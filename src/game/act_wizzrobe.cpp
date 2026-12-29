#include "JSystem/JParticle/JPAEmitter.h"
#include "game/GameAudio.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/Effect.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/Camera.h"
#include "game/Player.h"
#include "game/act/act_wizzrobe.h"
#include "JSystem/JMath/JMath.h"

s32 lbl_804A0D50[20] = { 0, 1, 2, 3, 2, 4, 5, 6, 7, 6, 8, 9, 10, 11, 10, 12, 13, 14, 15, 14 };
s32 lbl_804A0DA0[23] = { 2, 1, 20, 20, 10, 16, 17, 18, 19, 16, 17, 18, 19, 20, 2, 3, 3, 4, 4, 5, 6, 7, 10 };
s32 lbl_804A0DFC[20] = { 20, 2, 1, 0, 20, 6, 5, 4, 20, 10, 9, 8, 20, 14, 13, 12, 2, 1, 1, 10 };
s32 lbl_804A0E4C[16] = { 0, 1, 2, 20, 4, 5, 6, 20, 8, 9, 10, 20, 12, 13, 14, 20 };
s32 lbl_804A0E8C[4] = { 10, 1, 1, 2 };
s32 lbl_804A0E9C[4] = { 16, 17, 18, 19 };
s32 lbl_804A0EAC[4] = { 0x4000, 0xC000, 0x8000, 0 };
s32 lbl_804A0EBC[8] = { 1, 5, 20, 50, 100, 150, 200, 300 };

// Not auto-inlined: update() calls these out of line in the original (docs/INLINING.md, pragma rule 1).
#pragma auto_inline off
// Out-of-line copy of TVec3<f32>::set(const TVec3&).
void fn_80178F10(JGeometry::TVec3f* dst, const JGeometry::TVec3f* src) {
    dst->set(*src);
}

// Out-of-line copy of TVec3<f32>::set(x, y, z).
JGeometry::TVec3f* fn_80178F00(JGeometry::TVec3f* v, f32 x, f32 y, f32 z) {
    v->set(x, y, z);
    return v;
}

// Out-of-line copy of TVec3<f32>::set(const TVec3&) on the emitter's mLocalDir (offset 0x18).
void fn_80178EE4(JPABaseEmitter* emitter, const JGeometry::TVec3f* trans) {
    emitter->mLocalDir.set(*trans);
}

// Out-of-line copy of TVec3<s16>::set(x, y, z).
void fn_80178ED4(JGeometry::TVec3<s16>* v, s16 x, s16 y, s16 z) {
    v->set(x, y, z);
}

// Out-of-line copy of JPABaseEmitter::setGlobalTranslation(const TVec3&).
void fn_80178EB8(JPABaseEmitter* emitter, const JGeometry::TVec3f* trans) {
    emitter->setGlobalTranslation(*trans);
}
#pragma auto_inline reset

// Shared by the destructor and vfunc_0x44.
inline void Wizzrobe_804A0EDC::killLinkedActor() {
    if (field_0x94 == 0 || (field_0x94 == 4 || field_0x94 == 5) || (field_0x94 == 1 || field_0x94 == 2) || field_0x94 == 3) {
        s32 serial = field_0x268;
        if (serial >= 0) {
            ActorBase_804A5770* target = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
            if (target != NULL) {
                field_0x268 = -1;
                target->mLife = 0;
            }
        }
    }
}

Wizzrobe_804A0EDC::~Wizzrobe_804A0EDC() {
    releaseEmitter_801EE434(mEmitters[0]);
    releaseEmitter_801EE434(mEmitters[1]);
    releaseEmitter_801EE434(mEmitters[2]);
    killLinkedActor();
}

void Wizzrobe_804A0EDC::vfunc_0x44() {
    killLinkedActor();
    field_0x238 = 0;
    field_0x2e4 = 0;
    field_0x244 = 0;
    field_0x230 = 8;
}

void Wizzrobe_804A0EDC::init() {
    field_0x2c8 = (mSpawnParam_0x90 >> 22) & 0x1F;
    field_0x94 = mSpawnParam_0x90 & 0xFF;
    mBox.set(-8.0f, -8.0f, 8.0f, 8.0f);
    mMapBox_0x80.set(-8.0f, -8.0f, 8.0f, 8.0f);
    field_0x24c = 0;
    field_0x250 = 0;
    field_0x254 = 0;
    field_0x258 = 0;
    field_0x25c = 0;
    field_0x238 = 0;
    field_0x23c = 0;
    field_0x240 = 0;
    field_0x244 = 0;
    field_0x248 = 0;
    for (int i = 0; i < 20; i++) {
        field_0x270[i] = -1;
    }
    mEmitters[0] = NULL;
    mEmitters[1] = NULL;
    mEmitters[2] = NULL;
    field_0x260 = 0;
    field_0x2e4 = 0;
    field_0x2d0 = 0.0f;
    field_0x2d4 = 0.0f;
    field_0x2d8 = 5.0f;
    field_0x268 = -1;
    field_0x26c = -1;
    field_0x2e0 = 0.0f;
    field_0x2cc = 0;
    field_0x264 = 0;
    field_0x234 = 0;
    field_0x2c0 = 0;
    field_0x2c4 = 200;
    field_0x2dc = 1.0f;
    field_0x2e8.z = 0.0f;
    field_0x2e8.y = 0.0f;
    field_0x2e8.x = 0.0f;
    mVel_0x3c.z = 0.0f;
    mVel_0x3c.y = 0.0f;
    mVel_0x3c.x = 0.0f;
    field_0x2f4.set(mPos);
    field_0x2e5 = 0;
    switch (field_0x94) {
    case 0:
    default:
        field_0x250 = 3.99f * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
        field_0x250 &= 3;
        if (mSpawnParam_0x90 >> 27) {
            if (!isScreenFlagSet_0x34()) {
                mParamDstr_0x1a8 = 0;
                field_0x2e5 = 1;
            }
        }
        field_0x230 = 0;
        break;
    case 10:
    case 11:
        mParamDstr_0x1a8 = 0;
        mBox.set(-6.0f, -6.0f, 6.0f, 6.0f);
        mMapBox_0x80.set(-2.0f, -2.0f, 2.0f, 2.0f);
        mLife = 10000;
        field_0x238 = 10;
        field_0x23c = 10;
        field_0x240 = 200;
        mPos.z = 8.0f;
        field_0x230 = 12;
        break;
    case 20:
        field_0x2dc = 1.2f;
        // fallthrough
    case 21:
        mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x506, 0, 1, NULL, NULL, true, field_0x2dc);
        mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x507, 0, 1, NULL, NULL, true, field_0x2dc);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x508, 0, 1, NULL, NULL, true, 1.0f);
        mParamDstr_0x1a8 = 0;
        field_0x238 = 10;
        mLife = 10000;
        field_0x230 = 13;
        break;
    case 22:
    case 31:
        field_0x2dc = 1.2f;
        // fallthrough
    case 23:
        mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x506, 0, 1, NULL, NULL, true, field_0x2dc);
        mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x507, 0, 1, NULL, NULL, true, field_0x2dc);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x508, 0, 1, NULL, NULL, true, 1.0f);
        mParamDstr_0x1a8 = 0;
        field_0x238 = 30;
        mLife = 10000;
        field_0x230 = 15;
        break;
    case 30:
        mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x50d, 1, 1, NULL, NULL, true, field_0x2dc);
        mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x50e, 1, 1, NULL, NULL, true, field_0x2dc);
        mParamDstr_0x1a8 = 0;
        field_0x23c = 40;
        mLife = 10000;
        field_0x230 = 16;
        break;
    }
}

// FIXME(shotgun): 98.96 %, missing/extra; behaviour drift.
void Wizzrobe_804A0EDC::update() {
    s32 dir = 0;
    s32 player = 0;
    u16 angle = 0;
    f32 dist = 0.0f;

    if (field_0x2e5 == 1 && (mSpawnParam_0x90 >> 27) != 0) {
        if (!isScreenFlagSet_0x34()) {
            return;
        }
        mParamDstr_0x1a8 = 1;
        field_0x2e5 = 0;
    }

    if (field_0x94 == 0 || (field_0x94 == 4 || field_0x94 == 5) || (field_0x94 == 1 || field_0x94 == 2) || field_0x94 == 3) {
        gGameRoot2_8053AB10->field_0x24->addFocusPoint_8030C210(&mPos);
    }

    if (updateHitReaction_801F3D94(1) != 0) {
        field_0xb0 = 0;
        sweepMapBox_801F2618(NULL, false);
        return;
    }

    if (field_0x2e4 == 1) {
        s32 prevLife = mLife;
        bool hit = false;
        const u32 excludeIds[7] = { ACTOR_WIZR, ACTOR_FIRE, ACTOR_BLZE, ACTOR_DDGO, ACTOR_FLME, ACTOR_THCL, ACTOR_NULL };
        if (checkActorHit_801F2DB4(ACTOR_NULL, ACTOR_NULL, excludeIds)) {
            if (prevLife != mLife) {
                hit = true;
            } else {
                mHitTimer_0xd8 = 0;
                mHitTimerStart_0xdc = 0;
            }
        }
        if (hit == true || checkPlayerAttacks_801F2FAC()) {
            field_0x238 = 0;
            field_0x2e4 = 0;
            field_0x244 = 0;
            field_0x230 = 8;
            sweepMapBox_801F2618(NULL, false);
            s32 serial = field_0x268;
            if (serial >= 0) {
                ActorBase_804A5770* target = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (target != NULL) {
                    target->mLife = 0;
                }
                field_0x268 = -1;
            }
            if (mLife > 0) {
                return;
            }
            if (field_0x94 == 1) {
                for (s32 i = 0; i < 20; i++) {
                    s32 s = field_0x270[i];
                    if (s >= 0) {
                        ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(s);
                        if (a != NULL) {
                            field_0x270[i] = -1;
                            a->field_0x94 = 1;
                        }
                    }
                }
            }
            s32 bit = field_0x2c8;
            if (bit != 0) {
                getGameView_802D6A9C()->setSwitchBit_802D8050(bit, true, 0xFF);
            }
            if (field_0x94 != 3) {
                return;
            }
            s32 count = 0;
            s32 idx = 7;
            while (0 < field_0x2c4 && count < 100 && idx >= 0) {
                if (field_0x2c4 >= lbl_804A0EBC[idx]) {
                    field_0x2c4 -= lbl_804A0EBC[idx];
                    s32 s = getActorManager_801F856C()->spawnActorSimple_801F8544(ACTOR_RUPY, getField_0x4(), &mPos, idx | 0x220000);
                    if (s >= 0) {
                        ActorBase_804A5770* rupy = getActorManager_801F856C()->findActorBySerial_801F666C(s);
                        if (rupy != NULL) {
                            JGeometry::TVec3f vel;
                            vel.x = 2.0f - 4.0f * randFloat_80154744();
                            vel.y = 2.0f - 4.0f * randFloat_80154744();
                            vel.z = 5.0f * randFloat_80154744() + 10.0f;
                            rupy->mVel_0x3c = vel;
                        }
                    }
                } else {
                    idx--;
                }
                count++;
            }
            return;
        }
    }

    if (field_0x94 != 10 && field_0x94 != 11 && field_0x94 != 22 && field_0x94 != 23 && field_0x94 != 31) {
        addCalc2_801F71A4(&mVel_0x3c.x, field_0x2e8.x, 0.3f, 1.0f);
        addCalc2_801F71A4(&mVel_0x3c.y, field_0x2e8.y, 0.3f, 1.0f);
        addCalc2_801F71A4(&field_0x2d0, field_0x2d4, 0.5f, field_0x2d8);
    }

    mPos.add(mVel_0x3c);

    if (field_0x2e4 == 1 || field_0x94 == 10 || field_0x94 == 11) {
        damagePlayersInBox_801F2B7C(-100, -1, 1);
    }

    if (field_0x94 == 3) {
        sweepMapBox_801F2618(NULL, false);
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

    switch (field_0x230) {
    case 0:
        field_0x24c = 0;
        field_0x238 = 0;
        switch (field_0x94) {
        case 0:
            field_0x23c = (s32)(30.0f * randFloat_80154744()) + 30;
            break;
        case 4:
        case 5:
            field_0x23c = (s32)(50.0f * randFloat_80154744()) + 50;
            break;
        default:
            field_0x23c = (s32)(100.0f * randFloat_80154744()) + 100;
            break;
        }
        field_0x2d4 = 0.0f;
        field_0x2d8 = 10.0f;
        field_0xb0 = 0;
        field_0x230 = 1;
        // fallthrough
    case 1:
        if (field_0x23c == 30) {
            findTargetPlayer_801EEC98(mSerial, NULL, &dir, NULL, &player, 0, 1);
            setBox_80154590(&mMapBox_0x80, -2.0f, -2.0f, 2.0f, 2.0f);
            JGeometry::TVec3f savedPos;
            fn_80178F10(&savedPos, &mPos);
            bool found = false;
            if (player >= 0) {
                for (s32 i = 0; i < 4; i++) {
                    fn_80178F10(&mPos, &*getPlayerPos_8023E724(player));
                    f32 sinVal = JMath::sincosTable_.sinShort(field_0x250 * 0x4000);
                    f32 rangeX = 64.0f * randFloat_80154744() + 64.0f;
                    mPos.x += rangeX * sinVal;
                    f32 rangeY = 64.0f * randFloat_80154744() + 64.0f;
                    mPos.y += rangeY * JMath::sincosTable_.cosShort(field_0x250 * 0x4000);
                    mPos.z = 0.0f;
                    field_0x250 += (s32)(2.99f * randFloat_80154744()) + 1;
                    field_0x250 &= 3;
                    if (!sweepMapBox_801F2618(NULL, false)) {
                        findTargetPlayer_801EEC98(mSerial, NULL, &dir, NULL, NULL, 0, 1);
                        if (dir != -1) {
                            mDir_0x98 = dir;
                        }
                        spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x50A, 0, 1, NULL, NULL, true, 1.0f);
                        spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x50B, 0, 1, NULL, NULL, true, 1.0f);
                        startSound_801F0E34(0x40077, 0);
                        setBox_80154590(&mMapBox_0x80, -8.0f, -8.0f, 8.0f, 8.0f);
                        return;
                    }
                }
            }
            setBox_80154590(&mMapBox_0x80, -8.0f, -8.0f, 8.0f, 8.0f);
            field_0x23c = 31;
            fn_80178F10(&mPos, &savedPos);
        }
        if (field_0x23c == 0) {
            field_0x260 = lbl_804A0DFC[mDir_0x98 * 4 + field_0x24c];
            field_0x2d0 = 255.0f;
            field_0x2d4 = 255.0f;
            field_0x2d8 = 5.0f;
            field_0x230 = 6;
            field_0x23c = 10;
            field_0x238 = 40;
        }
        break;
    case 6:
        field_0xb0 = 2;
        field_0x2e4 = 1;
        field_0x24c = 0;
        field_0x254 = 0;
        field_0x258 = 0;
        field_0x230 = 7;
        // fallthrough
    case 7:
        sweepMapBox_801F2618(NULL, false);
        if (field_0x94 == 1 || field_0x94 == 2 || field_0x94 == 3) {
            if (field_0x24c <= 3) {
                s32 mode = 1;
                if (field_0x94 == 3) {
                    mode = 0;
                }
                findTargetPlayer_801EEC98(mSerial, &angle, &dir, &dist, &player, 0, mode);
                if (field_0x94 != 3) {
                    for (s32 i = 0; i < 20; i++) {
                        s32 s = field_0x270[i];
                        if (s >= 0) {
                            ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(s);
                            if (a == NULL) {
                                field_0x270[i] = -1;
                                if (field_0x264 > 0) {
                                    field_0x264--;
                                }
                            } else {
                                dir = -1;
                            }
                        }
                    }
                }
                if (dir >= 0) {
                    mDir_0x98 = dir;
                }
                if (field_0x94 == 3) {
                    if (field_0x248 == 0) {
                        field_0x2c4--;
                        if (field_0x2c4 < 0) {
                            field_0x2c4 = 0;
                        }
                        field_0x248 = 8;
                    }
                    if (dist < 64.0f) {
                        field_0x234 = 1;
                        angle += 0x8000;
                        field_0x2e8.x = 1.2f * JMath::sincosTable_.sinShort(angle);
                        field_0x2e8.y = 1.2f * JMath::sincosTable_.cosShort(angle);
                    } else {
                        field_0x234 = 0;
                        field_0x2e8.z = 0.0f;
                        field_0x2e8.y = 0.0f;
                        field_0x2e8.x = 0.0f;
                    }
                }
            } else {
                field_0x234 = 0;
                field_0x2e8.z = 0.0f;
                field_0x2e8.y = 0.0f;
                field_0x2e8.x = 0.0f;
            }
        }
        if (field_0x24c == 3 && field_0x94 == 3) {
            field_0x238 = 20;
            if (dir >= 0) {
                if (fn_80236228(player) > 0) {
                    if (dist < 48.0f) {
                        field_0x254++;
                        if (field_0x254 > 30) {
                            s32 s = field_0x268;
                            if (s >= 0) {
                                ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(s);
                                if (a != NULL) {
                                    field_0x268 = -1;
                                    a->mLife = 0;
                                }
                                field_0x238 = 0;
                            }
                        }
                    } else {
                        field_0x254 = 0;
                    }
                } else {
                    field_0x258++;
                    if (field_0x258 > 120) {
                        ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(field_0x268);
                        if (a != NULL) {
                            field_0x268 = -1;
                            a->mLife = 0;
                        }
                        field_0x238 = 0;
                    }
                }
            } else {
                field_0x238 = 0;
            }
        }
        if (field_0x238 == 0) {
            field_0x238 = lbl_804A0DA0[field_0x24c];
            field_0x24c++;
            if (field_0x24c == 3) {
                s32 kind = field_0x94;
                s32 spawnArg = 10;
                s32 spawnArg2 = 21;
                if (kind == 1 || kind == 2) {
                    for (s32 i = 0; i < 20; i++) {
                        s32 s = field_0x270[i];
                        if (s >= 0) {
                            ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(s);
                            if (a == NULL) {
                                field_0x270[i] = -1;
                                if (field_0x264 > 0) {
                                    field_0x264--;
                                }
                            } else {
                                kind = 0;
                                break;
                            }
                        }
                    }
                }
                switch (kind) {
                case 5: {
                    s32 s = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BOIB, getField_0x4(), &mPos, 0, -1, -1);
                    if (s >= 0) {
                        ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(s);
                        startSound_801F0E34(0x30035, 0);
                        if (a != NULL) {
                            JGeometry::TVec3f vel;
                            vel.x = 2.5f * JMath::sincosTable_.sinShort(dirToAngle_801F6874(mDir_0x98));
                            vel.y = 2.5f * JMath::sincosTable_.cosShort(dirToAngle_801F6874(mDir_0x98));
                            vel.z = 0.0f;
                            a->mVel_0x3c = vel;
                            a->mDir_0x98 = mDir_0x98;
                        }
                        field_0x244 = 60;
                        field_0x230 = 8;
                    }
                    break;
                }
                case 4:
                    spawnArg = 11;
                    // fallthrough
                case 0: {
                    s32 s = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_WIZR, getField_0x4(), &mPos, spawnArg, -1, -1);
                    if (s >= 0) {
                        ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(s);
                        if (a != NULL) {
                            JGeometry::TVec3f vel;
                            vel.x = 2.5f * JMath::sincosTable_.sinShort(dirToAngle_801F6874(mDir_0x98));
                            vel.y = 2.5f * JMath::sincosTable_.cosShort(dirToAngle_801F6874(mDir_0x98));
                            vel.z = 0.0f;
                            a->mVel_0x3c = vel;
                            a->mDir_0x98 = mDir_0x98;
                        }
                        startSound_801F0E34(0x40079, 0);
                        field_0x244 = 60;
                        field_0x230 = 8;
                    }
                    break;
                }
                case 1:
                case 2:
                    startSound_801F0E34(0x40078, 0);
                    // fallthrough
                case 3: {
                    JGeometry::TVec3f spawnPos;
                    fn_80178F10(&spawnPos, &mPos);
                    spawnPos.z = 24.0f;
                    if (kind == 1) {
                        spawnPos.z -= 4.0f;
                        spawnArg2 = 20;
                    }
                    if (kind == 3) {
                        spawnArg2 = 30;
                    } else {
                        field_0x238 += 10;
                    }
                    field_0x268 = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_WIZR, getField_0x4(), &spawnPos, spawnArg2, -1, -1);
                    if (field_0x268 >= 0) {
                        if (field_0x270[0] < 0) {
                            field_0x270[0] = field_0x268;
                        }
                        Wizzrobe_804A0EDC* a = (Wizzrobe_804A0EDC*)getActorManager_801F856C()->findActorBySerial_801F666C(field_0x268);
                        if (a != NULL) {
                            a->field_0x238 = field_0x238;
                            a->field_0x26c = mSerial;
                        }
                    }
                    break;
                }
                }
            }
            if (field_0x94 != 3 && field_0x24c == 4) {
                startSound_801F0E34(0x40079, 0);
            }
            if (field_0x24c > 4) {
                if (field_0x94 == 3) {
                    ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(field_0x268);
                    if (a != NULL) {
                        field_0x268 = -1;
                        a->mLife = 0;
                    }
                }
                field_0x244 = 60;
                field_0x230 = 8;
                break;
            }
        }
        if (field_0x23c == 0) {
            field_0x260 = lbl_804A0D50[mDir_0x98 * 5 + field_0x24c];
        }
        break;
    case 8:
        field_0x2e8.z = 0.0f;
        field_0x2e8.y = 0.0f;
        field_0x2e8.x = 0.0f;
        mVel_0x3c.z = 0.0f;
        mVel_0x3c.y = 0.0f;
        mVel_0x3c.x = 0.0f;
        if (field_0x244 != 0) {
            break;
        }
        field_0x24c = 0;
        field_0x230 = 9;
        // fallthrough
    case 9:
        if (field_0x238 == 0) {
            field_0x2e4 = 0;
            field_0xb0 = 0;
            field_0x260 = lbl_804A0E4C[mDir_0x98 * 4 + field_0x24c];
            field_0x238 = lbl_804A0E8C[field_0x24c];
            field_0x24c++;
            field_0x2d4 = 0.0f;
            field_0x2d8 = 10.0f;
            if (field_0x24c > 3) {
                field_0x230 = 10;
            }
        }
        break;
    case 10:
        field_0x24c = 0;
        field_0x230 = 11;
        // fallthrough
    case 11:
        if (field_0x238 == 0) {
            field_0x238 = 3;
            field_0x260 = lbl_804A0E9C[field_0x24c];
            field_0x24c++;
            if (field_0x24c > 3) {
                field_0x230 = 0;
            }
        }
        break;
    case 12:
        if (mEmitters[0] == NULL) {
            switch (field_0x94) {
            case 10:
                mEmitters[0] = spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x50C, 1, 1, NULL, NULL, true, 1.0f);
                break;
            case 11:
                mEmitters[0] = spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x19B, 1, 1, NULL, NULL, true, 1.0f);
                mEmitters[1] = spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x19B, 1, 1, NULL, NULL, true, 1.0f);
                break;
            }
            if (mEmitters[0] != NULL) {
                if (field_0x94 == 10) {
                    switch (mDir_0x98) {
                    case 0: {
                        JGeometry::TVec3f v;
                        fn_80178EE4(mEmitters[0], fn_80178F00(&v, 1.0f, 0.0f, 0.0f));
                        break;
                    }
                    case 1: {
                        JGeometry::TVec3f v;
                        fn_80178EE4(mEmitters[0], fn_80178F00(&v, -1.0f, 0.0f, 0.0f));
                        break;
                    }
                    case 2: {
                        JGeometry::TVec3f v;
                        fn_80178EE4(mEmitters[0], fn_80178F00(&v, 0.0f, 0.0f, 1.0f));
                        break;
                    }
                    case 3: {
                        JGeometry::TVec3f v;
                        fn_80178EE4(mEmitters[0], fn_80178F00(&v, 0.0f, 0.0f, -1.0f));
                        break;
                    }
                    }
                } else {
                    JGeometry::TVec3<s16> rot;
                    fn_80178ED4(&rot, 0, lbl_804A0EAC[mDir_0x98], 0);
                    mEmitters[0]->setGlobalRotation(rot);
                }
            }
            if (field_0x94 == 11 && mEmitters[1] != NULL) {
                JGeometry::TVec3<s16> rot;
                fn_80178ED4(&rot, 0, lbl_804A0EAC[mDir_0x98], 0);
                mEmitters[1]->setGlobalRotation(rot);
            }
        } else {
            setEmitterPos_8013CB44(mEmitters[0], &mPos, 1, 1, true);
            if (field_0x94 == 11) {
                setEmitterPos_8013CB44(mEmitters[1], &mPos, 1, 1, true);
                if (field_0x238 == 0) {
                    JGeometry::TVec3f p;
                    fn_80178F10(&p, &mPos);
                    if ((mDir_0x98 & 2) == 0) {
                        p.y += 8.0f;
                    }
                    getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BLZE, getField_0x4(), &p, 0xE0C0, -1, -1);
                    field_0x238 = 5;
                }
            }
        }
        {
            u8 hitWall = sweepMapBox_801F2618(NULL, false);
            if (field_0x240 == 0 || (field_0x23c == 0 && isOutsideView_801F6758(0.0f, &mPos, getField_0x4())) || hitWall) {
                mAlive = false;
                if (field_0x94 == 11) {
                    spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x19D, 1, 1, NULL, NULL, true, 1.0f);
                }
                if (mEmitters[0] != NULL) {
                    mEmitters[0]->becomeInvalidEmitter();
                }
                if (mEmitters[1] != NULL) {
                    mEmitters[1]->becomeInvalidEmitter();
                }
            }
        }
        break;
    case 13:
        if (mLife == 0) {
            if (mEmitters[0] != NULL) {
                mEmitters[0]->becomeInvalidEmitter();
            }
            if (mEmitters[1] != NULL) {
                mEmitters[1]->becomeInvalidEmitter();
            }
            spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x509, 0, 1, NULL, NULL, true, field_0x2dc);
            mAlive = false;
        } else if (field_0x238 == 0) {
            findTargetPlayer_801EEC98(mSerial, &angle, &dir, NULL, &player, 0, 1);
            if (player >= 0) {
                field_0x2e8.x = 2.0f * JMath::sincosTable_.sinShort(angle);
                field_0x2e8.y = 2.0f * JMath::sincosTable_.cosShort(angle);
                field_0x24c = player;
                field_0x230 = 14;
            } else {
                if (mEmitters[0] != NULL) {
                    mEmitters[0]->becomeInvalidEmitter();
                }
                if (mEmitters[1] != NULL) {
                    mEmitters[1]->becomeInvalidEmitter();
                }
                spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x509, 0, 1, NULL, NULL, true, field_0x2dc);
                mAlive = false;
            }
        }
        break;
    case 14:
        findTargetPlayer_801EEC98(mSerial, &angle, &dir, &dist, &player, field_0x24c, 2);
        if (mEmitters[0] != NULL) {
            fn_80178EB8(mEmitters[0], &mPos);
        }
        if (mEmitters[1] != NULL) {
            fn_80178EB8(mEmitters[1], &mPos);
        }
        if (player < 0) {
            if (mEmitters[0] != NULL) {
                mEmitters[0]->becomeInvalidEmitter();
            }
            if (mEmitters[1] != NULL) {
                mEmitters[1]->becomeInvalidEmitter();
            }
            spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x509, 0, 1, NULL, NULL, true, field_0x2dc);
            mAlive = false;
        } else {
            if (dir != -1) {
                field_0x2e8.x = 2.0f * JMath::sincosTable_.sinShort(angle);
                field_0x2e8.y = 2.0f * JMath::sincosTable_.cosShort(angle);
            }
            if (dist < 4.0f) {
                field_0x2e8.z = 0.0f;
                field_0x2e8.y = 0.0f;
                field_0x2e8.x = 0.0f;
                mVel_0x3c.z = 0.0f;
                mVel_0x3c.y = 0.0f;
                mVel_0x3c.x = 0.0f;
                field_0x24c = 0;
                field_0x250 = 0;
                s32 num = 4;
                u32 spawnArg = 22;
                if (field_0x94 == 21) {
                    spawnArg = 23;
                    num = 20;
                }
                for (s32 i = 0; i < num; i++) {
                    field_0x268 = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_WIZR, getField_0x4(), &mPos, spawnArg, -1, -1);
                    s32 s = field_0x268;
                    if (s >= 0) {
                        Wizzrobe_804A0EDC* a = (Wizzrobe_804A0EDC*)getActorManager_801F856C()->findActorBySerial_801F666C(s);
                        if (a != NULL) {
                            a->field_0x2cc = i * (u16)(0x10000 / num);
                            a->field_0x26c = field_0x26c;
                        }
                    }
                }
                if (mEmitters[0] != NULL) {
                    mEmitters[0]->becomeInvalidEmitter();
                }
                if (mEmitters[1] != NULL) {
                    mEmitters[1]->becomeInvalidEmitter();
                }
                spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x509, 0, 1, NULL, NULL, true, field_0x2dc);
                if (spawnArg == 22) {
                    s32 parentSerial = field_0x26c;
                    if (parentSerial >= 0) {
                        Wizzrobe_804A0EDC* parent = (Wizzrobe_804A0EDC*)getActorManager_801F856C()->findActorBySerial_801F666C(parentSerial);
                        if (parent != NULL) {
                            parent->field_0x25c++;
                        }
                    }
                }
                mAlive = false;
            }
        }
        break;
    case 15:
        fn_80178F10(&mPos, &field_0x2f4);
        mPos.x += field_0x2e0 * JMath::sincosTable_.sinShort(field_0x2cc);
        mPos.y += field_0x2e0 * JMath::sincosTable_.cosShort(field_0x2cc);
        if (mEmitters[0] != NULL) {
            fn_80178EB8(mEmitters[0], &mPos);
        }
        if (mEmitters[1] != NULL) {
            fn_80178EB8(mEmitters[1], &mPos);
        }
        field_0x2e0 += 2.0f;
        field_0x2cc += 0x500;
        if (field_0x238 == 0) {
            JGeometry::TVec3f p;
            fn_80178F10(&p, &mPos);
            for (s32 i = 0; i < 4; i++) {
                if (!sweepMapBox_801F2618(NULL, false) && !isOutsideView_801F6758(0.0f, &p, getField_0x4())) {
                    u32 spawnId = ACTOR_POPO;
                    s32 spawnArg = 1;
                    if (field_0x94 == 22) {
                        spawnArg = 5;
                        spawnId = ACTOR_STAL;
                    } else if (field_0x94 == 31) {
                        spawnId = ACTOR_POOH;
                        spawnArg = 0;
                    }
                    field_0x268 = getActorManager_801F856C()->spawnActor_801F9484(spawnId, getField_0x4(), &p, spawnArg, -1, -1);
                    if (field_0x268 >= 0) {
                        if (mEmitters[0] != NULL) {
                            mEmitters[0]->becomeInvalidEmitter();
                        }
                        if (mEmitters[1] != NULL) {
                            mEmitters[1]->becomeInvalidEmitter();
                        }
                        spawnEmitter_8013CC50(getField_0x4(), &mPos, 0x509, 0, 1, NULL, NULL, true, field_0x2dc);
                        if (field_0x94 == 22) {
                            ActorBase_804A5770* a = getActorManager_801F856C()->findActorBySerial_801F666C(field_0x268);
                            if (a != NULL) {
                                JGeometry::TVec3f vel;
                                vel.zero();
                                vel.z = -0.1f;
                                a->mVel_0x3c = vel;
                            }
                        }
                        s32 parentSerial = field_0x26c;
                        if (parentSerial >= 0) {
                            Wizzrobe_804A0EDC* parent = (Wizzrobe_804A0EDC*)getActorManager_801F856C()->findActorBySerial_801F666C(parentSerial);
                            if (parent != NULL) {
                                parent->field_0x270[parent->field_0x264] = field_0x268;
                                parent->field_0x264++;
                            }
                            break;
                        }
                    }
                }
                fn_80178F10(&p, &mPos);
                p.x += 24.0f * JMath::sincosTable_.sinShort((i + 1) * 0x4000);
                p.y += 24.0f * JMath::sincosTable_.cosShort((i + 1) * 0x4000);
            }
            mAlive = false;
        }
        break;
    case 16:
        if (mLife != 0) {
            startSound_801F0E34(0x4007C, 0);
            s32 parentSerial = field_0x26c;
            if (parentSerial >= 0) {
                ActorBase_804A5770* parent = getActorManager_801F856C()->findActorBySerial_801F666C(parentSerial);
                if (parent != NULL) {
                    fn_80178F10(&mPos, &parent->mPos);
                    mPos.y -= 24.0f;
                    if (mEmitters[0] != NULL) {
                        setEmitterPos_8013CB44(mEmitters[0], &mPos, 1, 1, true);
                    }
                    if (mEmitters[1] != NULL) {
                        setEmitterPos_8013CB44(mEmitters[1], &mPos, 1, 1, true);
                    }
                }
            }
            if (field_0x23c == 0) {
                player = -1;
                s32 bestPlayer = 0;
                dist = -1.0f;
                dir = -1;
                for (s32 i = 0; i < 4; i++) {
                    if (isPlayerActive_8023F264(i) && !fn_80230188(i) && !fn_8022DCD8(i) && getField_0x4() == getPlayerLayer_8023DE58(i) && !isPlayerDead_80236B50(i) && !fn_8022D534(i)) {
                        f32 dx = mPos.x - getPlayerPos_8023E724(i)->x;
                        f32 dy = mPos.y - getPlayerPos_8023E724(i)->y;
                        if (-1.0f == dist || dist > sqrtf_80154378(dx * dx + dy * dy)) {
                            dist = sqrtf_80154378(dx * dx + dy * dy);
                            angleToDir_801F681C((s32)(JMath::atanTable_.atan2_(-dx, -dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180())));
                            bestPlayer = i;
                            if (getPlayerLeader_8022F3DC(i) < 0) {
                                player = i;
                            } else {
                                player = getPlayerLeader_8022F3DC(i);
                            }
                        }
                    }
                }
                if (dir != -1) {
                    mDir_0x98 = dir;
                }
                if (player >= 0 && fn_80236228(player) > 0) {
                    fn_802362C4(player, -1);
                    const JGeometry::TVec3f* pPos = getPlayerPos_8023E724(bestPlayer);
                    s32 s = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_RUPY, getField_0x4(), pPos, 0x1B0000, -1, -1);
                    if (s >= 0) {
                        Wizzrobe_804A0EDC* rupy = (Wizzrobe_804A0EDC*)getActorManager_801F856C()->findActorBySerial_801F666C(s);
                        if (rupy != NULL) {
                            rupy->field_0x26c = mSerial;
                        }
                    }
                    field_0x254++;
                    field_0x254 &= 0x3F;
                    if (field_0x254 == 0) {
                        startSound_801F0E34(0x4007D, 0);
                    }
                }
                field_0x23c = 2;
            }
        } else {
            if (mEmitters[0] != NULL) {
                mEmitters[0]->becomeInvalidEmitter();
            }
            if (mEmitters[1] != NULL) {
                mEmitters[1]->becomeInvalidEmitter();
            }
            mAlive = false;
        }
        break;
    }
}

void Wizzrobe_804A0EDC::draw() {
    if (field_0x94 == 20 || (field_0x94 == 21 || field_0x94 == 22 || field_0x94 == 23) || (field_0x94 == 30 || field_0x94 == 31)) {
        return;
    }
    if (field_0x230 == 1) {
        return;
    }
    if (field_0x230 == 0) {
        return;
    }
    SpriteParams_801F5AE0 params;
    if (field_0x94 == 10 || field_0x94 == 11) {
        return;
    }
    params.field_0x10.a = (u8)(s32)field_0x2d0;
    if (field_0x234 == 1) {
        params.field_0x30 = 0x11;
    }
    drawSprite_801F06F0("enemy_gc_sob.bin", field_0x260 + 233, &params, 0, 1.0f, 1.0f);
}
