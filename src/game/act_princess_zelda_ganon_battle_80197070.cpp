#include "game/GameAudio.h"
#include "game/ActorBase.h"
#include "game/GameState.h"
#include "game/GameGlobals.h"
#include "game/act/act_ganon.h"
#include "game/act/act_life_meter.h"
#include "game/act/tu_801F9484.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "game/StageFlag.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "game/tu_80379F84.h"
#include "game/save_data_803B8C74.h"
#include "game/ActorManager.h"
#include "game/Camera.h"
#include "game/Effect.h"
#include "game/EmitterDelete.h"
#include "game/Message.h"
#include "game/act/act_arrow.h"
#include "JSystem/JMath/JMath.h"
#include "std/math.h"
#include "game/act/act_phantom_ganon_8017C01C.h"
#include "game/act/act_phantom_ganon_2.h"
#include "game/act/act_sword_soldier.h"
#include "game/act/act_wizzrobe.h"


// .sbss flags of the ZLD2 actor (PrincessZeldaGanonBattle_804A2944).
u8 lbl_8053AB98;
s32 lbl_8053AB9C;
s32 lbl_8053ABA0;
s32 lbl_8053ABA4;
u8 lbl_8053ABA8;

// Tables of the ZLD2 actor, not written as source here (.rodata 0x80468428: two s32[6] sprite
// frame tables, then the sprite bank names; .data 0x804A2880 / 0x804A28C4 / 0x804A28D8 /
// 0x804A28FC: u16 angles, u8 colours and u16 emitter ids indexed by field_0x94).
static const s32 lbl_80468428[6] = {0x1D0, 0x1E2, 0x1D6, 0x1DC, 0x1E8, 0x1EE};
static const s32 lbl_80468440[6] = {0x17F, 0x1CD, 0x199, 0x1B3, 0x1E7, 0x201};
s32 lbl_804A2700[7] = {0, 1, 2, 3, 4, 5, 9};
s32 lbl_804A271C[7] = {5, 5, 0x3C, 5, 5, 5, 5};
s32 lbl_804A2738[3] = {6, 7, 8};
s32 lbl_804A2744[7] = {2, 3, 4, 5, 0x2A, 0x2B, 0};
s32 lbl_804A2760[7] = {0x1E, 5, 5, 5, 5, 0x3C, 0x14};
s32 lbl_804A277C[9] = {0, 1, 2, 3, 4, 5, 3, 4, 5};
s32 lbl_804A27A0[9] = {5, 5, 0x3C, 5, 5, 5, 5, 5, 5};
s32 lbl_804A27C4[3] = {0x2C, 0x2D, 0x2E};
s32 lbl_804A27D0[6] = {0, 1, 2, 3, 4, 5};
s32 lbl_804A27E8[6] = {8, 8, 0x28, 5, 5, 5};
s32 lbl_804A2800[32] = {9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28};
u16 lbl_804A2880[6] = {0x1800, 0x4000, 0x6800, 0x9800, 0xC000, 0xE800};
s32 lbl_804A288C[4] = {0, 2, 1, 3};
s32 lbl_804A289C[5] = {0x20, 0x21, 0x22, 0x23, 0x24};
s32 lbl_804A28B0[5] = {3, 5, 6, 7, 0x1E};
u8 lbl_804A28C4[6][3] = {
    {0x4B, 0xFF, 0x2D}, {0xFF, 0x41, 0x37}, {0x2D, 0x78, 0xFF},
    {0xDC, 0x1E, 0xDC}, {0xC8, 0xA0, 0x28}, {0x1E, 0xA0, 0xBE},
};
// Emitter ids, three per kind.
u16 lbl_804A28D8[18] = {
    0x2F1, 0x2F2, 0x2F3,
    0x2F7, 0x2F8, 0x2F9,
    0x2EB, 0x2EC, 0x2ED,
    0x2F4, 0x2F5, 0x2F6,
    0x2FA, 0x2FB, 0x2FC,
    0x2EE, 0x2EF, 0x2F0,
};
// Emitter ids, six per kind.
u16 lbl_804A28FC[36] = {
    0x301, 0x302, 0x2D5, 0x2D6, 0x2D7, 0x2E6,
    0x305, 0x306, 0x2DB, 0x2DC, 0x2DD, 0x2E8,
    0x2FD, 0x2FE, 0x2CF, 0x2D0, 0x2D1, 0x2E4,
    0x303, 0x304, 0x2D8, 0x2D9, 0x2DA, 0x2E7,
    0x307, 0x308, 0x2DE, 0x2DF, 0x2E0, 0x2E9,
    0x2FF, 0x300, 0x2D2, 0x2D3, 0x2D4, 0x2E5,
};
s32 lbl_8053A0E8[2] = {41, 33};
s32 lbl_8053A0F0[2] = {5, 20};

void setScreenFlag_8018E8DC(s32 idx, bool flag, u8 alpha);
void fn_80196D30(s32 a, s32 b);

void fn_8019CEE8(u8 v) {
    lbl_80529DEC.field_0x24d = v;
}

// Out-of-line copy of TVec3<f32>::set(const TVec3&).
void copyVec3_8019CECC(JGeometry::TVec3f* dst, const JGeometry::TVec3f* src) {
    dst->set(*src);
}

void Ganon_804A25F0::fn_8019CEC4(s32 value) {
    field_0x2f8 = value;
}

void Ganon_804A25F0::fn_8019CEBC(s32 value) {
    field_0x28c = value;
}

u32 ActorBase_804A5770::fn_8019CEB4() const {
    return field_0xb0;
}

void ActorBase_804A5770::fn_8019CEAC(s32 v) {
    field_0xb0 = v;
}

BOOL fn_8019CE40(s32 stage, s32 sub) {
    return isStageFlagSet(stage, sub);
}

// Same body as setStageFlag (StageFlag.h, inlined by result_screen_803A8DFC); not a wrapper call
// because that compiles the early returns differently (90.87 %).
void fn_8019CDE4(s32 stage, s32 sub) {
    if (stage < 0 || stage > 7) {
        return;
    }
    if (sub < 0 || sub > 3) {
        return;
    }
    lbl_8050EC80.getCurrentFile().mFlags |= 1 << (stage * 4 + sub);
}

void fn_8019CDC4(s32 v) {
    GameRoot_8049EF20* root = gGameRoot_8053AAF8;
    root->field_0x85 = 1;
    root->field_0x74 = 0;
    root->field_0x78 = 0;
    root->field_0x54 = v;
}

void fn_8019CD9C(s32 v) {
    gGameRoot_8053AAF8->fn_8013670C(v);
}

void PrincessZeldaGanonBattle_804A2944::init() {
    lbl_8053ABA8 = 0;
    mBox.i.x = -8.0f;
    mBox.i.y = -8.0f;
    mBox.f.x = 8.0f;
    mBox.f.y = 8.0f;
    mMapBox_0x80.i.x = -8.0f;
    mMapBox_0x80.i.y = -8.0f;
    mMapBox_0x80.f.x = 8.0f;
    mMapBox_0x80.f.y = 8.0f;
    field_0x244 = 0;
    field_0x248 = 0;
    field_0x24c = 0;
    field_0x250 = 0;
    mTimers[0] = 0;
    mTimers[1] = 0;
    mTimers[2] = 0;
    mTimers[3] = 0;
    for (int i = 0; i < 4; i++) {
        field_0x2a4[i].zero();
        field_0x2d4[i].zero();
    }
    field_0x25c = -1;
    field_0x264 = -1;
    field_0x274.z = 0.0f;
    field_0x274.y = 0.0f;
    field_0x274.x = 0.0f;
    mVel_0x3c.zero();
    field_0x94 = (mSpawnParam_0x90 >> 4) & 0xF;
    mSpawnParam_0x90 &= 3;
    field_0x26c = 0.0f;
    field_0x270 = 0.0f;
    field_0x268 = 0;
    for (int i = 0; i < 3; i++) {
        field_0x280[i].x = mPos.x;
        field_0x280[i].y = mPos.y;
        field_0x280[i].z = mPos.z;
    }
    for (int i = 0; i < 13; i++) {
        mEmitters[i] = NULL;
    }
    lbl_8053AB9C = 0;
    field_0xb0 = 0xA040004;
    field_0x254 = 0;
    field_0x258 = 5;
    switch (mSpawnParam_0x90) {
    case 0: {
        mDir_0x98 = 2;
        lbl_8053AB98 = 0;
        field_0x254 = 0x24;
        lbl_8053ABA0 = 0;
        lbl_8053ABA4 = 0;
        getGameView_802D6A9C()->fn_802D7440(false);
        gAudioMgr_8053AF80->stopBgm_80458F9C(60);
        field_0x260 = getActorManager_801F856C()->spawnActor_801F9484('LIMT', mLayer_0x4, &mPos, 0, -1, -1);
        s32 serial = field_0x260;
        if (serial >= 0) {
            ActorBase_804A5770* limit = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
            if (limit != NULL) {
                static_cast<LifeMeter_804B174C*>(limit)->fn_8019CEF8(mSerial, -28.0f, field_0x258);
            }
        }
        if (mEmitters[0] == NULL) {
            mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<const JGeometry::TVec3f*>(&field_0x280[0]), 0x1CA, 0, 0, NULL, NULL, true, 1.0f);
        }
        if (mEmitters[1] == NULL) {
            mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<const JGeometry::TVec3f*>(&field_0x280[0]), 0x1CB, 0, 0, NULL, NULL, true, 1.0f);
        }
        mPos.y += 148.0f;
        mPos.x = field_0x280[0].x;
        mState = 0;
        break;
    }
    case 1:
        field_0xb0 = 0xA000000;
        if (mEmitters[0] == NULL) {
            mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x533, 1, 5, NULL, NULL, true, 1.0f);
        }
        if (mEmitters[1] == NULL) {
            mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x534, 1, 5, NULL, NULL, true, 1.0f);
        }
        if (mEmitters[2] == NULL) {
            mEmitters[2] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x535, 1, 5, NULL, NULL, true, 1.0f);
        }
        mState = 0x46;
        break;
    case 2:
        field_0x270 = 255.0f;
        if (mEmitters[0] == NULL) {
            mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x32C, 0, 4, NULL, NULL, true, 1.0f);
            mEmitters[0]->setGlobalEnvColor(lbl_804A28C4[field_0x94][0], lbl_804A28C4[field_0x94][1],
                                            lbl_804A28C4[field_0x94][2]);
        }
        if (mEmitters[1] == NULL) {
            mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x184, 0, 4, NULL, NULL, true, 1.0f);
            mEmitters[1]->setGlobalEnvColor(lbl_804A28C4[field_0x94][0], lbl_804A28C4[field_0x94][1],
                                            lbl_804A28C4[field_0x94][2]);
        }
        mState = 0x4A;
        break;
    case 3:
        field_0x26c = mPos.z;
        mTimers[0] = 9;
        mState = 0x4F;
        break;
    }
}

PrincessZeldaGanonBattle_804A2944::~PrincessZeldaGanonBattle_804A2944() {
    for (s32 i = 0; i < 13; i++) {
        releaseEmitter_801EE434(mEmitters[i]);
    }
    // mSpawnParam_0x90 is u32, but the original tests it with a signed cmpwi.
    s32 param = mSpawnParam_0x90;
    if (param == 0) {
        getGameView_802D6A9C()->fn_802D7440(true);
        lbl_8053AB98 = 0;
        lbl_8053ABA8 = 0;
    }
}

void PrincessZeldaGanonBattle_804A2944::vfunc_0x44() {
    // mSpawnParam_0x90 is u32, but the original tests it with a signed cmpwi.
    if ((s32)mSpawnParam_0x90 == 1 && mState != 0x49) {
        if (getActorManager_801F856C()->findActorBySerial_801F666C(field_0x25c) != NULL) {
            s32 serial = field_0xa0;
            if (serial >= 0) {
                ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (actor != NULL && actor->mActorId == 'ARRW') {
                    mPos.set(actor->mPos);
                    if (static_cast<ArrowPlayer_804A05E0*>(actor)->field_0x26c >= 1) {
                        field_0x250 = -1;
                        return;
                    }
                    if (field_0x250 == 0) {
                        field_0x250 = lbl_8053A100;
                        field_0x250++;
                        for (int i = 0; i < 3; i++) {
                            deleteEmitter(&mEmitters[i]);
                        }
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0xB5, 1, 5, NULL, NULL, true, 1.0f);
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0xB6, 1, 5, NULL, NULL, true, 1.0f);
                        if (mEmitters[0] == NULL) {
                            mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x199, 1, 5, NULL, NULL, true, 1.0f);
                        }
                        if (mEmitters[1] == NULL) {
                            mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x19A, 1, 5, NULL, NULL, true, 1.0f);
                        }
                    }
                    mVel_0x3c.zero();
                    field_0x274.z = 0.0f;
                    field_0x274.y = 0.0f;
                    field_0x274.x = 0.0f;
                    for (int i = 0; i < 13; i++) {
                        setEmitterPos_8013CB44(mEmitters[i], &mPos, 1, 5, true);
                    }
                }
            }
        }
    }
}

void PrincessZeldaGanonBattle_804A2944::fn_8019C500(s32 keepY) {
    for (s32 i = 0; i < 4; i++) {
        if (isPlayerActive_8023F264(i)) {
            if (getField_0x4() == getPlayerLayer_8023DE58(i)) {
                JGeometry::TVec3f pos;
                pos.x = field_0x2a4[i].x;
                pos.y = field_0x2a4[i].y;
                pos.z = field_0x2a4[i].z;
                if (!keepY) {
                    pos.y = 32.0f + mPos.y;
                }
                fn_80230498(i, &pos, 0x3F, 0xFF, -0x80, -0x80, true);
            }
        }
    }
}

// Out-of-line copy of TVec2<f32>::set(x, y).
void fn_8019C4F4(JGeometry::TVec2f* v, f32 x, f32 y) {
    v->set(x, y);
}

// FIXME(shotgun): 99.90 %, missing/extra; behaviour near.
void PrincessZeldaGanonBattle_804A2944::fn_80198828() {
    JGeometry::TVec3f pos;
    u16 angle = 0;
    f32 dist;
    s32 dir;
    JGeometry::TVec2f center;
    updateHitReaction_801F3D94(1);
    if (mTimers[2] == 0 && (mState == 0x1F || mState == 0x21)) {
        if (checkActorHit_801F2DB4('NULL', 'NULL', NULL) && mLife != 10000) {
            zeroVec_801546BC(&field_0x274);
            zeroVec_801546BC(&mVel_0x3c);
            mState = 0x25;
        }
    }
    if (field_0x260 >= 0) {
        field_0x258 += lbl_8053AB9C / 4;
        lbl_8053AB9C = 0;
        if (field_0x258 > 5) {
            field_0x258 = 5;
        }
        ActorBase_804A5770* limit = findActorBySerial_8015445C(field_0x260);
        if (limit != NULL) {
            static_cast<LifeMeter_804B174C*>(limit)->fn_8019CEF8(getSerial_801545E8(), -28.0f, field_0x258);
        }
        if (mEmitters[0] != NULL) {
            copyVec3_8019CECC(&pos, &mPos);
            copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            startSound_801F0E34(0x30058, 0);
            copyVec3_8019CECC(&mPos, &pos);
        }
    }
    if (mState == 3 || mState == 0x6 || mState == 0x7 || mState == 0x8 || mState == 0x9 || mState == 0xA || mState == 0xB || mState == 0xC || mState == 0xD || mState == 0xE || mState == 0xF || mState == 0x10 || mState == 0x11 || mState == 0x12 || mState == 0x13) {
        copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        pos.y += 32.0f;
        fn_8017EB44(&pos);
        fn_8017EB1C(0.05f);
    }
    if (mState == 0x2E || mState == 0x2F || mState == 0x33 || mState == 0x34 || mState == 0x35 || mState == 0x36 || mState == 0x37 || mState == 0x38 || mState == 0x39 || mState == 0x3A || mState == 0x3B || mState == 0x3C || mState == 0x3D || mState == 0x3E || mState == 0x3F || mState == 0x40 || mState == 0x41 || mState == 0x42 || mState == 0x43 || mState == 0x44) {
        if (fn_8019CE40(7, 3)) {
            fn_8019CDC4(12);
            fn_8019CEE8(1);
        }
    }
    if (mState == 0x2E || mState == 0x2F || mState == 0x33 || mState == 0x34 || mState == 0x35 || mState == 0x36 || mState == 0x37 || mState == 0x38 || mState == 0x39 || mState == 0x3A || mState == 0x3B || mState == 0x3C || mState == 0x3D || mState == 0x3E || mState == 0x3F || mState == 0x40) {
        copyVec3_8019CECC(&pos, &mPos);
        copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        startSound_801F0E34(0x5000A, 0);
        copyVec3_8019CECC(&mPos, &pos);
    }

    switch (mState) {
    case 0:
        mTimers[0] = 3;
        if (!fn_8018A660()) {
            break;
        }
        spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x4A8, 0, 0, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x4A9, 0, 0, NULL, NULL, true, 1.0f);
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i)) {
                if (i == 0) {
                    copyVec3_8019CECC(&field_0x2a4[i], getPlayerPos_8023E724(i));
                    field_0x2a4[i].x = mPos.x - 24.0f;
                } else {
                    copyVec3_8019CECC(&field_0x2a4[i], &field_0x2a4[0]);
                    field_0x2a4[i].x += 16.0f * (f32)i;
                }
                copyVec3_8019CECC(&field_0x2d4[i], &field_0x2a4[i]);
                fn_80230498(i, &field_0x2a4[i], 0xC3, 0xFF, -0x80, -0x80, true);
            }
        }
        field_0x248 = 0;
        field_0x244 = 4;
        mTimers[0] = 0xB4;
        mState = 1;
        // fall through
    case 1:
        fn_8017EB44(&mPos);
        fn_8017EB1C(0.05f);
        if (mTimers[0] == 0) {
            field_0x244--;
            if (field_0x244 <= 0) {
                field_0x244 = 0;
                mTimers[0] = 50;
                field_0x254 = lbl_804A289C[field_0x244];
                mState = 2;
            } else {
                mTimers[0] = lbl_804A28B0[field_0x244];
                field_0x254 = lbl_804A289C[field_0x244];
            }
        }
        break;
    case 2:
        fn_8017EB44(&mPos);
        fn_8017EB1C(0.05f);
        if (mTimers[0] == 0) {
            mDir_0x98 = 0;
            mTimers[0] = 3;
            field_0x254 = (mDir_0x98 << 3) + field_0x244;
            mState = 3;
        }
        break;
    case 3:
        fn_8017EB44(&mPos);
        fn_8017EB1C(0.05f);
        if (mDir_0x98 == 3) {
            field_0x274.y = -1.0f;
        }
        if (mTimers[0] == 0) {
            mDir_0x98 = 3;
            field_0x254 = (mDir_0x98 << 3) + field_0x244;
            mTimers[0] = 3;
            field_0x244++;
            field_0x244 &= 7;
        }
        if (mPos.y > field_0x2a4[0].y - 48.0f) {
            break;
        }
        zeroVec_801546BC(&field_0x274);
        zeroVec_801546BC(&mVel_0x3c);
        field_0x244 = 0;
        field_0x254 = (mDir_0x98 << 3) + field_0x244;
        field_0x248++;
        if (field_0x248 >= 50) {
            field_0x248 = 0;
            copyVec3_8019CECC(&pos, &mPos);
            pos.y -= 16.0f;
            startSound_801F0E34(0x400B5, 0);
            spawnEmitter_8013CC50(mLayer_0x4, &pos, 0x33B, 0, 1, NULL, NULL, true, 1.0f);
            mState = 4;
        } else {
            break;
        }
        // fall through
    case 4:
        fn_8017EB44(&mPos);
        fn_8017EB1C(0.05f);
        field_0x248++;
        if (field_0x248 >= 50) {
            field_0x248 = 0;
            mState = 5;
        } else {
            break;
        }
        // fall through
    case 5: {
        field_0x248++;
        if (field_0x248 < 200) {
            copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            fn_8017EB44(&pos);
            fn_8017EB1C(0.05f);
            break;
        }
        field_0x248 = 200;
        copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        pos.y += 32.0f;
        fn_8017EB44(&pos);
        fn_8017EB1C(0.05f);
        field_0x274.y = -1.0f;
        if (mTimers[0] == 0) {
            field_0x254 = (mDir_0x98 << 3) + field_0x244;
            mTimers[0] = 3;
            field_0x244++;
            field_0x244 &= 7;
        }
        if (mPos.y > field_0x2a4[0].y - 112.0f) {
            break;
        }
        zeroVec_801546BC(&field_0x274);
        zeroVec_801546BC(&mVel_0x3c);
        mTimers[0] = 8;
        mDir_0x98 = 3;
        field_0x244 = 0;
        field_0x254 = (mDir_0x98 << 3) + field_0x244;
        zeroVec_801546BC(&pos);
        pos.y = -10.0f;
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2D8, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
            for (s32 i = 0; i < 4; i++) {
                if (isPlayerActive_8023F264(i)) {
                    fn_80230498(i, getPlayerPos_8023E724(i), 0x3F, 0xFF, -0x80, -0x80, true);
                }
            }
            mState = 6;
        }
        break;
    }
    case 6:
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            mDir_0x98 = 0;
            field_0x244 = 0;
            field_0x254 = (mDir_0x98 << 3) + field_0x244;
            mTimers[0] = 8;
            field_0x248 = 0;
            mState = 7;
        } else {
            break;
        }
        // fall through
    case 7:
        if (mTimers[0] == 0) {
            field_0x268 = 1;
            field_0x254 = lbl_804A2700[field_0x244];
            mTimers[0] = lbl_804A271C[field_0x244];
            field_0x244++;
            if (field_0x244 > 2) {
                mState = 8;
            }
        }
        break;
    case 8:
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2700[field_0x244];
            mTimers[0] = lbl_804A271C[field_0x244];
            if (field_0x244 == 3) {
                copyVec3_8019CECC(&pos, &mPos);
                pos.y -= 48.0f;
                field_0x264 = spawnActor_80154310('ZLD2', getLayer_8015461C(), &pos, 1, -1, -1);
            }
            mDir_0x98 = 0;
            field_0x244++;
            if (field_0x244 > 6) {
                field_0x244 = 0;
                mDir_0x98 = 3;
                mState = 9;
            }
        }
        break;
    case 9:
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2738[field_0x244];
            mTimers[0] = 5;
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 0;
            }
        }
        field_0x248++;
        if (field_0x248 >= 50) {
            field_0x248 = 0;
            mState = 10;
        } else {
            break;
        }
        // fall through
    case 10: {
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2738[field_0x244];
            mTimers[0] = 5;
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 0;
            }
        }
        zeroVec_801546BC(&pos);
        pos.y = -10.0f;
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2D9, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
            mState = 11;
        } else {
            break;
        }
        // fall through
    }
    case 11:
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2738[field_0x244];
            mTimers[0] = 5;
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 0;
            }
        }
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            field_0x248 = 0;
            field_0x24c = 0;
            mState = 12;
        } else {
            break;
        }
        // fall through
    case 12:
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2738[field_0x244];
            mTimers[0] = 5;
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 0;
            }
        }
        field_0x248++;
        if (field_0x248 >= 180) {
            zeroVec_801546BC(&pos);
            pos.y = -10.0f;
            fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
            if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2DA, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
                field_0x248 = 0;
                mState = 13;
            }
        }
        break;
    case 13:
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2738[field_0x244];
            mTimers[0] = 5;
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 0;
            }
        }
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            field_0x244 = 0;
            if (field_0x264 >= 0) {
                PrincessZeldaGanonBattle_804A2944* actor = static_cast<PrincessZeldaGanonBattle_804A2944*>(
                    findActorBySerial_8015445C(field_0x264));
                if (actor != NULL) {
                    actor->field_0x258 = 0;
                }
                field_0x264 = -1;
            }
            mState = 14;
        } else {
            break;
        }
        // fall through
    case 14:
        if (mTimers[0] == 0) {
            field_0x254 = lbl_8053A0E8[field_0x244];
            mTimers[0] = lbl_8053A0F0[field_0x244];
            field_0x244++;
            if (field_0x244 > 1) {
                field_0x244 = 1;
            }
        }
        field_0x248++;
        if (field_0x248 >= 100) {
            field_0x248 = 0;
            copyVec3_8019CECC(&pos, &mPos);
            pos.y -= 16.0f;
            spawnEmitter_8013CC50(mLayer_0x4, &pos, 0x33B, 0, 1, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x29A, 0, 0, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x29B, 0, 0, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x29C, 0, 0, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x29D, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[3] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x292, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[4] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x293, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[5] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x294, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[6] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x295, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[7] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x296, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[8] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x297, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[9] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x298, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[10] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x299, 0, 0, NULL, NULL, true, 1.0f);
            field_0x244 = 0;
            field_0x24c = 0x140;
            mDir_0x98 = 3;
            mState = 15;
        } else {
            break;
        }
        // fall through
    case 15:
        startSound_801F0E34(0x30057, 0);
        field_0x24c--;
        field_0x248++;
        if (field_0x248 >= 20) {
            field_0x244 = 0;
            field_0x268 = 0;
            field_0x254 = (mDir_0x98 << 3) + field_0x244;
            mTimers[0] = 20;
            mState = 16;
        }
        break;
    case 16:
        startSound_801F0E34(0x30057, 0);
        field_0x24c--;
        if (field_0x24c < 40) {
            mDir_0x98 = 2;
            field_0x244 = 0;
            startSound_801F0E34(0x400B6, 0);
            mState = 17;
            break;
        }
        if (field_0x244 <= 2 && mTimers[0] == 0) {
            if (mDir_0x98 == 3 || mDir_0x98 == 1) {
                mDir_0x98 = 0;
                field_0x244++;
            } else if (mDir_0x98 == 0) {
                mDir_0x98 = 1;
            }
            field_0x254 = mDir_0x98 << 3;
            mTimers[0] = 20;
        }
        break;
    case 17:
        startSound_801F0E34(0x30057, 0);
        field_0x24c--;
        if (mTimers[0] == 0) {
            field_0x268 = 1;
            field_0x254 = lbl_804A27D0[field_0x244];
            mTimers[0] = lbl_804A27E8[field_0x244];
            field_0x244++;
            if (field_0x244 >= 2) {
                field_0x244 = 0;
                mState = 0x12;
            }
        }
        break;
    case 0x12:
        startSound_801F0E34(0x30057, 0);
        field_0x24c--;
        if (field_0x24c <= 0) {
            field_0x24c = 0;
            field_0x26c = 400.0f;
            if (mPos.z > 200.0f) {
                mPos.z = field_0x26c;
                field_0x248 = 0;
                mState = 0x13;
            }
        }
        for (s32 i = 3; i < 13; i++) {
            setEmitterPos_8013CB44(mEmitters[i], &mPos, 0, 0, true);
        }
        break;
    case 0x13:
        field_0x248++;
        if (field_0x248 >= 10) {
            field_0x248 = 0;
            field_0x24c = 600;
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x1C1, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[11] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x1C2, 0, 0, NULL, NULL, true, 1.0f);
            mEmitters[12] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x1C3, 0, 0, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x1C4, 0, 0, NULL, NULL, true, 1.0f);
            copyVec3_8019CECC(&pos, &mPos);
            copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            startSound_801F0E34(0x400B8, 0);
            copyVec3_8019CECC(&mPos, &pos);
            mState = 0x14;
        } else {
            break;
        }
        // fall through
    case 0x14: {
        copyVec3_8019CECC(&pos, &mPos);
        copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        startSound_801F0E34(0x30059, 0);
        copyVec3_8019CECC(&mPos, &pos);
        copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        pos.y -= 40.0f;
        fn_8017EB44(&pos);
        fn_8017EB1C(0.05f);
        field_0x24c--;
        if (field_0x24c < 0) {
            field_0x248 = 0;
            field_0x24c = 0;
            fn_80119DD0()->startFade_80119998(100, 0, 0, 0, 0, 0, 0);
            if (mEmitters[11] != NULL) {
                getEmitterManager_8018A5F0()->forceDeleteEmitter(mEmitters[11]);
                mEmitters[11] = NULL;
            }
            if (mEmitters[12] != NULL) {
                getEmitterManager_8018A5F0()->forceDeleteEmitter(mEmitters[12]);
                mEmitters[12] = NULL;
            }
            field_0x25c = spawnActor_80154310('GNON', getLayer_8015461C(), static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0, -1, -1);
            if (field_0x25c >= 0) {
                ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
                if (ganon != NULL) {
                    static_cast<Ganon_804A25F0*>(ganon)->fn_8019CEC4(getSerial_801545E8());
                }
                if (mEmitters[0] != NULL) {
                    getEmitterManager_8018A5F0()->forceDeleteEmitter(mEmitters[0]);
                    mEmitters[0] = NULL;
                }
                if (mEmitters[1] != NULL) {
                    getEmitterManager_8018A5F0()->forceDeleteEmitter(mEmitters[1]);
                    mEmitters[1] = NULL;
                }
                mState = 0x15;
            }
        }
        break;
    }
    case 0x15: {
        if (field_0x25c >= 0) {
            ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
            if (ganon != NULL) {
                if (ganon->fn_8018A590() != 1) {
                    mTimers[0] = 1;
                } else {
                    findTargetPlayer_801EEC98(getSerial_801545E8(), NULL, &dir, NULL, NULL, 0, 0);
                    if (dir >= 0) {
                        mDir_0x98 = dir;
                    }
                }
            }
        }
        ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
        if (ganon != NULL && ganon->fn_8018A590() == 2) {
            field_0x26c = 0.0f;
            fn_8019C500(0);
            mState = 0x16;
        }
        break;
    }
    case 0x16:
        field_0x244 = 0;
        field_0x248 = 0;
        mTimers[0] = 0;
        mDir_0x98 = 2;
        if (mEmitters[9] != NULL) {
            getEmitterManager_8018A5F0()->forceDeleteEmitter(mEmitters[9]);
            mEmitters[9] = NULL;
        }
        if (mEmitters[10] != NULL) {
            getEmitterManager_8018A5F0()->forceDeleteEmitter(mEmitters[10]);
            mEmitters[10] = NULL;
        }
        mEmitters[9] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2A4, 0, 0, NULL, NULL, true, 1.0f);
        mEmitters[10] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2A5, 0, 0, NULL, NULL, true, 1.0f);
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i) && getLayer_8015461C() == getPlayerLayer_8023DE58(i)) {
                copyVec3_8019CECC(&field_0x2d4[i], getPlayerPos_8023E724(i));
                if (isPlayerDead_80236B50(i)) {
                    fn_8023764C(i, 1);
                }
            }
        }
        field_0x268 = 1;
        mState = 0x17;
        // fall through
    case 0x17: {
        copyVec3_8019CECC(&pos, &mPos);
        pos.y -= pos.z;
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        for (s32 i = 3; i < 13; i++) {
            setEmitterPos_8013CB44(mEmitters[i], &mPos, 0, 0, true);
        }
        if (mPos.z < 1.0f) {
            field_0x248 = 0xFF;
            mPos.z = 0.0f;
            mState = 0x30;
        } else {
            startSound_801F0E34(0x50003, 0);
        }
        break;
    }
    case 0x30: {
        copyVec3_8019CECC(&pos, &mPos);
        pos.y -= pos.z;
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        for (s32 i = 3; i < 13; i++) {
            setEmitterPos_8013CB44(mEmitters[i], &mPos, 0, 0, true);
        }
        field_0x248 -= 4;
        if (field_0x248 <= 0) {
            field_0x248 = 0;
            mState = 0x31;
        } else {
            if (mEmitters[9] != NULL) {
                fn_8018A5C8(mEmitters[9], (u8)field_0x248);
            }
            if (mEmitters[10] != NULL) {
                fn_8018A5C8(mEmitters[10], (u8)field_0x248);
            }
        }
        break;
    }
    case 0x31: {
        copyVec3_8019CECC(&pos, &mPos);
        pos.y -= pos.z;
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2744[field_0x244];
            mTimers[0] = lbl_804A2760[field_0x244];
            if (field_0x244 == 1) {
                for (s32 i = 0; i < 13; i++) {
                    if (mEmitters[i] != NULL) {
                        getEmitterManager_8018A5F0()->forceDeleteEmitter(mEmitters[i]);
                        mEmitters[i] = NULL;
                    }
                }
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x29E, 0, 0, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x29F, 0, 0, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2A0, 0, 0, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2A1, 0, 0, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2A2, 0, 0, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2A3, 0, 0, NULL, NULL, true, 1.0f);
                startSound_801F0E34(0x50068, 0);
            }
            field_0x244++;
            if (field_0x244 > 6) {
                field_0x244 = 0;
                mState = 0x32;
            }
        }
        break;
    }
    case 0x32: {
        copyVec3_8019CECC(&pos, &mPos);
        pos.y -= pos.z;
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        if (mTimers[0] == 0) {
            zeroVec_801546BC(&pos);
            pos.y = -10.0f;
            fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
            if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2DB, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
                field_0x248 = 0;
                mState = 0x18;
            }
        }
        break;
    }
    case 0x18: {
        copyVec3_8019CECC(&pos, &mPos);
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            field_0x244 = 0;
            field_0x248 = 0;
            mTimers[0] = 0;
            mState = 0x19;
        }
        break;
    }
    case 0x19: {
        copyVec3_8019CECC(&pos, &mPos);
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A277C[field_0x244];
            mTimers[0] = lbl_804A27A0[field_0x244];
            field_0x244++;
            if (field_0x244 > 8) {
                field_0x244 = 0;
                field_0x248 = 1;
            }
        }
        if (field_0x244 == 3 && mTimers[0] == 40 && field_0x264 < 0) {
            copyVec3_8019CECC(&pos, &mPos);
            pos.y -= 48.0f;
            field_0x264 = spawnActor_80154310('ZLD2', getLayer_8015461C(), &pos, 1, -1, -1);
        }
        if (field_0x248 != 0) {
            if (mTimers[0] == 0) {
                field_0x254 = lbl_804A27C4[field_0x244];
                mTimers[0] = 5;
                field_0x244++;
                if (field_0x244 > 2) {
                    field_0x244 = 0;
                }
            }
            zeroVec_801546BC(&pos);
            pos.y = -10.0f;
            fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
            if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2DC, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
                field_0x248 = 0;
                mState = 0x1A;
            }
        }
        break;
    }
    case 0x1A: {
        copyVec3_8019CECC(&pos, &mPos);
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A27C4[field_0x244];
            mTimers[0] = 5;
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 0;
            }
        }
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
            if (ganon != NULL) {
                static_cast<Ganon_804A25F0*>(ganon)->fn_8019CEBC(0xB);
            }
            mState = 0x1B;
        }
        break;
    }
    case 0x1B: {
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A27C4[field_0x244];
            mTimers[0] = 5;
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 0;
            }
        }
        ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
        if (ganon != NULL) {
            if (ganon->fn_8018A590() == 4) {
                copyVec3_8019CECC(&pos, &mPos);
                fn_8017EC70(&pos, 1.0f);
                fn_8017EB1C(0.05f);
            }
            ganon->getPos_801544DC();
            ganon->getPos_801544DC();
            if (ganon->fn_8018A590() == 3) {
                copyVec3_8019CECC(static_cast<JGeometry::TVec3f*>(&field_0x280[1]), &mPos);
                setBox_80154590(&mMapBox_0x80, -16.0f, -16.0f, 16.0f, 16.0f);
                mState = 0x1C;
            }
        }
        break;
    }
    case 0x1C:
        field_0x244 = 0;
        field_0x248 = 0;
        field_0x24c = 0;
        field_0x250 = 0;
        mTimers[0] = 0;
        mTimers[1] = 0;
        mTimers[2] = 0;
        mTimers[3] = 0;
        // The original stores these two again after the reset.
        mTimers[0] = 0;
        field_0x244 = 0;
        mDir_0x98 = 2;
        field_0x274.y = 1.0f;
        mState = 0x1D;
        // fall through
    case 0x1D:
        if (field_0x264 >= 0) {
            PrincessZeldaGanonBattle_804A2944* actor = static_cast<PrincessZeldaGanonBattle_804A2944*>(
                findActorBySerial_8015445C(field_0x264));
            if (actor != NULL) {
                copyVec3_8019CECC(&pos, &mPos);
                pos.y -= 40.0f;
                actor->field_0x25c = field_0x25c;
                actor->fn_80182660(pos);
            }
        }
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2800[(mDir_0x98 << 3) + field_0x244];
            mTimers[0] = 3;
            field_0x244++;
            field_0x244 &= 7;
        }
        if (fn_801545C0(NULL, false)) {
            zeroVec_801546BC(&field_0x274);
            zeroVec_801546BC(&mVel_0x3c);
            mState = 0x1E;
        }
        break;
    case 0x1E: {
        copyVec3_8019CECC(static_cast<JGeometry::TVec3f*>(&field_0x280[2]), static_cast<JGeometry::TVec3f*>(&field_0x280[1]));
        field_0x280[2].x += 128.0f - 256.0f * randFloat_80154744();
        field_0x280[2].y += 96.0f + 16.0f * randFloat_80154744();
        f32 dx = field_0x280[2].x - mPos.x;
        f32 dy = field_0x280[2].y - mPos.y;
        field_0x274.x = 0.7f * sinShort_801544FC(atan2Short_8015465C(dx, dy));
        field_0x274.y = 0.7f * cosShort_801544E4(atan2Short_8015465C(dx, dy));
        mDir_0x98 = angleToDir_801F681C(atan2Short_8015465C(dx, dy));
        field_0x248 = 0;
        field_0x24c = 0;
        mTimers[1] = 0;
        if (field_0x264 < 0) {
            copyVec3_8019CECC(&pos, &mPos);
            pos.y -= 48.0f;
            field_0x264 = spawnActor_80154310('ZLD2', getLayer_8015461C(), &pos, 1, -1, -1);
        }
        field_0x268 = 1;
        mState = 0x1F;
        // fall through
    }
    case 0x1F: {
        if (mTimers[0] == 0) {
            field_0x254 = lbl_804A2800[(mDir_0x98 << 3) + field_0x244];
            mTimers[0] = 3;
            field_0x244++;
            field_0x244 &= 7;
        }
        if (field_0x264 >= 0) {
            PrincessZeldaGanonBattle_804A2944* actor = static_cast<PrincessZeldaGanonBattle_804A2944*>(
                findActorBySerial_8015445C(field_0x264));
            if (actor != NULL) {
                copyVec3_8019CECC(&pos, &mPos);
                pos.y -= 40.0f;
                actor->field_0x25c = field_0x25c;
                actor->fn_80182660(pos);
            }
        }
        ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
        if (ganon != NULL && ganon->fn_8019CEB4() == 0xE && field_0x264 >= 0) {
            mState = 0x22;
            break;
        }
        if (fn_801545C0(NULL, false)) {
            zeroVec_801546BC(&field_0x274);
            zeroVec_801546BC(&mVel_0x3c);
            mState = 0x20;
            break;
        }
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i) && getLayer_8015461C() == getPlayerLayer_8023DE58(i)) {
                f32 dx = getPlayerPos_8023E724(i)->x - mPos.x;
                f32 dy = getPlayerPos_8023E724(i)->y - mPos.y;
                if (sqrtf_80154378(dx * dx + dy * dy) < 24.0f) {
                    angle = atan2Short_8015465C(dx, dy) + 0x8000;
                    dir = angleToDir_801F681C(atan2Short_8015465C(dx, dy));
                    field_0x274.x = 1.2f * sinShort_801544FC(angle);
                    field_0x274.y = 1.2f * cosShort_801544E4(angle);
                    mTimers[1] = 20;
                    mDir_0x98 = dir ^ 1;
                    return;
                }
            }
        }
        if (field_0x280[1].y + 96.0f > mPos.y || mTimers[1] == 1) {
            s16 ang = (s32)(8192.0f - 16384.0f * randFloat_80154744());
            mTimers[1] = 10;
            field_0x274.x = 0.7f * sinShort_801544FC(ang);
            field_0x274.y = 0.7f * cosShort_801544E4(ang);
            mDir_0x98 = angleToDir_801F681C(ang);
        }
        break;
    }
    case 0x20:
        mDir_0x98 = 3;
        field_0x254 = lbl_804A2800[(mDir_0x98 << 3)];
        mState = 0x21;
        // fall through
    case 0x21: {
        ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
        if (ganon != NULL && ganon->fn_8019CEB4() == 0xE && field_0x264 >= 0) {
            mState = 0x22;
            break;
        }
        findTargetPlayer_801EEC98(getSerial_801545E8(), &angle, &dir, &dist, NULL, 0, 0);
        if (dir >= 0 && dist > 32.0f) {
            mDir_0x98 = dir;
            field_0x254 = lbl_804A2800[(mDir_0x98 << 3)];
            mState = 0x1E;
        }
        break;
    }
    case 0x22: {
        copyVec3_8019CECC(&pos, &mPos);
        pos.y -= 16.0f;
        spawnEmitter_8013CC50(mLayer_0x4, &pos, 0x33B, 0, 1, NULL, NULL, true, 1.0f);
        zeroVec_801546BC(&field_0x274);
        zeroVec_801546BC(&mVel_0x3c);
        field_0x268 = 0;
        mState = 0x23;
        // fall through
    }
    case 0x23: {
        ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
        if (ganon == NULL) {
            break;
        }
        mDir_0x98 = 3;
        field_0x254 = mDir_0x98 << 3;
        if (field_0x264 >= 0) {
            PrincessZeldaGanonBattle_804A2944* zld = static_cast<PrincessZeldaGanonBattle_804A2944*>(
                findActorBySerial_8015445C(field_0x264));
            if (zld != NULL) {
                JGeometry::TVec3f vel;
                zeroVec_801546BC(&vel);
                f32 dx = ganon->getPos_801544DC()->x - zld->getPos_801544DC()->x;
                f32 dy = ganon->getPos_801544DC()->y - (zld->getPos_801544DC()->y - zld->getPos_801544DC()->z);
                vel.x = 2.0f * sinShort_801544FC(atan2Short_8015465C(dx, dy));
                vel.y = 2.0f * cosShort_801544E4(atan2Short_8015465C(dx, dy));
                zld->setVel_8017EAF8(vel);
                copyVec3_8019CECC(&zld->field_0x274, &vel);
                zld->fn_8019CEAC(0x11);
            }
        }
        mTimers[0] = 20;
        mState = 0x24;
        break;
    }
    case 0x24: {
        if (mTimers[0] == 0) {
            mDir_0x98 = 3;
            field_0x254 = mDir_0x98 << 3;
        }
        ActorBase_804A5770* ganon = findActorBySerial_8015445C(field_0x25c);
        if (ganon != NULL) {
            if (ganon->fn_8018A590() == 6) {
                mState = 0x2E;
                break;
            }
            if (ganon->fn_8018A590() == 5) {
                break;
            }
        } else {
            mState = 0x2E;
            break;
        }
        if (field_0x264 >= 0) {
            if (findActorBySerial_8015445C(field_0x264) == NULL) {
                field_0x264 = -1;
                mState = 0x1E;
            }
        }
        break;
    }
    case 0x25:
        field_0x268 = 0;
        zeroVec_801546BC(&field_0x274);
        zeroVec_801546BC(&mVel_0x3c);
        startSound_801F0E34(0x400B6, 0);
        mVel_0x3c.z = 10.0f;
        mState = 0x26;
        break;
    case 0x26:
        if (field_0x264 >= 0) {
            PrincessZeldaGanonBattle_804A2944* zld = static_cast<PrincessZeldaGanonBattle_804A2944*>(
                findActorBySerial_8015445C(field_0x264));
            if (zld != NULL) {
                zld->field_0x258 = 0;
            }
            field_0x264 = -1;
        }
        if (mPos.z > 0.0f) {
            mVel_0x3c.z -= 1.0f;
        } else {
            mPos.z = 0.0f;
            mVel_0x3c.z = 0.0f;
            field_0x258--;
            if (field_0x258 > 0) {
                mTimers[2] = 300;
                mState = 0x1E;
            } else {
                mState = 0x27;
            }
        }
        break;
    case 0x27:
        field_0x244 = 0;
        field_0x248 = 0;
        field_0x24c = 0;
        field_0x250 = 0;
        mTimers[0] = 0;
        mTimers[1] = 0;
        mTimers[2] = 0;
        mTimers[3] = 0;
        startSound_801F0E34(0x400B7, 0);
        for (s32 i = 0; i < 4; i++) {
            if (mDir_0x98 == lbl_804A288C[i]) {
                field_0x244 = i;
                mTimers[0] = 8;
                mState = 0x28;
                break;
            }
        }
        break;
    case 0x28:
        if (mTimers[0] == 0) {
            field_0x244++;
            field_0x244 &= 3;
            mTimers[0] = 8;
            mDir_0x98 = lbl_804A288C[field_0x244];
            field_0x248++;
            if (field_0x248 >= 12 && mDir_0x98 == 0) {
                mState = 0x29;
                break;
            }
        }
        field_0x254 = mDir_0x98 << 3;
        break;
    case 0x29:
        field_0x244 = 0;
        mTimers[0] = lbl_804A28B0[field_0x244];
        field_0x254 = lbl_804A289C[field_0x244];
        mState = 0x2A;
        // fall through
    case 0x2A:
        if (mTimers[0] == 0) {
            field_0x244++;
            if (field_0x244 > 4) {
                field_0x244 = 0;
                lbl_8053ABA8 = 1;
                mState = 0x2B;
            } else {
                mTimers[0] = lbl_804A28B0[field_0x244];
                field_0x254 = lbl_804A289C[field_0x244];
            }
        }
        break;
    case 0x2B:
        if (lbl_8053AB98 == 1) {
            lbl_8053ABA8 = 0;
            lbl_8053AB98 = 0;
            mState = 0x2C;
        }
        break;
    case 0x2C:
        field_0x244 = 4;
        mTimers[0] = lbl_804A28B0[field_0x244];
        field_0x254 = lbl_804A289C[field_0x244];
        mState = 0x2D;
        // fall through
    case 0x2D:
        if (mTimers[0] == 0) {
            field_0x258++;
            if (field_0x258 > 5) {
                field_0x258 = 5;
            }
            field_0x244--;
            if (field_0x244 < 0) {
                field_0x258 = 5;
                mState = 0x1E;
            } else {
                mTimers[0] = lbl_804A28B0[field_0x244];
                field_0x254 = lbl_804A289C[field_0x244];
            }
        }
        break;
    case 0x2E:
        field_0x258 = 5;
        field_0x268 = 0;
        copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        mPos.y += 130.0f;
        mDir_0x98 = 2;
        field_0x280[0].y -= 32.0f;
        if (mEmitters[0] == NULL) {
            mEmitters[0] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x40D, 0, 6, NULL, NULL, true, 1.0f);
        }
        if (mEmitters[1] == NULL) {
            mEmitters[1] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x40E, 0, 6, NULL, NULL, true, 1.0f);
        }
        field_0x254 = (mDir_0x98 << 3) + field_0x244;
        fn_8019C500(1);
        field_0x244 = 0;
        field_0x248 = 0;
        field_0x24c = 0;
        field_0x250 = 0;
        mTimers[0] = 0;
        mTimers[1] = 0;
        mTimers[2] = 0;
        mTimers[3] = 0;
        mTimers[0] = 70;
        mTimers[1] = 70;
        mState = 0x2F;
        // fall through
    case 0x2F:
        if (field_0x268 == 0) {
            fn_8017EC70(&mPos, 1.0f);
            fn_8017EB1C(0.05f);
        }
        if (mTimers[0] == 0) {
            field_0x268 = 1;
            field_0x254 = lbl_804A27D0[field_0x244];
            mTimers[0] = lbl_804A27E8[field_0x244];
            field_0x244++;
            if (field_0x244 > 2) {
                field_0x244 = 2;
            }
        }
        if (field_0x268 == 1 && mTimers[1] == 0) {
            copyVec3_8019CECC(&pos, &field_0x2a4[0]);
            pos.y -= 16.0f;
            s32 idx = field_0x248 & 3;
            if (field_0x2a4[idx].x || field_0x2a4[idx].y) {
                copyVec3_8019CECC(&pos, &field_0x2a4[idx]);
            }
            s32 serial = spawnActor_80154310('ZLD2', getLayer_8015461C(), &pos,
                                                                         (field_0x248 << 4) | 2, -1, -1);
            if (serial >= 0) {
                PrincessZeldaGanonBattle_804A2944* zld = static_cast<PrincessZeldaGanonBattle_804A2944*>(
                    findActorBySerial_8015445C(serial));
                if (zld != NULL) {
                    copyVec3_8019CECC(static_cast<JGeometry::TVec3f*>(&zld->field_0x280[0]), static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
                }
                field_0x248++;
                mTimers[1] = 50;
                if (field_0x248 > 5) {
                    mState = 0x33;
                }
            }
        }
        break;
    case 0x33:
        if (lbl_8053ABA0 >= 6) {
            field_0x248 = 0;
            mTimers[1] = 0;
            mTimers[0] = 50;
            mState = 0x34;
        }
        break;
    case 0x34:
        if (mTimers[0] == 0) {
            field_0x268 = 0;
            mTimers[0] = 15;
            if (mDir_0x98 == 2) {
                mDir_0x98 = 0;
            } else if (mDir_0x98 == 0) {
                mDir_0x98 = 3;
                mTimers[0] = 50;
                mState = 0x35;
            }
            field_0x254 = mDir_0x98 << 3;
        }
        break;
    case 0x35:
        if (mTimers[0] == 0) {
            field_0x268 = 1;
            field_0x254 = lbl_804A2800[(mDir_0x98 << 3)];
            lbl_8053ABA0 = 0;
            lbl_8053ABA4 = 1;
            field_0x248 = 0;
            mState = 0x36;
        }
        break;
    case 0x36:
        if (lbl_8053ABA0 >= 6) {
            field_0x248++;
            if (field_0x248 > 60) {
                lbl_8053ABA0 = 0;
                field_0x248 = 0;
                lbl_8053ABA4 = 2;
                copyVec3_8019CECC(&pos, &mPos);
                copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
                startSound_801F0E34(0x5000C, 0);
                copyVec3_8019CECC(&mPos, &pos);
                mTimers[0] = 0;
                mState = 0x37;
            }
        }
        break;
    case 0x37:
        if (lbl_8053ABA4 == 3 && mTimers[0] == 0) {
            field_0x268 = 0;
            if (mDir_0x98 == 3) {
                mDir_0x98 = 0;
            } else if (mDir_0x98 == 0) {
                mDir_0x98 = 2;
            } else if (mDir_0x98 == 2) {
                mState = 0x38;
                break;
            }
            mTimers[0] = 8;
            field_0x254 = mDir_0x98 << 3;
        }
        break;
    case 0x38: {
        fn_8017EC70(&mPos, 1.0f);
        fn_8017EB1C(0.05f);
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        zeroVec_801546BC(&pos);
        pos.y = -10.0f;
        if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2DE, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
            mState = 0x39;
        } else {
            break;
        }
    }
        // fall through
    case 0x39:
        fn_8017EC70(&mPos, 1.0f);
        fn_8017EB1C(0.05f);
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            field_0x244 = 0;
            mTimers[0] = 20;
            mState = 0x3A;
        } else {
            break;
        }
        // fall through
    case 0x3A:
        if (mTimers[0] == 0) {
            field_0x268 = 0;
            if (mDir_0x98 == 2) {
                mDir_0x98 = 0;
                mTimers[0] = 8;
            } else if (mDir_0x98 == 0) {
                mTimers[0] = 3;
                field_0x244++;
                field_0x244 &= 7;
                field_0x274.x = 0.7f;
                if (field_0x280[0].x + 32.0f < mPos.x) {
                    zeroVec_801546BC(&field_0x274);
                    zeroVec_801546BC(&mVel_0x3c);
                    field_0x244 = 0;
                    mDir_0x98 = 2;
                    mTimers[1] = 30;
                    for (s32 i = 0; i < 4; i++) {
                        copyVec3_8019CECC(&field_0x2d4[i], &field_0x2a4[i]);
                    }
                    mState = 0x3B;
                }
            }
            field_0x254 = (mDir_0x98 << 3) + field_0x244;
        }
        break;
    case 0x3B: {
        copyVec3_8019CECC(&pos, &field_0x2a4[0]);
        pos.x = field_0x280[0].x - 5.0f;
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i) && getLayer_8015461C() == getPlayerLayer_8023DE58(i)) {
                addCalc2_801F71A4(&field_0x2d4[i].x, pos.x, 0.3f, 1.0f);
                addCalc2_801F71A4(&field_0x2d4[i].y, pos.y, 0.3f, 1.0f);
                fn_80230498(i, &field_0x2d4[i], 0x3F, 0xFF, -0x80, -0x80, true);
            }
        }
        if (mTimers[1] == 0) {
            for (s32 i = 1; i < 4; i++) {
                if (isPlayerActive_8023F264(i) && getLayer_8015461C() == getPlayerLayer_8023DE58(i)) {
                    fn_80230498(i, getPlayerPos_8023E724(i), 0x122, 0xFF, -0x80, -0x80, true);
                }
            }
            copyVec3_8019CECC(&field_0x2d4[0], getPlayerPos_8023E724(0));
            field_0x280[2].y = field_0x2d4[0].y - 32.0f;
            mState = 0x3C;
        }
        break;
    }
    case 0x3C: {
        copyVec3_8019CECC(&pos, &mPos);
        addCalc2_801F71A4(&field_0x2d4[0].y, field_0x280[2].y, 0.3f, 1.0f);
        setPlayerFacing_80230BF4(0, 3);
        fn_802303FC(0, &field_0x2d4[0], 0xFF);
        if (fabsf_8015436C(field_0x280[2].y - field_0x2d4[0].y) > 1.0f) {
            break;
        }
        mTimers[1] = 8;
        field_0x248 = 0;
        mState = 0x3D;
        break;
    }
    case 0x3D:
        if (field_0x248 == 0) {
            fn_80230498(0, getPlayerPos_8023E724(0), 0x3F, 0xFF, -0x80, -0x80, true);
        } else if (field_0x248 == 1) {
            fn_80230498(0, getPlayerPos_8023E724(0), 0x3C, 0xFF, -0x80, -0x80, true);
        } else {
            fn_80230498(0, getPlayerPos_8023E724(0), 0x3E, 0xFF, -0x80, -0x80, true);
        }
        if (mTimers[1] == 0) {
            mTimers[1] = 8;
            field_0x248++;
            if (field_0x248 == 2) {
                mTimers[1] = 20;
            }
            if (field_0x248 >= 3) {
                mTimers[1] = 0;
                field_0x248 = 0;
                fn_80230FD0(0, 0x2000E);
                copyVec3_8019CECC(&mPos, &pos);
                mState = 0x3E;
            }
        }
        break;
    case 0x3E:
        if (mTimers[1] == 0) {
            fn_80230498(0, getPlayerPos_8023E724(0), field_0x248 + 0x31A, 0xFF, -0x80, -0x80, true);
            if (field_0x248 == 0) {
                mTimers[1] = 8;
            } else if (field_0x248 == 1) {
                mTimers[1] = 3;
            } else if (field_0x248 == 2) {
                mTimers[1] = 30;
            }
            field_0x248++;
            if (field_0x248 >= 3) {
                mState = 0x3F;
            }
        }
        break;
    case 0x3F:
        if (mTimers[1] == 0) {
            fn_8017EC70(static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 1.0f);
            fn_8017EB1C(0.05f);
            fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
            zeroVec_801546BC(&pos);
            pos.y = -10.0f;
            if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2DF, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
                mState = 0x40;
            }
        }
        break;
    case 0x40:
        fn_8017EC70(static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 1.0f);
        fn_8017EB1C(0.05f);
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            if (mEmitters[1] != NULL) {
                invalidateEmitter_8017EAB4(mEmitters[1]);
                mEmitters[1] = NULL;
            }
            copyVec3_8019CECC(&pos, &mPos);
            copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            startSound_801F0E34(0x50061, 0);
            copyVec3_8019CECC(&mPos, &pos);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3F4, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3F5, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3F6, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3F7, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3F8, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3F9, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3FA, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x3FB, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, getPlayerPos_8023E724(0), 0, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, getPlayerPos_8023E724(0), 1, 0, 6, NULL, NULL, true, 1.0f);
            mEmitters[2] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x12, 0, 6, NULL, NULL, true, 1.0f);
            mEmitters[3] = spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x13, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x40F, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x410, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x411, 0, 6, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, static_cast<JGeometry::TVec3f*>(&field_0x280[0]), 0x412, 0, 6, NULL, NULL, true, 1.0f);
            field_0x248 = 0;
            mState = 0x41;
        }
        break;
    case 0x41:
        field_0x248++;
        if (field_0x248 < 600) {
            copyVec3_8019CECC(&pos, &mPos);
            copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            startSound_801F0E34(0x5000A, 0);
            copyVec3_8019CECC(&mPos, &pos);
        }
        if (field_0x248 == 600) {
            if (mEmitters[0] != NULL) {
                invalidateEmitter_8017EAB4(mEmitters[0]);
                mEmitters[0] = NULL;
            }
            copyVec3_8019CECC(&pos, &mPos);
            copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            startSound_801F0E34(0x5000E, 0);
            copyVec3_8019CECC(&mPos, &pos);
        }
        if (field_0x248 == 670) {
            fn_80196D30(0x14A, 0);
        }
        if (field_0x248 == 990) {
            lbl_8053ABA4 = 4;
            startSound_801F0E34(0x5000F, 0);
            setScreenFlag_8018E8DC(1, true, 0xFF);
        }
        if (field_0x248 == 1000) {
            copyVec3_8019CECC(&pos, &mPos);
            copyVec3_8019CECC(&mPos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            startSound_801F0E34(0x50060, 0);
            copyVec3_8019CECC(&mPos, &pos);
        }
        if (field_0x248 >= 1440) {
            fn_80119DD0()->startFade_80119998(100, 0, 2, 0, 0, 100, 0);
            fn_80230498(0, getPlayerPos_8023E724(0), 0x3F, 0xFF, -0x80, -0x80, true);
            mTimers[1] = 200;
            field_0x248 = 0;
            mState = 0x42;
        }
        break;
    case 0x42:
        if (mTimers[1] == 50) {
            lbl_8053ABA4 = 5;
            copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
            pos.y += 16.0f;
            copyVec3_8019CECC(&mPos, &pos);
            fn_8019C500(0);
        }
        if (mTimers[1] != 0) {
            if (mTimers[1] < 50) {
                copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
                pos.y += 16.0f;
                copyVec3_8019CECC(&mPos, &pos);
                fn_8017EC70(&pos, 1.0f);
                fn_8017EB1C(0.05f);
            }
            break;
        }
        mState = 0x43;
        // fall through
    case 0x43: {
        copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        pos.y += 16.0f;
        copyVec3_8019CECC(&mPos, &pos);
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        zeroVec_801546BC(&pos);
        pos.y = -10.0f;
        if (openMessage_8038AD24(getRepresentativePlayer_8022EA0C(0), 0x2E0, getSerial_801545E8(), getLayer_8015461C(), pos, 0x4102)) {
            mState = 0x44;
        }
        break;
    }
    case 0x44: {
        copyVec3_8019CECC(&pos, static_cast<JGeometry::TVec3f*>(&field_0x280[0]));
        pos.y += 16.0f;
        copyVec3_8019CECC(&mPos, &pos);
        fn_8017EC70(&pos, 1.0f);
        fn_8017EB1C(0.05f);
        fn_8019C500(0);
        fn_8022FE80(getRepresentativePlayer_8022EA0C(0), getLayer_8015461C(), getSerial_801545E8(), false, false);
        if (fn_80388CAC(getRepresentativePlayer_8022EA0C(0), getSerial_801545E8())) {
            fn_8019CDE4(7, 3);
            fn_8019CD9C(12);
            fn_8019CEE8(1);
            mState = 0x45;
        }
        break;
    }
    case 0x45:
        break;
    }

    if (mState == 0x1F || mState == 0x21 || mState == 0x23 || mState == 0x24 || mState == 0x26 || mState == 0x2D) {
        JGeometry::TBox2f box(mBox);
        JGeometry::TVec2f offset;
        fn_8019C4F4(&offset, mPos.x, mPos.y);
        addVec2_80154558(&box.i, &offset);
        addVec2_80154558(&box.f, &offset);
        fn_80154528(&box, &center);
        fn_80239914(&box, getLayer_8015461C(), getSerial_801545E8());
    }

    if (mState == 3) {
        field_0x268 = 0;
        if (mTimers[0] == 0) {
            field_0x254 = (mDir_0x98 << 3) + field_0x244;
            mTimers[0] = 3;
            field_0x244++;
            field_0x244 &= 7;
        }
    }
}

// The actor `actor` has been reached: the ZLD2 actor gives up one of its field_0x250 tokens
// (inlined twice in fn_80197EB0).
static inline void takeToken(PrincessZeldaGanonBattle_804A2944* self, ActorBase_804A5770* actor) {
    actor->field_0x94 = 5;
    self->field_0x250 -= 1;
    if (self->field_0x250 < 0) {
        self->field_0x250 = 0;
    }
    if (hasPlayerLeader_8022F514(self->field_0x250)) {
        lbl_80529DEC.field_0x1a4 = getPlayerLeader_8022F3DC(self->field_0x250);
    } else {
        lbl_80529DEC.field_0x1a4 = self->field_0x250;
    }
    self->mTimers[1] = 50;
    self->mState = 0x49;
    deleteEmitter(&self->mEmitters[0]);
    deleteEmitter(&self->mEmitters[1]);
}

// FIXME(shotgun): 99.36 %, missing/extra; behaviour clean.
void PrincessZeldaGanonBattle_804A2944::fn_80197EB0() {
    switch (mState) {
    case 0x46:
        mState = 0x47;
        // fall through
    case 0x47: {
        startSound_801F0E34(0x30056, 0);
        if (field_0x250 == 0 && !mVel_0x3c.x && !mVel_0x3c.y) {
            break;
        }
        if (mEmitters[2] != NULL) {
            mEmitters[2]->becomeInvalidEmitter();
            mEmitters[2] = NULL;
        }
        if (isOutsideView_801F6758(16.0f, &mPos, mLayer_0x4)) {
            field_0x258 = 0;
            break;
        }
        s32 serial = field_0x25c;
        if (serial >= 0) {
            ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
            if (actor != NULL) {
                f32 dx = actor->mPos.x - mPos.x;
                f32 dy = actor->mPos.y - mPos.y;
                f32 distSq = dx * dx + dy * dy;
                if (std::sqrtf(distSq) <= 90.0f) {
                    field_0x274.z = 0.0f;
                    field_0x274.y = 0.0f;
                    field_0x274.x = 0.0f;
                    mVel_0x3c.zero();
                    field_0x248 = (s16)(JMath::atanTable_.atan2_(dx, dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180())) + 0x8000;
                    field_0x24c = (s32)std::sqrtf(distSq);
                    for (int i = 0; i < 13; i++) {
                        JPABaseEmitter* emitter = mEmitters[i];
                        if (emitter != NULL) {
                            emitter->mGlobalPScl.x = 1.5f;
                            emitter->mGlobalPScl.y = 1.5f;
                        }
                    }
                    mBox.i.x = -10.0f;
                    mBox.i.y = -10.0f;
                    mBox.f.x = 10.0f;
                    mBox.f.y = 10.0f;
                    mState = 0x48;
                }
                serial = field_0x25c;
                if (serial < 0) {
                    break;
                }
                actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (actor == NULL || field_0x250 == 0) {
                    break;
                }
                dy = actor->mPos.y - mPos.y;
                dx = actor->mPos.x - mPos.x;
                f32 dist = std::sqrtf(dx * dx + dy * dy);
                if (field_0x250 >= 1 && dist <= 80.0f) {
                    takeToken(this, actor);
                } else {
                    field_0x258 = 0;
                }
                break;
            }
        }
        field_0x258 = 0;
        break;
    }
    case 0x48: {
        startSound_801F0E34(0x30056, 0);
        s32 serial = field_0x25c;
        if (serial >= 0) {
            ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
            if (actor != NULL) {
                if ((u8)actor->field_0xb0 != 0xE) {
                    field_0x258 = 0;
                    break;
                }
                if (field_0x250 == 0) {
                    addCalc2_801F71A4(&mPos.x,
                                      actor->mPos.x + field_0x24c * JMath::sincosTable_.sinShort(field_0x248),
                                      0.8f, 10.0f);
                    addCalc2_801F71A4(&mPos.y,
                                      actor->mPos.y + field_0x24c * JMath::sincosTable_.cosShort(field_0x248),
                                      0.8f, 10.0f);
                    field_0x248 += 0x150;
                } else {
                    serial = field_0x25c;
                    if (serial < 0) {
                        break;
                    }
                    actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                    if (actor == NULL || field_0x250 == 0) {
                        break;
                    }
                    f32 dy = actor->mPos.y - mPos.y;
                    f32 dx = actor->mPos.x - mPos.x;
                    f32 dist = std::sqrtf(dx * dx + dy * dy);
                    if (field_0x250 >= 1 && dist <= 80.0f) {
                        takeToken(this, actor);
                    } else {
                        field_0x258 = 0;
                    }
                }
                break;
            }
        }
        field_0x258 = 0;
        break;
    }
    case 0x49:
        if (mTimers[1] == 0) {
            field_0x258 = 0;
        }
        break;
    }
    if (field_0x258 <= 0) {
        for (int i = 0; i < 13; i++) {
            if (mEmitters[i] != NULL) {
                mEmitters[i]->becomeInvalidEmitter();
                mEmitters[i] = NULL;
            }
        }
        mAlive = false;
    } else {
        for (int i = 0; i < 13; i++) {
            setEmitterPos_8013CB44(mEmitters[i], &mPos, 1, 5, true);
        }
    }
}

void PrincessZeldaGanonBattle_804A2944::fn_801979C4() {
    s32 serial;
    for (int i = 0; i < 13; i++) {
        setEmitterPos_8013CB44(mEmitters[i], &mPos, 0, 4, true);
    }
    field_0x254 += 1;
    if (field_0x254 > 5) {
        field_0x254 = 0;
    }
    switch (mState) {
    case 0x4A:
        field_0x26c = 16.0f;
        mState = 0x4A;
        // fall through
    case 0x4B:
        if (std::fabsf(field_0x26c - mPos.z) < 1.0f) {
            startSound_801F0E34(0x50009, 0);
            mState = 0x4C;
        }
        break;
    case 0x4C: {
        s16 angle = lbl_804A2880[field_0x94];
        f32 dx = field_0x280[0].x;
        dx += 112.0f * JMath::sincosTable_.sinShort(angle);
        f32 dy = field_0x280[0].y;
        dy += 112.0f * JMath::sincosTable_.cosShort(angle);
        dx -= mPos.x;
        dy -= mPos.y - mPos.z;
        field_0x274.x = 2.0f * JMath::sincosTable_.sinShort((s16)(JMath::atanTable_.atan2_(dx, dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180())));
        field_0x274.y = 2.0f * JMath::sincosTable_.cosShort((s16)(JMath::atanTable_.atan2_(dx, dy) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180())));
        if (std::sqrtf(dx * dx + dy * dy) < 2.0f) {
            lbl_8053ABA0 += 1;
            mState = 0x4D;
            field_0x274.z = 0.0f;
            field_0x274.y = 0.0f;
            field_0x274.x = 0.0f;
            mVel_0x3c.zero();
        }
        break;
    }
    case 0x4D:
        if (lbl_8053ABA4 == 1) {
            s32 idx = field_0x94 * 3;
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, lbl_804A28D8[idx], 0, 5, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, lbl_804A28D8[idx + 1], 0, 5, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, lbl_804A28D8[idx + 2], 0, 5, NULL, NULL, true, 1.0f);
            field_0x248 = 0;
            mState = 0x4E;
        }
        break;
    case 0x4E:
        field_0x248 += 1;
        startSound_801F0E34(0x5000B, 0);
        addCalc2_801F71A4(&field_0x270, 0.0f, 0.3f, 10.0f);
        if (field_0x248 == 60) {
            field_0x24c = 1;
            if (mEmitters[0] != NULL) {
                mEmitters[0]->becomeInvalidEmitter();
                mEmitters[0] = NULL;
            }
            if (mEmitters[1] != NULL) {
                mEmitters[1]->becomeInvalidEmitter();
                mEmitters[1] = NULL;
            }
        }
        if (field_0x248 == 0x14A) {
            serial = getActorManager_801F856C()->spawnActor_801F9484('ZLD2', mLayer_0x4, &mPos,
                                                                     (field_0x94 << 4) | 3, -1, -1);
            if (serial >= 0) {
                PrincessZeldaGanonBattle_804A2944* actor = static_cast<PrincessZeldaGanonBattle_804A2944*>(
                    getActorManager_801F856C()->findActorBySerial_801F666C(serial));
                if (actor != NULL) {
                    actor->field_0x280[0].x = field_0x280[0].x;
                    actor->field_0x280[0].y = field_0x280[0].y;
                    actor->field_0x280[0].z = field_0x280[0].z;
                }
            }
            mAlive = false;
        }
        break;
    }
}

void PrincessZeldaGanonBattle_804A2944::fn_801976E8() {
    u32 base = field_0x94 * 6;
    s32 i;
    addCalc2_801F71A4(&field_0x270, 255.0f, 0.3f, 10.0f);
    switch (mState) {
    case 0x4F:
        lbl_8053ABA0 += 1;
        mState = 0x4F;
        // fall through
    case 0x50:
        if (mTimers[0] == 0) {
            mTimers[0] = 9;
            field_0x254 += 1;
            if (field_0x254 > 5) {
                field_0x254 = 0;
            }
        }
        if (lbl_8053ABA4 == 2) {
            for (i = 0; i < 6; i++) {
                if (i == 0 || i == 1 || i == 5) {
                    if (mEmitters[i] == NULL) {
                        mEmitters[i] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, lbl_804A28FC[base + i], 0, 5,
                                                             NULL, NULL, true, 1.0f);
                    }
                } else {
                    spawnEmitter_8013CC50(mLayer_0x4, &mPos, lbl_804A28FC[base + i], 0, 5, NULL, NULL, true,
                                          1.0f);
                }
            }
            mTimers[1] = 0x1E0;
            mState = 0x51;
        }
        break;
    case 0x51:
        if (mTimers[0] == 0) {
            mTimers[0] = 9;
            field_0x254 += 1;
            if (field_0x254 > 5) {
                field_0x254 = 0;
            }
        }
        if (mTimers[1] == 0) {
            lbl_8053ABA4 = 3;
            mState = 0x52;
        }
        break;
    case 0x52:
        if (lbl_8053ABA4 == 4) {
            field_0x26c = 0.0f;
            mPos.z = 0.0f;
            for (i = 0; i < 6; i++) {
                deleteEmitter(&mEmitters[i]);
            }
        }
        if (lbl_8053ABA4 == 5) {
            mPos.y = field_0x280[0].y - 16.0f;
            mPos.x = field_0x280[0].x;
            mPos.x += 28.0f * (2.5f - (f32)field_0x94);
            field_0x254 = 8;
        } else if (mTimers[0] == 0) {
            mTimers[0] = 9;
            field_0x254 += 1;
            if (field_0x254 > 5) {
                field_0x254 = 0;
            }
        }
        break;
    }
}

void PrincessZeldaGanonBattle_804A2944::update() {
    JGeometry::TVec3f pos = mPos;
    mLife = 10000;
    addCalc2_801F71A4(&mVel_0x3c.x, field_0x274.x, 0.3f, 1.0f);
    addCalc2_801F71A4(&mVel_0x3c.y, field_0x274.y, 0.3f, 1.0f);
    addCalc2_801F71A4(&mPos.z, field_0x26c, 0.3f, 1.0f);
    mPos.add(mVel_0x3c);
    switch (mSpawnParam_0x90) {
    case 0:
        fn_80198828();
        break;
    case 1:
        fn_80197EB0();
        break;
    case 2:
        fn_801979C4();
        pos.x += 14.0f;
        pos.y -= 64.0f;
        break;
    case 3:
        fn_801976E8();
        pos.x += 14.0f;
        pos.y -= 64.0f;
        break;
    }
    gGameRoot2_8053AB10->field_0x24->addFocusPoint_8030C210(&pos);
    for (s32 i = 0; i < 4; i++) {
        if (mTimers[i] > 0) {
            mTimers[i]--;
        }
    }
}

void PrincessZeldaGanonBattle_804A2944::draw() {
    switch (mSpawnParam_0x90) {
    case 0: {
        SpriteParams_801F5AE0 params;
        s32 frame = 0x9B;
        s32 flags = 7;
        if (mTimers[2] == 0 || (mTimers[2] & 2)) {
            params.field_0x1f = 0;
            if (field_0x268 == 1) {
                frame = 0x274;
            }
            if (mState == 0x15) {
                flags = -1;
            }
            drawSprite_801F06F0("enemy_both2_sob.bin", frame + field_0x254, &params, flags, 1.0f, 1.0f);
        }
        break;
    }
    case 2:
        if (field_0x24c == 0) {
            SpriteParams_801F5AE0 params;
            params.field_0x1d = 5;
            params.field_0x30 = 0x11;
            drawSpriteScaled_801F02BC("enemy_both2_sob.bin", field_0x254 + lbl_80468428[field_0x94], &params, -1, 0, false,
                        1.0f, 1.0f);
            params.field_0x10.a = (u8)field_0x270;
            s32 frame = field_0x254 + lbl_80468428[field_0x94];
            if (mSpriteParams.mMtx == NULL) {
                drawShadow_801EF830(mLayer_0x4, &mPos, &params, 0x407, "enemy_both2_sob.bin", frame, NULL);
            }
        }
        break;
    case 3: {
        SpriteParams_801F5AE0 params;
        params.field_0x1f = 0;
        params.field_0x1d = 5;
        drawSprite_801F06F0("enemy_gc_sob.bin", field_0x254 + lbl_80468440[field_0x94], &params, -1,
                            1.0f, 1.0f);
        params.field_0x10.a = (u8)field_0x270;
        s32 frame = field_0x254 + lbl_80468440[field_0x94];
        if (mSpriteParams.mMtx == NULL) {
            drawShadow_801EF830(mLayer_0x4, &mPos, &params, 0x407, "enemy_gc_sob.bin", frame, NULL);
        }
        break;
    }
    }
}

