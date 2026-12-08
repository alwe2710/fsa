#include "game/GameAudio.h"
#include "game/ActorManager.h"
#include "game/act/act_quicksand.h"
#include "game/act/act_antlion_80212E3C.h"
#include "game/Effect.h"
#include "game/GameGlobals.h"
#include "game/Map.h"
#include "game/SpriteParams.h"
#include "game/RotMatrix.h"
#include "JSystem/JParticle/JPAEmitter.h"

// Sprite frame tables of the actor: (frame, duration) pairs ending in -1.
static const s16 lbl_8046A520[] = {0, 4, 1, 4, 2, 4, 3, 8, -1, -1};
static const s16 lbl_8046A534[] = {1, 2, 2, 10, 3, 10, -1, -1};
static const s16 lbl_8046A544[] = {2, 6, 3, 20, -1, -1};
static const s16 lbl_8046A550[] = {3, 8, 2, 4, 1, 4, 0, 4, -1, -1};
static const s16* lbl_804A6330[] = {lbl_8046A520, lbl_8046A534, lbl_8046A544, lbl_8046A550};

// The dust puff both the mode-3 setup and the last frames of mState 6 start: scaled like the
// actor and tinted like the shadow circle.
static inline void spawnDust(Antlion_804A6340* self) {
    JPABaseEmitter* emitter = spawnEmitter_8013CC50(self->mLayer_0x4, &self->mPos, 0x1DA, 0, 0, NULL, NULL, true, 1.0f);
    if (emitter != NULL) {
        emitter->setGlobalScale(self->field_0x54);
        JUtility::TColor color = gGameRoot2_8053AB10->field_0x2c->field_0x4;
        emitter->setGlobalPrmColor(color.r, color.g, color.b);
    }
}

Antlion_804A6340::Antlion_804A6340() {}

void Antlion_804A6340::init() {
    EnemyBase_804A4808::init();
    mBox.i.x = 1.0f;
    mBox.i.y = 1.0f;
    mBox.f.x = -1.0f;
    mBox.f.y = -1.0f;
    mBox2.i.x = -8.0f;
    mBox2.i.y = -8.0f;
    mBox2.f.x = 8.0f;
    mBox2.f.y = 8.0f;
    mMapBox_0x80.i.x = 1.0f;
    mMapBox_0x80.i.y = 1.0f;
    mMapBox_0x80.f.x = -1.0f;
    mMapBox_0x80.f.y = -1.0f;
    field_0xb0 = 0;
    mDir_0x98 = 2;
    mFlags |= 0x80;
    mPos.y -= 2.0f;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mState = 0;
    mStateTimer = 0;
    field_0x250 = -1;
    mSpeed = 0.0f;
    mTargetSpeed = 0.0f;
    mAnim.setKeyTables_801D2608(lbl_804A6330, 4);
    mAnim.startAnim_801D22DC(1, 2, false);
}

// FIXME(shotgun): 98.54 %, regalloc-only; behaviour clean.
void Antlion_804A6340::fn_80213774(int mode) {
    switch (mode) {
    case 0:
    case 1:
        if (mode == 0) {
            mFlags &= ~0x4000;
        }
        mBox.i.x = 1.0f;
        mBox.i.y = 1.0f;
        mBox.f.x = -1.0f;
        mBox.f.y = -1.0f;
        break;
    case 2:
        mBox.i.x = 1.0f;
        mBox.i.y = 1.0f;
        mBox.f.x = -1.0f;
        mBox.f.y = -1.0f;
        if (mState == 0 || mState == 1) {
            field_0x250 = randInt_801CD664(0x15) + 10;
        } else {
            field_0x250 = randInt_801CD664(0x79) + 0x3C;
        }
        break;
    case 3:
        mBox.i.x = 1.0f;
        mBox.i.y = 1.0f;
        mBox.f.x = -1.0f;
        mBox.f.y = -1.0f;
        mAnim.startAnim_801D22DC(0, 0, false);
        spawnDust(this);
        startSound_801F0E34(0x50033, 0);
        break;
    case 4:
        {
            f32 vx = field_0x54.x;
            f32 vy = field_0x54.y;
            mBox.i.x = -8.0f * vx;
            mBox.i.y = -8.0f * vy;
            mBox.f.x = 8.0f * vx;
            mBox.f.y = 8.0f * vy;
        }
        field_0x250 = randInt_801CD664(0x3D) + 0x1E;
        mAnim.startAnimIfChanged_801D22A0(1, 2);
        startSound_801F0E34(0x50035, 0);
        break;
    case 5:
        {
            f32 vx = field_0x54.x;
            f32 vy = field_0x54.y;
            mBox.i.x = -8.0f * vx;
            mBox.i.y = -8.0f * vy;
            mBox.f.x = 8.0f * vx;
            mBox.f.y = 8.0f * vy;
        }
        mAnim.startAnim_801D22DC(2, 0, false);
        break;
    case 6:
        {
            f32 vx = field_0x54.x;
            f32 vy = field_0x54.y;
            mBox.i.x = -8.0f * vx;
            mBox.i.y = -8.0f * vy;
            mBox.f.x = 8.0f * vx;
            mBox.f.y = 8.0f * vy;
        }
        mAnim.startAnim_801D22DC(3, 0, false);
        break;
    }
    mStateTimer = 0;
    mState = mode;
    if (mState == 0) {
        field_0xb0 = 0;
    } else if (mBox.f.x - mBox.i.x > 0.0f && mBox.f.y - mBox.i.y > 0.0f) {
        if (mFlags & 0x2000) {
            field_0xb0 = 0x40004;
        } else {
            field_0xb0 = 0x11101;
        }
    } else if (mFlags & 0x2000) {
        field_0xb0 = 0;
    } else {
        field_0xb0 = 0x1000;
    }
}

void Antlion_804A6340::updateState_0x90(u8 mapHit) {
    if (mState >= 3 || mState < 0) {
        fn_801F2B20(0);
    }
    switch (mState) {
    case 0:
        break;
    case 1:
        if (mFlags & 0x4000) {
            fn_80213774(0);
        }
        break;
    case 2:
        if (mFlags & 0x4000) {
            fn_80213774(0);
        } else if (mStateTimer >= field_0x250) {
            fn_80213774(3);
        }
        break;
    case 3:
        if (mStateTimer > 1 && mAnim.isStopped_801D21F0()) {
            if (mFlags & 0x4000) {
                fn_80213774(6);
            } else {
                fn_80213774(4);
            }
        }
        break;
    case 4:
        if (mFlags & 0x4000) {
            fn_80213774(6);
        } else if (mStateTimer >= field_0x250) {
            if (mAnim.isLoopEnd_801D217C()) {
                startSound_801F0E34(0x50035, 0);
                fn_80213774(5);
            }
        }
        break;
    case 5:
        if (mFlags & 0x4000) {
            fn_80213774(6);
        } else if (mStateTimer > 1) {
            if (mAnim.mFrameCtrl.checkPass((f32)(mAnim.mLength - 2))) {
                if (fn_801CECF4('ARSH', 1.5f, 300.0f)) {
                    startSound_801F0E34(0x50031, 0);
                }
            }
            if (mAnim.isStopped_801D21F0()) {
                fn_80213774(6);
            }
        }
        break;
    case 6:
        if (mStateTimer > 1 && mAnim.isStopped_801D21F0()) {
            if (mFlags & 0x4000) {
                fn_80213774(0);
            } else {
                fn_80213774(2);
            }
        } else if (mStateTimer == 0x10) {
            spawnDust(this);
            startSound_801F0E34(0x50034, 0);
        }
        break;
    }
}

void Antlion_804A6340::updateAnim_0x94() {
    if (mState == 4 && mAnim.mAnim == 1 && mAnim.isLoopEnd_801D217C()) {
        startSound_801F0E34(0x50035, 0);
    }
    EnemyBase_804A4808::updateAnim_0x94();
    switch (mState) {
    case 3:
    case 6:
        switch (mAnim.mCel) {
        case 0:
            mBox.set(1.0f, 1.0f, -1.0f, -1.0f);
            break;
        default:
            mBox.set(-8.0f * field_0x54.x, -8.0f * field_0x54.y, 8.0f * field_0x54.x, 8.0f * field_0x54.y);
            break;
        }
        if (mState == 0) {
            field_0xb0 = 0;
        } else if (mBox.f.x - mBox.i.x > 0.0f && mBox.f.y - mBox.i.y > 0.0f) {
            if (mFlags & 0x2000) {
                field_0xb0 = 0x40004;
            } else {
                field_0xb0 = 0x11101;
            }
        } else if (mFlags & 0x2000) {
            field_0xb0 = 0;
        } else {
            field_0xb0 = 0x1000;
        }
        break;
    }
}

// FIXME(shotgun): 98.58 %, missing/extra; behaviour near.
void Antlion_804A6340::draw() {
    // The original materialises isZero()'s bool (mfcr; extrwi.) before testing it.
    if (field_0x54.isZero()) {
        return;
    }
    if (mState >= 3 || mState < 0) {
        s32 frame = mAnim.mCel + 0x13D;
        if (mFlags & 0x2000) {
            frame += 4;
        }
        SpriteParams_801F5AE0 params;
        Mtx mtx;
        mtx[0][3] = 0.0f;
        mtx[1][3] = 0.0f;
        mtx[2][3] = 0.0f;
        setScaleMtx(mtx, field_0x54);
        params.mMtx = mtx;
        if (mFlags & 0x2000) {
            if (mLayer_0x4 < 8) {
                void* res = gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SOB ', "enemy_gc_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&mPos, res, frame, &params, 1.0f, 1.0f);
            }
        } else {
            s32 flags = -1;
            if (mPos.z > 0.0f) {
                flags = 7;
            }
            drawSprite_801F06F0("enemy_gc_sob.bin", frame, &params, flags, 1.0f, 1.0f);
        }
    }
}

void Antlion_804A6340::vfunc_0x44() {
    if (field_0xd4 == 1 && mState != 0 && !(mFlags & 0x4000)) {
        fn_80213774(4);
    }
}

void Antlion_804A6340::die_0x24() {
    if ((s32)mSpawnParam_0x90 >= 0) {
        ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C((s32)mSpawnParam_0x90);
        if (actor != NULL) {
            static_cast<Quicksand_804A6270*>(actor)->fn_80210D90();
        }
    }
    ActorBase_804A5770::die_0x24();
}

void Antlion_804A6340::fn_80212F5C() {
    mPos.y -= 1.0f;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mFlags |= 0x2200;
    mLife = 1000;
    mLifeBackup = mLife;
    field_0x54.x = 1.4f;
    field_0x54.y = 1.4f;
    field_0x54.z = 1.4f;
    mBox2.i.x *= field_0x54.x;
    mBox2.f.x *= field_0x54.x;
    mBox2.i.y *= field_0x54.y;
    mBox2.f.y *= field_0x54.y;
}

void Antlion_804A6340::fn_80212F14() {
    if (mFlags & 0x4000) {
        fn_80213774(0);
    } else if (mState != 1) {
        fn_80213774(1);
    }
}

void Antlion_804A6340::fn_80212ECC() {
    if (mFlags & 0x4000) {
        fn_80213774(0);
    } else if (mState != 2) {
        fn_80213774(2);
    }
}

Antlion_804A6340::~Antlion_804A6340() {}
