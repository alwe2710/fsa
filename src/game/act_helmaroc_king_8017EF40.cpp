#include "game/ActorBase.h"
#include "game/GameAudio.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "game/cls_804A1630.h"
#include "game/ActorManager.h"
#include "game/GameGlobals.h"
#include "game/Map.h"
#include "std/math.h"
#include "game/RotMatrix.h"
#include "game/SpriteParams.h"
#include "game/ViewLayer.h"
#include "game/act/act_sword_soldier.h"
#include "game/act/act_wizzrobe.h"
#include "game/act/act_phantom_ganon_8017C01C.h"

// setRotScaleMtx with a scale per axis (draw mirrors the sprite with x = -1).
static inline void setRotScaleMtx3(Mtx m, const JGeometry::TVec3f& rot, f32 sx, f32 sy, f32 sz) {
    f32 cosz, cosy, cosx, sinz, siny, sinx;
    sinx = sin(rot.x);
    siny = sin(rot.y);
    sinz = sin(rot.z);
    cosx = cos(rot.x);
    cosy = cos(rot.y);
    cosz = cos(rot.z);
    f32 cxcz = cosx * cosz;
    f32 sxsy = sinx * siny;
    f32 cxsz = cosx * sinz;
    m[0][0] = sx * (cosy * cosz);
    m[1][0] = sx * (cosy * sinz);
    m[2][0] = sx * -siny;
    m[0][1] = sy * (sxsy * cosz - cxsz);
    m[1][1] = sy * (sxsy * sinz + cxcz);
    m[2][1] = sy * (sinx * cosy);
    m[0][2] = sz * (cxcz * siny + sinx * sinz);
    m[1][2] = sz * (cxsz * siny - sinx * cosz);
    m[2][2] = sz * (cosx * cosy);
}

s32 lbl_80539F98 = 8;
s32 lbl_80539F9C = 60;
s32 lbl_80539FA0 = -1;
s32 lbl_80539FA4 = -1;
s32 lbl_80539FA8[2] = {7, 15};
s32 lbl_80539FB0[2] = {10, 30};
s32 lbl_8053AB70;
u8 lbl_8053AB74;
u8 lbl_8053AB75;

// Tables of this unit's .data (0x804A13E0-0x804A143F), by direction.
static f32 lbl_804A13E0[2][2] = {{0.0f, 8.0f}, {16.0f, 8.0f}};
static f32 lbl_804A13F0[2][2] = {{24.0f, -8.0f}, {-24.0f, -8.0f}};
static s32 lbl_804A1400[8] = {0, 1, 0, 1, 8, 9, 8, 9};
static s32 lbl_804A1420[4] = {30, 10, 10, 10};
static s32 lbl_804A1430[4] = {2, 3, 10, 11};

// The marker frames of the SHA actor, by row.
static s32 lbl_804A1440[8] = {0x3C, 0x3D, 0x3E, 0x3F, 0x302, 0x308, 0x30E, 0x314};

// draw's texture names and y offsets by frame: a set for the normal states and one for
// states 9 and 15.
static const char* lbl_804A1460[30] = {
    "fly_0001.bti", "fly_0003.bti", "fly_0005.bti", "fly_0007.bti",
    "fly_0009.bti", "fly_0011.bti", "fly_0013.bti", "fly_0015.bti",
    "fly_0017.bti", "fly_0019.bti", "fly_0021.bti", "fly_0023.bti",
    "fly_0025.bti", "fly_0027.bti", "fly2_0001.bti", "fly2_0003.bti",
    "fly2_0005.bti", "fly2_0007.bti", "fly2_0009.bti", "fly2_0011.bti",
    "fly2_0013.bti", "fly2_0015.bti", "fly2_0017.bti", "fly2_0019.bti",
    "fly2_0021.bti", "fly2_0023.bti", "fly2_0025.bti", "fly2_0027.bti",
    "fly_0025_geki.bti", "fly_0027_geki.bti",
};
static f32 lbl_804A14D8[30] = {
    -32.0f, -32.0f, -32.0f, 0.0f, 32.0f, 32.0f, 32.0f,
    32.0f, 32.0f, 32.0f, 32.0f, 0.0f, 0.0f, 0.0f,
    -32.0f, -32.0f, -32.0f, 0.0f, 32.0f, 32.0f, 32.0f,
    32.0f, 32.0f, 32.0f, 32.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
};
static const char* lbl_804A1550[28] = {
    "damage1_1_0001.bti", "damage1_1_0003.bti", "damage1_1_0005.bti", "damage1_1_0007.bti",
    "damage1_1_0009.bti", "damage1_1_0011.bti", "damage1_1_0013.bti", "damage1_1_0015.bti",
    "damage1_1_0017.bti", "damage1_1_0019.bti", "damage1_1_0021.bti", "damage1_1_0023.bti",
    "damage1_1_0025.bti", "damage1_1_0027.bti", "damage1_2_0001.bti", "damage1_2_0003.bti",
    "damage1_2_0005.bti", "damage1_2_0007.bti", "damage1_2_0009.bti", "damage1_2_0011.bti",
    "damage1_2_0013.bti", "damage1_2_0015.bti", "damage1_2_0017.bti", "damage1_2_0019.bti",
    "damage1_2_0021.bti", "damage1_2_0023.bti", "damage1_2_0025.bti", "damage1_2_0027.bti",
};
static f32 lbl_804A15C0[28] = {
    -32.0f, 0.0f, 0.0f, 32.0f, 32.0f, 0.0f, 0.0f,
    0.0f, -32.0f, -32.0f, 32.0f, 32.0f, 32.0f, 0.0f,
    -32.0f, 0.0f, 0.0f, 32.0f, 32.0f, 0.0f, 0.0f,
    0.0f, -32.0f, -32.0f, 32.0f, 32.0f, 32.0f, 0.0f,
};

u8 fn_8017ECC0();
void fn_8017ED08();

// Not auto-inlined: update calls fn_80182640-fn_801826E4 out of line in the original
// (docs/INLINING.md, pragma rule 1).
#pragma auto_inline off

// Out-of-line copy of TVec2<f32>::set(x, y).
JGeometry::TVec2f* fn_801826E4(JGeometry::TVec2f* v, f32 x, f32 y) {
    v->set(x, y);
    return v;
}

// The view's box for an actor layer: mVisibleBox for layers 0-7, field_0xdc
// for the rest.
JGeometry::TBox2f* fn_801826A4(s32 layer) {
    GameView_804A9950* view = getGameView_802D6A9C();
    if (layer < 8) {
        return &view->mVisibleBox;
    }
    return &view->field_0xdc;
}

// Out-of-line copy of TVec2<f32>::set(const TVec2&).
void fn_80182690(JGeometry::TVec2f* dst, const JGeometry::TVec2f* src) {
    dst->set(*src);
}

// Out-of-line copy of TVec3<f32>::set(const TVec3&).
void fn_80182674(JGeometry::TVec3f* dst, const JGeometry::TVec3f* src) {
    dst->set(*src);
}

void ActorBase_804A5770::fn_80182660(const JGeometry::TVec3f& pos) {
    mPos = pos;
}

// Out-of-line copy of TVec3<f32>::set(x, y, z).
void fn_80182650(JGeometry::TVec3f* v, f32 x, f32 y, f32 z) {
    v->set(x, y, z);
}

// A second out-of-line copy of TVec3<f32>::set(x, y, z).
JGeometry::TVec3f* fn_80182640(JGeometry::TVec3f* v, f32 x, f32 y, f32 z) {
    v->set(x, y, z);
    return v;
}

#pragma auto_inline reset

void HelmarocKing_804A1630::init() {
    mSpawnParam_0x90 &= 0xF;
    field_0x94 = 0;
    mMapBox_0x80.i.x = -1.0f;
    mMapBox_0x80.i.y = -1.0f;
    mMapBox_0x80.f.x = 1.0f;
    mMapBox_0x80.f.y = 1.0f;
    field_0x24c = 0;
    field_0x250 = 0;
    field_0x254 = 0;
    field_0x258 = 0;
    field_0x25c = 0;
    field_0x260 = 0;
    field_0x264 = 0;
    field_0x268 = 0;
    field_0x234 = 0;
    field_0x238 = 0;
    field_0x23c = 0;
    field_0x240 = 0;
    field_0x244 = 0;
    field_0x248 = 0;
    field_0x196 = 1;
    field_0x278 = 0;
    field_0x274 = -1;
    for (s32 i = 0; i < 4; i++) {
        field_0x294[i].set(mPos);
        field_0x2c4[i].set(mPos);
        field_0x2f4[i] = 0;
        field_0x304[i] = 0;
    }
    mDir_0x98 = 0;
    field_0x26c = 0;
    field_0x314 = 0.0f;
    mEmitter318[0] = NULL;
    mEmitter318[1] = NULL;
    field_0x270 = -1;
    field_0x288.set(mPos);
    field_0x30c = 1.0f;
    field_0x310 = 255.0f;
    field_0x27c.z = 0.0f;
    field_0x27c.y = 0.0f;
    field_0x27c.x = 0.0f;
    field_0x308 = 0.0f;
    switch (mSpawnParam_0x90) {
    case 0:
        mBox.i.x = -16.0f;
        mBox.i.y = -16.0f;
        mBox.f.x = 16.0f;
        mBox.f.y = 16.0f;
        mBox2.i.x = -16.0f;
        mBox2.i.y = -16.0f;
        mBox2.f.x = 16.0f;
        mBox2.f.y = 16.0f;
        getGameView_802D6A9C()->fn_802D7440(false);
        gAudioMgr_8053AF80->stopBgm_80458F9C(60);
        lbl_8053AB70 = 0;
        lbl_80539F98 = 8;
        lbl_80539F9C = 180;
        if (gGameRoot_8053AAF8->getPlayerCount_80138A30() > 1) {
            lbl_80539F9C = 110;
        }
        lbl_8053AB74 = 0;
        lbl_8053AB75 = 0;
        field_0x268 = -1;
        for (s32 i = 0; i < 4; i++) {
            queueGbaFile_80304C10(i, "gb_ch_obj_tr_sch0.szs", 0x6017000, 1, 0);
        }
        gGameRoot2_8053AB10->field_0x20->loadSpriteImage_802F9714(
            gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SCH ', "gb_ch_obj_tr_sch0.szs"), 0, 0, 0x7000, 0);
        field_0xb0 = 0x9040004;
        mDir_0x98 = 1;
        mPos.z = 500.0f;
        field_0x308 = 500.0f;
        mState = 0;
        break;
    case 1:
        field_0xb0 = 0x9040004;
        mParamDstr_0x1a8 = false;
        mBox.i.x = -16.0f;
        mBox.i.y = -16.0f;
        mBox.f.x = 16.0f;
        mBox.f.y = 16.0f;
        mBox2.i.x = -16.0f;
        mBox2.i.y = -16.0f;
        mBox2.f.x = 16.0f;
        mBox2.f.y = 16.0f;
        mState = 0x10;
        break;
    case 4:
        mDir_0x98 = 1;
        // fall through
    case 5:
        field_0xb0 = 0x5000000;
        mParamDstr_0x1a8 = false;
        mBox.i.x = -32.0f;
        mBox.i.y = -32.0f;
        mBox.f.x = 32.0f;
        mBox.f.y = 32.0f;
        mBox2.i.x = -48.0f;
        mBox2.i.y = -48.0f;
        mBox2.f.x = 48.0f;
        mBox2.f.y = 48.0f;
        mState = 0x11;
        break;
    case 6:
        mParamDstr_0x1a8 = false;
        field_0x30c = 0.2f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 0.1f;
        mState = 0x15;
        break;
    case 7:
        field_0x308 = 500.0f;
        mParamDstr_0x1a8 = false;
        field_0xb0 = 0x4000000;
        mState = 0x17;
        break;
    case 8:
        field_0x26c = (s32)(2.99f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0x13;
        mParamDstr_0x1a8 = false;
        mState = 0x19;
        break;
    case 9:
        mParamDstr_0x1a8 = false;
        field_0x234 = 20;
        field_0x24c = 1;
        if (mDir_0x98 == 0) {
            field_0x26c = 0x16;
        } else {
            field_0x26c = 0x17;
        }
        mPos.y -= 22.0f;
        mState = 0x19;
        break;
    case 10:
        field_0x26c = (s32)(2.99f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 0x10;
        mParamDstr_0x1a8 = false;
        mState = 0x19;
        break;
    default:
        if (mSpawnParam_0x90 == 2) {
            lbl_80539FA0 = mSerial;
        } else if (mSpawnParam_0x90 == 3) {
            lbl_80539FA4 = mSerial;
        }
        mParamDstr_0x1a8 = false;
        field_0xb0 = 0x4000000;
        mBox.i.x = -16.0f;
        mBox.i.y = -16.0f;
        mBox.f.x = 16.0f;
        mBox.f.y = 16.0f;
        mBox2.i.x = -16.0f;
        mBox2.i.y = -16.0f;
        mBox2.f.x = 16.0f;
        mBox2.f.y = 16.0f;
        mState = 0x16;
        break;
    }
}

// The actor's destructor: unless mSpawnParam_0x90 is set, it turns the view's flag
// off and calls fn_8022ADCC; then it releases its two emitters.
HelmarocKing_804A1630::~HelmarocKing_804A1630() {
    if (mSpawnParam_0x90 == 0) {
        getGameView_802D6A9C()->fn_802D7440(true);
        fn_8022ADCC();
    }
    for (s32 i = 0; i < 2; i++) {
        if (mEmitter318[i] != NULL) {
            releaseEmitter_801EE434(mEmitter318[i]);
        }
    }
}

void HelmarocKing_804A1630::fn_80181BC8(s32 row, s32 mode) {
    s32 rowIdx = row;
    s32 frame = 0;
    for (s32 i = 0; i < 4; i++) {
        if (!isPlayerActive_8023F264(i)) {
            continue;
        }
        if (getField_0x4() != getPlayerLayer_8023DE58(i)) {
            continue;
        }
        switch (mode) {
        case 0:
            if (getPlayerPos_8023E724(i)->x < mPos.x) {
                rowIdx = 0;
            } else {
                rowIdx = 1;
            }
            field_0x2f4[i] = 0;
            field_0x294[i].set(*getPlayerPos_8023E724(i));
            field_0x2c4[i].set(*getPlayerPos_8023E724(i));
            field_0x294[i].z = 0.0f;
            field_0x2c4[i].z = 0.0f;
            field_0x304[i] = 0;
            break;
        case 1:
            if (field_0x304[i] == 1) {
                rowIdx = row + 4;
            }
            if (field_0x2f4[i] < 4) {
                frame = 0;
            } else if (field_0x2f4[i] < 8) {
                frame = 1;
            } else if (field_0x2f4[i] < 11) {
                frame = 2;
            } else if (field_0x2f4[i] < 14) {
                frame = 3;
            } else if (field_0x2f4[i] < 17) {
                frame = 4;
            } else if (field_0x2f4[i] < 20) {
                frame = 5;
            } else {
                field_0x2f4[i] = 20;
                frame = 0;
                rowIdx = 3;
            }
            addCalc2_801F71A4(&field_0x294[i].y, field_0x2c4[i].y, 0.3f, 1.0f);
            if (field_0x304[i] == 0) {
                f32 dx = getPlayerPos_8023E724(i)->x - mPos.x;
                if (std::sqrtf(dx * dx) < 128.0f) {
                    f32 dy = getPlayerPos_8023E724(i)->y - field_0x288.y;
                    if (std::sqrtf(dy * dy) < 80.0f) {
                        field_0x2c4[i].y = 30.0f + getPlayerPos_8023E724(i)->y;
                        field_0x304[i] = 1;
                    }
                }
            } else {
                field_0x2f4[i]++;
            }
            break;
        }
        if (mode == 0 || field_0x304[i] == 1) {
            fn_80230498(i, &field_0x294[i], frame + lbl_804A1440[rowIdx], 0xFF, -0x80, -0x80, true);
        }
    }
}

// FIXME(shotgun): 99.19 %, missing/extra; behaviour near.
// Still differs: the original calls the TBox2 copy constructor of box40 out of line; ours inlines it.
void HelmarocKing_804A1630::update() {
    JGeometry::TBox2f box40(mBox);
    JGeometry::TVec2f pos1c;
    fn_801826E4(&pos1c, mPos.x, mPos.y);
    JGeometry::TBox2f* viewBox = fn_801826A4(mLayer_0x4);
    f32 dist;
    s32 dir = -1;
    s32 player = -1;

    mLife = 10000;
    if (mSpawnParam_0x90 == 0) {
        fn_8017ECC0();
    }
    if (updateBossDeath_0x2C(0.0f, -24.0f, 50.0f)) {
        fn_8017ED08();
        if (mBossDeathTimer_0x188 == 1) {
            lbl_8053AB74 = 1;
        }
    }
    updateHitReaction_801F3D94(0);
    if (field_0x23c != 0 && field_0x260 == 2 && checkActorHit_801F2DB4('HBMB', 'NULL', NULL) && mLife != 10000) {
        zeroVec_801546BC(&mVel_0x3c);
        zeroVec_801546BC(&field_0x27c);
        mLife = 10000;
        field_0x23c = 0;
        if (mEmitter318[0] != NULL) {
            invalidateEmitter_8017EAB4(mEmitter318[0]);
            mEmitter318[0] = NULL;
        }
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x164, 0, 0, NULL, NULL, true, 1.0f);
        startSound_801F0E34(0x40033, 0);
        field_0x238 = 0;
        if (lbl_80539F98 <= 0) {
            field_0x238 = 300;
        }
        if (mEmitter318[1] != NULL) {
            invalidateEmitter_8017EAB4(mEmitter318[1]);
            mEmitter318[1] = NULL;
        }
        mState = 8;
    }
    if (mState != 9 && mState != 11 && mState != 12 && mState != 0x15 && mState != 15 && mState != 0x19) {
        addCalc2_801F71A4(&mVel_0x3c.x, field_0x27c.x, 0.3f, 1.0f);
        addCalc2_801F71A4(&mVel_0x3c.y, field_0x27c.y, 0.3f, 1.0f);
        addCalc2_801F71A4(&mPos.z, field_0x308, 0.5f, 6.0f);
    }
    fn_801545F0(&mPos, &mVel_0x3c);
    if (mSpawnParam_0x90 == 0 && (mState == 0 || (u32)(mState - 1) <= 5 || mState == 7)) {
        if (mEmitter318[0] == NULL) {
            mEmitter318[0] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x165, 0, 0, NULL, NULL, true, 1.0f);
        } else {
            fn_80178EB8(mEmitter318[0], &mPos);
        }
    }
    if (mSpawnParam_0x90 == 0 || mSpawnParam_0x90 == 7) {
        if (lbl_80539F98 <= 0) {
            setBox_80154590(&mBox, -58.0f, -24.0f, 58.0f, 24.0f);
            setBox_80154590(&mBox2, -58.0f, -24.0f, 58.0f, 24.0f);
        }
        findTargetPlayer_801EEC98(mSerial, NULL, &dir, &dist, &player, 0, 1);
    }
    if (mState != 0 && mState != 1 && mState != 0x17 && mState != 0x18 && mState != 0x19) {
        if (lbl_8053AB75 == 1) {
            gGameRoot2_8053AB10->field_0x24->addFocusPoint_8030C210(&mPos);
        } else if (mSpawnParam_0x90 == 0) {
            fn_8017EB1C(0.05f);
            if (field_0x268 >= 0) {
                if (getField_0x4() != getPlayerLayer_8023DE58(field_0x268)) {
                    gGameRoot2_8053AB10->field_0x24->addFocusPoint_8030C210(&field_0x288);
                    fn_8017EB44(&field_0x288);
                } else {
                    fn_8017EC70(getPlayerPos_8023E724(field_0x268), 1.0f);
                    fn_8017EB1C(0.05f);
                }
            }
        }
    }
    if (getField_0x270() >= 0) {
        HelmarocKing_804A1630* other = static_cast<HelmarocKing_804A1630*>(getActorManager_801F856C()->findActorBySerial_801F666C(getField_0x270()));
        if (other != NULL) {
            JGeometry::TVec3f pos;
            fn_80182674(&pos, &mPos);
            pos.y -= 8.0f;
            if (mDir_0x98 != 0) {
                pos.x -= 34.0f;
            } else {
                pos.x += 34.0f;
            }
            other->fn_80182660(pos);
            if ((field_0x260 == 2 && mState == 5) || mState == 7) {
                other->field_0x254 = 0;
            } else {
                other->field_0x254 = 1;
            }
            other->mDir_0x98 = mDir_0x98;
            if (lbl_80539F98 > 0 && mPos.z < 10.0f && mState != 10 && mState != 12 && mState != 11) {
                field_0x274 = other->getField_0x274();
            }
        }
    }
    switch (mState) {
    case 0:
        field_0x270 = getActorManager_801F856C()->spawnActor_801F9484('GROK', mLayer_0x4, &mPos, 1, -1, -1);
        if (getField_0x270() < 0) {
            break;
        }
        mPos.y = field_0x288.y;
        if (getField_0x4() == getPlayerLayer_8023DE58(0)) {
            mPos.y = getPlayerPos_8023E724(0)->y;
        }
        field_0x26c = 0;
        field_0x234 = 0;
        fn_8022ADE4();
        mState = 1;
        // fall through
    case 1:
    {
        JGeometry::TBox2f box;
        fn_8017EC38(&box40, fn_8017EC5C(&box, -15.0f, -15.0f, 15.0f, 15.0f));
        JGeometry::TVec2f pos;
        fn_80182690(&pos1c, fn_801826E4(&pos, field_0x288.x, field_0x288.y));
    }
        addVec2_80154558(&box40.i, &pos1c);
        addVec2_80154558(&box40.f, &pos1c);
        if (mDir_0x98 == 0) {
            mPos.x = viewBox->i.x - 300.0f;
        } else {
            mPos.x = 300.0f + viewBox->f.x;
        }
        if (field_0x260 != 1) {
            for (s32 i = 0; i < 4; i++) {
                if (isPlayerActive_8023F264(i) && getField_0x4() == getPlayerLayer_8023DE58(i)) {
                    f32 dx = getPlayerPos_8023E724(i)->x - field_0x288.x;
                    f32 dy = getPlayerPos_8023E724(i)->y - field_0x288.y;
                    if (sqrtf_80154378(dx * dx + dy * dy) < 64.0f) {
                        field_0x260 = 1;
                        field_0x268 = i;
                        break;
                    }
                }
            }
        }
        if (field_0x260 == 1 && getActorManager_801F856C()->fn_801F68E0() != 0) {
            for (s32 i = 0; i < 4; i++) {
                fn_80230C6C(i);
                fn_8023B6CC(i);
            }
            mState = 2;
        }
        break;
    case 2:
        field_0x234 = 0;
        field_0x308 = 500.0f;
        if (mDir_0x98 == 0) {
            field_0x27c.x = 6.0f;
        } else {
            field_0x27c.x = -6.0f;
        }
        if (field_0x260 == 1) {
            mPos.y = field_0x288.y;
            if (getField_0x4() == getPlayerLayer_8023DE58(field_0x268)) {
                if (field_0x268 < 0) {
                    field_0x268 = 0;
                }
                mPos.y = getPlayerPos_8023E724(field_0x268)->y;
            }
            if (mDir_0x98 == 0) {
                fn_80181BC8(1, 0);
            } else {
                fn_80181BC8(0, 0);
            }
        } else {
            if (getField_0x24c() == 0) {
                field_0x24c = (s32)(1.99f * randFloat_80154744());
            }
            if (player >= 0) {
                mPos.y = getPlayerPos_8023E724(player)->y;
            }
        }
        field_0x240 = 30;
        field_0x25c = 0;
        field_0x238 = 10;
        mState = 3;
        // fall through
    case 3:
        if (field_0x260 == 2 && field_0x25c < 5 && mPos.x < viewBox->f.x - 96.0f && mPos.x > 80.0f + viewBox->i.x && field_0x240 == 0) {
            f32 z = 50.0f * randFloat_80154744() + 300.0f;
            f32 y = mPos.y + (24.0f - 48.0f * randFloat_80154744());
            JGeometry::TVec3f spawnPos;
            fn_80182650(&spawnPos, mPos.x, y, z);
            if (mDir_0x98 == 0) {
                spawnPos.y += 16.0f;
            }
            s32 serial = getActorManager_801F856C()->spawnActor_801F9484('OIWA', mLayer_0x4, &spawnPos, 1, -1, -1);
            if (serial >= 0) {
                ActorBase_804A5770* rock = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (rock != NULL) {
                    JGeometry::TVec3f vel;
                    rock->setVel_8017EAF8(*fn_80182640(&vel, 0.0f, 0.0f, -1.0f));
                    field_0x25c++;
                }
            }
            field_0x240 = (s32)(10.0f * randFloat_80154744()) + 10;
        }
        if (field_0x260 == 1) {
            if (mDir_0x98 == 0) {
                fn_80181BC8(1, 0);
            } else {
                fn_80181BC8(0, 0);
            }
        }
        if (field_0x238 == 0) {
            if ((mDir_0x98 == 0 && mPos.x > 300.0f + viewBox->f.x) || (mDir_0x98 != 0 && mPos.x < viewBox->i.x - 300.0f)) {
                mDir_0x98 ^= 1;
                field_0x24c++;
                mState = 2;
                if (getField_0x24c() > 1) {
                    zeroVec_801546BC(&mVel_0x3c);
                    zeroVec_801546BC(&field_0x27c);
                    mState = 4;
                }
            }
        }
        if (field_0x234 == 0) {
            field_0x234 = 4;
            field_0x26c++;
            if (field_0x26c > 13) {
                field_0x26c = 0;
                startSound_801F0E34(0x40030, 0);
            }
        }
        break;
    case 4: {
        ActorBase_804A5770* target;
        field_0x234 = 0;
        field_0x250 = 0;
        field_0x26c = 0;
        if (field_0x260 == 1) {
            if (getField_0x4() != getPlayerLayer_8023DE58(field_0x268)) {
                mPos.y = field_0x288.y;
            } else {
                mPos.y = getPlayerPos_8023E724(field_0x268)->y;
            }
        } else {
            if (mDir_0x98 == 0) {
                if (lbl_80539FA4 >= 0) {
                    target = getActorManager_801F856C()->findActorBySerial_801F666C(lbl_80539FA4);
                }
            } else {
                if (lbl_80539FA0 >= 0) {
                    target = getActorManager_801F856C()->findActorBySerial_801F666C(lbl_80539FA0);
                }
            }
            if (lbl_80539F98 <= 0) {
                if (player >= 0) {
                    mPos.y = getPlayerPos_8023E724(player)->y;
                }
            } else if (target != NULL) {
                mPos.y = target->mPos.y;
            }
        }
        mPos.y += 32.0f;
        if (mDir_0x98 == 0) {
            field_0x27c.x = 7.0f;
            mPos.x -= 100.0f;
        } else {
            field_0x27c.x = -7.0f;
            mPos.x += 100.0f;
        }
        startSound_801F0E34(0x40032, 0);
        mState = 5;
        // fall through
    }
    case 5:
        field_0x308 = 32.0f;
        if (std::fabsf(field_0x308 - mPos.z) < 1.0f) {
            zeroVec_801546BC(&field_0x27c);
            if (mEmitter318[1] == NULL) {
                mEmitter318[1] = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x15D, 0, 0, NULL, NULL, true, 1.0f);
            }
            mState = 6;
        } else {
            field_0x26c = 12;
        }
        break;
    case 6:
        if (lbl_80539F98 <= 0) {
            if (mDir_0x98 == 0) {
                field_0x27c.x = 6.0f;
            } else {
                field_0x27c.x = -6.0f;
            }
        } else {
            if (mDir_0x98 == 0) {
                field_0x27c.x = 4.0f;
            } else {
                field_0x27c.x = -4.0f;
            }
        }
        startSound_801F0E34(0x40031, 0);
        field_0x23c = 40;
        mState = 7;
        // fall through
    case 7:
        if (mEmitter318[1] != NULL) {
            fn_80178EB8(mEmitter318[1], &mPos);
        }
        if (field_0x23c == 0) {
            field_0x308 = 500.0f;
            if (mEmitter318[1] != NULL) {
                invalidateEmitter_8017EAB4(mEmitter318[1]);
                mEmitter318[1] = NULL;
            }
            if (mDir_0x98 == 0) {
                field_0x27c.x = 7.0f;
            } else {
                field_0x27c.x = -7.0f;
            }
            if (field_0x234 == 0) {
                field_0x234 = 4;
                field_0x26c++;
                if (field_0x26c > 13) {
                    field_0x26c = 0;
                    startSound_801F0E34(0x40030, 0);
                }
            }
        }
        if (field_0x260 == 1) {
            fn_80181BC8(2, 1);
        }
        if ((mDir_0x98 == 0 && mPos.x > 300.0f + viewBox->f.x) || (mDir_0x98 != 0 && mPos.x < viewBox->i.x - 300.0f)) {
            if (mEmitter318[1] != NULL) {
                invalidateEmitter_8017EAB4(mEmitter318[1]);
                mEmitter318[1] = NULL;
            }
            zeroVec_801546BC(&mVel_0x3c);
            zeroVec_801546BC(&field_0x27c);
            field_0x24c = 1;
            if (lbl_80539F98 > 0) {
                mDir_0x98 ^= 1;
                if (field_0x260 != 1) {
                    field_0x264++;
                    field_0x264 &= 1;
                    if (field_0x264 != 0) {
                        zeroVec_801546BC(&mVel_0x3c);
                        zeroVec_801546BC(&field_0x27c);
                        mState = 4;
                        return;
                    }
                }
            }
            if (field_0x260 == 1) {
                gAudioMgr_8053AF80->startBgm_80458FF0(0x1000004, false, 0);
                field_0x260 = 2;
                getActorManager_801F856C()->fn_801F6884();
                lbl_8053AB75 = 1;
            }
            mState = 2;
        }
        break;
    case 8:
        zeroVec_801546BC(&field_0x27c);
        mVel_0x3c.z = 10.0f;
        field_0x26c = 0;
        field_0x234 = 0;
        mState = 9;
        // fall through
    case 9:
        if (mPos.z <= 0.0f) {
            mPos.z = 0.0f;
            mVel_0x3c.z = 0.0f;
        } else {
            mVel_0x3c.z -= 0.5f;
            if (mVel_0x3c.z < 0.0f && lbl_80539F98 > 0) {
                if (mDir_0x98 == 0) {
                    field_0x27c.x = 3.5f;
                } else {
                    field_0x27c.x = -3.5f;
                }
                addCalc2_801F71A4(&mVel_0x3c.x, field_0x27c.x, 0.1f, 1.0f);
            }
        }
        if (field_0x238 != 0) {
            addCalc2_801F71A4(&mVel_0x3c.x, 0.0f, 0.1f, 1.0f);
            addCalc2_801F71A4(&mVel_0x3c.y, 0.0f, 0.1f, 1.0f);
        }
        if (lbl_80539F98 > 0 && mVel_0x3c.x && getField_0x274() >= 0) {
            ActorBase_804A5770* target = getActorManager_801F856C()->findActorBySerial_801F666C(getField_0x274());
            if (target != NULL) {
                if ((mDir_0x98 == 0 && target->mSpawnParam_0x90 == 3) || (mDir_0x98 != 0 && target->mSpawnParam_0x90 == 2)) {
                    field_0x23c = 0;
                    target->field_0x94 = 1;
                    mState = 10;
                    break;
                }
            }
        }
        // fall through
    case 13:
        if (field_0x234 == 0) {
            field_0x234 = 4;
            if (field_0x26c < 13) {
                field_0x26c++;
                if (mState == 9 && field_0x26c == 13 && lbl_80539F98 > 0) {
                    field_0x238 = 20;
                }
            }
        }
        if (field_0x26c >= 13) {
            if (field_0x238 == 0) {
                zeroVec_801546BC(&mVel_0x3c);
                zeroVec_801546BC(&field_0x27c);
                field_0x24c = -1;
                if (lbl_80539F98 <= 0) {
                    field_0x24c = 1;
                }
                field_0x234 = 0;
                field_0x308 = 500.0f;
                if (mDir_0x98 == 0) {
                    field_0x27c.x = 6.0f;
                } else {
                    field_0x27c.x = -6.0f;
                }
                field_0x240 = 200;
                field_0x25c = 0;
                field_0x238 = 10;
                mState = 3;
            } else if (lbl_80539F98 <= 0 && checkPlayerAttacks_801F2FAC()) {
                zeroVec_801546BC(&mVel_0x3c);
                zeroVec_801546BC(&field_0x27c);
                lbl_80539F9C -= 10000 - mLife;
                if (lbl_80539F9C > 0) {
                    field_0x23c = 0;
                    if (mEmitter318[0] != NULL) {
                        invalidateEmitter_8017EAB4(mEmitter318[0]);
                        mEmitter318[0] = NULL;
                    }
                    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x164, 0, 0, NULL, NULL, true, 1.0f);
                    startSound_801F0E34(0x40033, 0);
                    mState = 8;
                } else {
                    mState = 14;
                }
            }
        }
        break;
    case 10:
        zeroVec_801546BC(&field_0x27c);
        zeroVec_801546BC(&mVel_0x3c);
        if (mEmitter318[0] != NULL) {
            invalidateEmitter_8017EAB4(mEmitter318[0]);
            mEmitter318[0] = NULL;
        }
        field_0x234 = 0;
        field_0x24c = 0;
        field_0x250 = 0;
        field_0x26c = 12;
        startSound_801F0E34(0x40034, 0);
        mState = 11;
        // fall through
    case 11:
        if (getField_0x274() < 0) {
            mState = 13;
        } else {
            ActorBase_804A5770* target = getActorManager_801F856C()->findActorBySerial_801F666C(getField_0x274());
            if (target == NULL) {
                mState = 13;
            } else {
                s32 dirInv = mDir_0x98 ^ 1;
                JGeometry::TVec3f pos;
                fn_80182674(&pos, &target->mPos);
                if (mDir_0x98 != 0) {
                    pos.x += 20.0f;
                } else {
                    pos.x -= 20.0f;
                }
                pos.y += 16.0f;
                pos.z += 10.0f;
                addCalc2_801F71A4(&mPos.x, pos.x, 1.0f, 5.0f);
                addCalc2_801F71A4(&mPos.y, pos.y, 1.0f, 5.0f);
                addCalc2_801F71A4(&mPos.z, pos.z, 1.0f, 5.0f);
                if (std::fabsf(mPos.x - pos.x) < 2.0f && std::fabsf(mPos.z - pos.z) < 1.0f) {
                    fn_80182674(&pos, &target->mPos);
                    getGameView_802D6A9C()->fn_802D79E8(mLayer_0x4, 4.0f, 0.0f, false);
                    for (s32 i = 0; i < 30; i++) {
                        s32 serial = getActorManager_801F856C()->spawnActor_801F9484('GROK', mLayer_0x4, &pos, 6, -1, -1);
                        if (serial >= 0) {
                            HelmarocKing_804A1630* piece = static_cast<HelmarocKing_804A1630*>(getActorManager_801F856C()->findActorBySerial_801F666C(serial));
                            if (piece != NULL) {
                                s16 angle = dirToAngle_801F6874(dirInv);
                                angle += (s32)(12288.0f - 24576.0f * randFloat_80154744());
                                f32 sinVal = sinShort_801544FC(angle);
                                f32 cosVal = cosShort_801544E4(angle);
                                JGeometry::TVec3f vel;
                                vel.x = sinVal * (3.0f * randFloat_80154744() + 2.0f);
                                vel.y = cosVal * (3.0f * randFloat_80154744() + 2.0f);
                                vel.z = 8.0f * randFloat_80154744() + 2.0f;
                                fn_80182674(&piece->field_0x27c, &vel);
                                piece->setVel_8017EAF8(vel);
                            }
                        }
                    }
                    if (target->mSpawnParam_0x90 == 2) {
                        lbl_8053AB70 = 4;
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x15E, 1, 2, NULL, NULL, true, 1.0f);
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x15F, 1, 2, NULL, NULL, true, 1.0f);
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x160, 1, 2, NULL, NULL, true, 1.0f);
                    }
                    if (target->mSpawnParam_0x90 == 3) {
                        lbl_8053AB70 = 5;
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x161, 1, 2, NULL, NULL, true, 1.0f);
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x162, 1, 2, NULL, NULL, true, 1.0f);
                        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x163, 1, 2, NULL, NULL, true, 1.0f);
                    }
                    field_0x258 = lbl_80539F98;
                    startSound_801F0E34(0x30001, 0);
                    mState = 12;
                }
            }
        }
        break;
    case 12:
        if (field_0x258 != lbl_80539F98) {
            field_0x258 = lbl_80539F98;
            fn_801544D0(20);
        }
        if (lbl_8053AB70 < 0) {
            zeroVec_801546BC(&mVel_0x3c);
            zeroVec_801546BC(&field_0x27c);
            field_0x26c = 0;
            field_0x234 = 0;
            field_0x238 = 0;
            startSound_801F0E34(0x40039, 0);
            lbl_8053AB70 = 0;
            mState = 13;
        } else if (field_0x234 == 0) {
            field_0x24c++;
            field_0x24c &= 1;
            if (getField_0x24c() == 0) {
                field_0x26c = 12;
            } else {
                field_0x26c = 13;
            }
            field_0x234 = 8;
        }
        break;
    case 14:
        field_0x308 = 80.0f;
        field_0x26c = 0;
        field_0x234 = 0;
        field_0x238 = 0;
        field_0x24c = 0;
        field_0x234 = 4;
        field_0x314 = 1.0f;
        mState = 15;
        // fall through
    case 15:
        if (field_0x234 == 0 && field_0x26c < 13) {
            field_0x234 = 4;
            field_0x26c++;
            if (field_0x26c == 6) {
                field_0x234 = 280;
                die_0x24();
            } else if (field_0x26c == 7) {
                field_0x308 = 0.0f;
                field_0x314 = 0.1f;
            }
        }
        addCalc2_801F71A4(&mPos.x, field_0x288.x, field_0x314, 10.0f);
        addCalc2_801F71A4(&mPos.y, field_0x288.y, field_0x314, 10.0f);
        addCalc2_801F71A4(&mPos.z, field_0x308, field_0x314, 10.0f);
        break;
    case 16:
        if (lbl_8053AB74 == 1) {
            mAlive = false;
            break;
        }
        if (lbl_80539F98 <= 0) {
            setBox_80154590(&mBox, -8.0f, -8.0f, 8.0f, 8.0f);
            setBox_80154590(&mBox2, -8.0f, -8.0f, 8.0f, 8.0f);
            field_0xb0 = 0x9000000;
            field_0x274 = -1;
        }
        if (field_0x254 == 0) {
            if (lbl_80539F98 <= 0) {
                damagePlayersInBox_801F2B7C(mParamAtcp_0x114, -1, 6);
            }
        } else if (lbl_80539F98 > 0) {
            field_0x274 = findOverlappingActor_801F2718('GROK');
            if (getField_0x274() >= 0) {
                ActorBase_804A5770* target = getActorManager_801F856C()->findActorBySerial_801F666C(getField_0x274());
                if (target != NULL && target->mSpawnParam_0x90 != 2 && target->mSpawnParam_0x90 != 3) {
                    field_0x274 = -1;
                }
            }
        }
        break;
    case 17:
        if (lbl_80539F98 <= 0) {
            mAlive = false;
            break;
        }
        mPos.x = field_0x288.x + lbl_804A13E0[mDir_0x98][0];
        mPos.y = field_0x288.y + lbl_804A13E0[mDir_0x98][1];
        if (lbl_8053AB70 == mSpawnParam_0x90) {
            field_0x238 = 1000;
            if (gGameRoot_8053AAF8->getPlayerCount_80138A30() > 1) {
                field_0x238 = 240;
            }
            field_0xb0 = 0x9040304;
            getGameView_802D6A9C()->fn_802D79E8(mLayer_0x4, 4.0f, 0.0f, false);
            field_0x26c = 0;
            field_0x234 = 0;
            field_0x24c = 0;
            field_0x254 = 0;
            field_0x250 = -1;
            mState = 18;
        }
        break;
    case 18: {
        if (field_0x238 == 0) {
            field_0x234 = 2;
            mState = 20;
            break;
        }
        if (field_0x234 == 0) {
            field_0x234 = lbl_804A1420[0];
            field_0x26c = lbl_804A1400[mDir_0x98 * 4 + getField_0x24c()];
            field_0x24c++;
            field_0x24c &= 3;
        }
        fn_8017EC38(&box40, &mBox2);
        addVec2_80154558(&box40.i, &pos1c);
        addVec2_80154558(&box40.f, &pos1c);
        bool hit = false;
        if (checkActorHit_801F2DB4('HBMB', 'NULL', NULL)) {
            if (mLife != 10000) {
                hit = true;
            }
        } else if (fn_801A4F5C(mSerial, &box40, &pos1c) != 0) {
            hit = true;
        }
        if (!hit) {
            break;
        }
        zeroVec_801546BC(&mVel_0x3c);
        s32 count = 2;
        lbl_80539F98--;
        field_0x254++;
        if (lbl_80539F98 <= 0) {
            lbl_80539F98 = 0;
            count = 4;
            startSound_801F0E34(0x40038, 0);
        } else {
            startSound_801F0E34(0x40033, 0);
        }
        for (s32 i = 0; i < count; i++) {
            JGeometry::TVec3f spawnPos;
            fn_80182674(&spawnPos, &mPos);
            spawnPos.x += lbl_804A13F0[mDir_0x98][0];
            spawnPos.x += 4.0f - 8.0f * randFloat_80154744();
            spawnPos.y += lbl_804A13F0[mDir_0x98][1];
            spawnPos.y += 4.0f - 8.0f * randFloat_80154744();
            s32 serial = getActorManager_801F856C()->spawnActor_801F9484('GROK', mLayer_0x4, &spawnPos, 10, -1, -1);
            if (serial >= 0) {
                ActorBase_804A5770* piece = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (piece != NULL) {
                    dirToAngle_801F6874(mDir_0x98);
                    JGeometry::TVec3f vel;
                    vel.x = randFloat_80154744();
                    if (mDir_0x98 == 1) {
                        vel.x *= -1.0f;
                    }
                    vel.y = -(1.0f + randFloat_80154744());
                    vel.z = 0.0f;
                    piece->setVel_8017EAF8(vel);
                    piece->mDir_0x98 = mDir_0x98;
                }
            }
        }
        field_0x26c = 0;
        field_0x234 = 0;
        field_0x24c = 0;
        field_0x250 = -2;
        mState = 19;
        // fall through
    }
    case 19:
        if (field_0x234 == 0) {
            field_0x234 = lbl_80539FB0[0];
            field_0x26c = lbl_804A1430[mDir_0x98 * 2 + getField_0x24c()];
            field_0x24c++;
            field_0x24c &= 1;
            if (getField_0x24c() == 0) {
                if (lbl_80539F98 <= 0) {
                    field_0x234 = 100;
                    s32 serial = getActorManager_801F856C()->spawnActor_801F9484('GROK', mLayer_0x4, &mPos, 9, -1, -1);
                    if (serial >= 0) {
                        ActorBase_804A5770* piece = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                        if (piece != NULL) {
                            piece->mDir_0x98 = mDir_0x98;
                        }
                    }
                    field_0x26c = lbl_80539FA8[mDir_0x98];
                    mState = 20;
                } else if (field_0x254 >= 4) {
                    field_0x234 = 2;
                    mState = 20;
                } else {
                    mState = 18;
                }
            }
        }
        break;
    case 20:
        if (field_0x234 == 1) {
            for (s32 i = 0; i < 30; i++) {
                JGeometry::TVec3f spawnPos;
            fn_80182674(&spawnPos, &mPos);
                spawnPos.x += 4.0f - 8.0f * randFloat_80154744();
                spawnPos.y += lbl_804A13F0[mDir_0x98][1];
                spawnPos.y += 16.0f - 32.0f * randFloat_80154744();
                s32 serial = getActorManager_801F856C()->spawnActor_801F9484('GROK', mLayer_0x4, &spawnPos, 8, -1, -1);
                if (serial >= 0) {
                    ActorBase_804A5770* piece = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                    if (piece != NULL) {
                        JGeometry::TVec3f vel;
                        vel.x = 1.0f + randFloat_80154744();
                        if (mDir_0x98 == 1) {
                            vel.x *= -1.0f;
                        }
                        vel.y = -(3.0f * randFloat_80154744() + 3.0f);
                        vel.z = 0.0f;
                        piece->setVel_8017EAF8(vel);
                        piece->mDir_0x98 = mDir_0x98;
                    }
                }
            }
            getGameView_802D6A9C()->fn_802D79E8(mLayer_0x4, 4.0f, 0.0f, false);
        }
        if (field_0x234 == 0) {
            f32 offset = 80.0f;
            if (mDir_0x98 == 0) {
                offset = -80.0f;
            }
            addCalc2_801F71A4(&mPos.x, field_0x288.x + offset, 1.0f, 10.0f);
            if (std::fabsf(mPos.x - (field_0x288.x + offset)) < 1.0f) {
                lbl_8053AB70 = field_0x250;
                mState = 17;
            }
        }
        break;
    case 21:
        mVel_0x3c.z -= 1.0f;
        if (mPos.z < 0.0f) {
            mPos.z = 0.0f;
            mVel_0x3c.x *= 0.5f;
            mVel_0x3c.y *= 0.5f;
            mVel_0x3c.z = 0.5f * field_0x27c.z;
            if (field_0x250 == 0) {
                field_0x250 = 1;
                field_0x238 = (s32)(10.0f * randFloat_80154744()) + 10;
            }
        }
        if (field_0x238 != 0) {
            addCalc2_801F71A4(&field_0x310, 255.0f, 0.3f, 10.0f);
        }
        if (field_0x238 == 1) {
            mAlive = false;
        }
        break;
    case 22:
        break;
    case 23:
        if (dir >= 0 && dist <= 64.0f) {
            mPos.x = viewBox->i.x - 64.0f;
            mPos.y = getPlayerPos_8023E724(player)->y;
            mDir_0x98 = 0;
            field_0x27c.x = 4.0f;
            mState = 24;
        }
        break;
    case 24:
        if (field_0x234 == 0) {
            field_0x234 = 4;
            field_0x26c++;
            if (field_0x26c > 13) {
                field_0x26c = 0;
                startSound_801F0E34(0x40030, 0);
            }
        }
        if (viewBox->f.x < mPos.x) {
            mAlive = false;
        }
        break;
    case 25:
        if (mSpawnParam_0x90 == 9) {
            if (getField_0x24c() != 0) {
                if (mDir_0x98 == 0) {
                    mPos.x = 20.0f + field_0x288.x;
                    field_0x26c = 0x16;
                } else {
                    mPos.x = field_0x288.x - 20.0f;
                    field_0x26c = 0x17;
                }
                field_0x24c = 0;
            }
            if (field_0x234 != 0) {
                if (field_0x234 == 1) {
                    mVel_0x3c.x = 2.0f;
                    if (mDir_0x98 == 1) {
                        mVel_0x3c.x *= -1.0f;
                    }
                }
                break;
            }
        }
        mVel_0x3c.y += 0.25f;
        if (sweepMapBox_801F2618(NULL, false)) {
            if (field_0x250 == 0) {
                field_0x250 = 1;
                mVel_0x3c.y = -(1.0f + randFloat_80154744());
            } else {
                mAlive = false;
            }
        }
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
    if (field_0x248 > 0) {
        field_0x248--;
    }
}

// 0x8017EF98.
void HelmarocKing_804A1630::draw() {
    SpriteParams_801F5AE0 params;
    Mtx mtx;
    JGeometry::TVec3f saved(mPos);
    mtx[0][3] = 0.0f;
    mtx[1][3] = 0.0f;
    mtx[2][3] = 0.0f;
    if (mState == 0 || mState == 1 || mState == 0x17 || mSpawnParam_0x90 == 1) {
        return;
    }
    if (mSpawnParam_0x90 == 2 || mSpawnParam_0x90 == 3) {
        if (field_0x94 == 0) {
            return;
        }
        JGeometry::TVec3f rot(0.0f, 0.0f, 0.0f);
        f32 x = -16.0f;
        setRotScaleMtx(mtx, 1.0f, rot);
        if (mSpawnParam_0x90 == 3) {
            x = 16.0f;
            setRotScaleMtx3(mtx, rot, -1.0f, 1.0f, 1.0f);
        }
        params.mMtx = mtx;
        void* res = getBossArchiveResource_804032E8('GROC', "geki_ana.bti");
        params.field_0x1d = -2;
        params.field_0x1c = 1;
        drawSpriteRes_801EFD34(res, &params, -1, x, -6.0f, 0.0f);
        return;
    }
    if (viewLayerFlag(mLayer_0x4)) {
        if (mSpawnParam_0x90 == 8) {
            if (field_0x250 == 0 || !(field_0x24c & 2)) {
                showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, field_0x26c + 0x192, 0, 2, -1, true, 0, 0);
            }
            return;
        }
        if (mSpawnParam_0x90 == 4 || mSpawnParam_0x90 == 5) {
            if (lbl_8053AB70 == getField_0x90()) {
                fn_80307AC8(mSerial, mLayer_0x4, &mPos, field_0x26c + 0x29, 0, 0, -1);
            }
            return;
        }
        if (mSpawnParam_0x90 == 10) {
            if (field_0x250 == 0 || !(field_0x24c & 2)) {
                showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, field_0x26c + 0x192, 0, 2, -1, true, 0, 0);
            }
            return;
        }
        if (mSpawnParam_0x90 == 9) {
            if (field_0x250 == 0 || !(field_0x24c & 2)) {
                showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, field_0x26c + 0x192, 0, 2, -1, true, 0, 0);
                mPos.x = saved.x;
                mPos.y = saved.y;
                mPos.z = saved.z;
            }
            return;
        }
    }
    if (mSpawnParam_0x90 == 6) {
        params.field_0x1c = 1;
        params.field_0x1d = 2;
        f32 scale = field_0x30c;
        mtx[0][0] = scale;
        mtx[0][1] = 0.0f;
        mtx[0][2] = 0.0f;
        mtx[1][0] = 0.0f;
        mtx[1][1] = scale;
        mtx[1][2] = 0.0f;
        mtx[2][0] = 0.0f;
        mtx[2][1] = 0.0f;
        mtx[2][2] = scale;
        params.field_0x10.a = field_0x310;
        params.mMtx = mtx;
        drawSprite_801F06F0("enemy_gc_sob.bin", 0xB1, &params, -1, 1.0f, 1.0f);
        return;
    }
    JGeometry::TVec3f rot(0.0f, 0.0f, 0.0f);
    s32 anim = field_0x26c;
    s32 frame = anim;
    if (lbl_80539F98 <= 0) {
        frame = anim + 0xE;
    }
    void* res;
    f32 offset;
    if (mState != 9 && mState != 15) {
        if (mState == 12) {
            if (anim == 12) {
                frame = 0x1C;
            } else if (anim == 13) {
                frame = 0x1D;
            }
        }
        res = getBossArchiveResource_804032E8('GROC', lbl_804A1460[frame]);
        offset = lbl_804A14D8[frame];
    } else {
        res = getBossArchiveResource_804032E8('GROC', lbl_804A1550[frame]);
        offset = lbl_804A15C0[frame];
    }
    setRotScaleMtx(mtx, 1.0f, rot);
    if (mDir_0x98 == 0) {
        setRotScaleMtx3(mtx, rot, -1.0f, 1.0f, 1.0f);
    }
    params.mMtx = mtx;
    params.field_0x10.r = 0;
    params.field_0x10.g = 0;
    params.field_0x10.b = 0;
    params.field_0x10.a = 100;
    mPos.z = 0.0f;
    params.field_0x1d = -1;
    params.field_0x1c = 1;
    drawSpriteRes_801EFD34(res, &params, -1, 0.0f, -8.0f + offset, 0.0f);
    mPos.x = saved.x;
    mPos.y = saved.y;
    mPos.z = saved.z;
    params.field_0x10.r = 0xFF;
    params.field_0x10.g = 0xFF;
    params.field_0x10.b = 0xFF;
    params.field_0x10.a = 0xFF;
    setRotScaleMtx(mtx, 1.0f, rot);
    anim = field_0x26c;
    frame = anim;
    if (lbl_80539F98 <= 0) {
        frame = anim + 0xE;
    }
    if (mState != 9 && mState != 15) {
        if (mState == 12) {
            if (anim == 12) {
                frame = 0x1C;
            } else if (anim == 13) {
                frame = 0x1D;
            }
        }
        res = getBossArchiveResource_804032E8('GROC', lbl_804A1460[frame]);
        offset = lbl_804A14D8[frame];
    } else {
        res = getBossArchiveResource_804032E8('GROC', lbl_804A1550[frame]);
        offset = lbl_804A15C0[frame];
    }
    params.field_0x1d = 1;
    if (mState != 15) {
        params.field_0x1f = 0;
    } else {
        params.field_0x1d = 0;
    }
    if (mDir_0x98 == 0) {
        setRotScaleMtx3(mtx, rot, -1.0f, 1.0f, 1.0f);
    }
    params.mMtx = mtx;
    if (lbl_80539F98 <= 0) {
        params.field_0x30 = 0x11;
    }
    drawSpriteRes_801EFD34(res, &params, -1, 0.0f, -8.0f + offset, 0.0f);
}

void HelmarocKing_804A1630::die_0x24() {
    startSound_801F0E34(0x40038, 0);
    startBossDeath_0x28(2, 0.0f, -24.0f);
}
