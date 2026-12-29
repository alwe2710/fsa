#include "game/GameAudio.h"
#include "game/Effect.h"
#include "game/GameGlobals.h"
#include "game/Player.h"
#include "game/Message.h"
#include "game/GameState.h"
#include "game/Camera.h"
#include "game/ActorManager.h"
#include "game/PlayerBit.h"
#include "game/act/act_tingle_803D9944.h"

void Tingle_804B0478::init() {
    mBox.i.x = -1280.0f;
    mBox.i.y = -1280.0f;
    mBox.f.x = 1280.0f;
    mBox.f.y = 1280.0f;
    mMapBox_0x80.i.x = -8.0f;
    mMapBox_0x80.i.y = -8.0f;
    mMapBox_0x80.f.x = 8.0f;
    mMapBox_0x80.f.y = 8.0f;
    field_0x240 = 0;
    field_0x244 = 0;
    field_0x248 = 0;
    field_0x234 = 0;
    field_0x238 = 0;
    field_0x23c = 0;
    field_0x24c = 0;
    field_0x250 = 1;
    mEmitters[0] = NULL;
    mEmitters[1] = NULL;
    mEmitters[2] = NULL;
    mEmitters[3] = NULL;
    field_0x251 = 0;
    mUpdateWhilePaused_0x11f = 1;
    if (getField_0x90() == 0) {
        s32 player = getRepresentativePlayer_8022EA0C(0);
        if (player >= 0) {
            getPlayerLayer_8023DE58(player); // the original discards this first result
            const JGeometry::TVec3f* p = getPlayerPos_8023E724(player);
            mPos.x = p->x;
            mPos.y = p->y;
            mPos.z = p->z;
            mPos.y += 16.0f;
            mLayer_0x4 = getPlayerLayer_8023DE58(player);
        }
    }
    for (int i = 0; i < 4; i++) {
        const JGeometry::TVec3f* p = getPlayerPos_8023E724(i);
        field_0x260[i].x = p->x;
        field_0x260[i].y = p->y;
        field_0x260[i].z = p->z;
        field_0x260[i].y += 16.0f;
    }
    field_0x254.x = mPos.x;
    field_0x254.y = mPos.y;
    field_0x254.z = mPos.z;
    if (getField_0x90() == 0) {
        field_0x248 = 1;
        mState = 0;
    } else {
        mState = 5;
    }
}

Tingle_804B0478::~Tingle_804B0478() {
    for (int i = 0; i < 4; i++) {
        releaseEmitter_801EE434(mEmitters[i]);
    }
}

// Frame tables of update's states 7 to 10.
s32 lbl_804B03E8[3] = {10, 11, 12};
s32 lbl_804B03F4[3] = {13, 14, 15};
s32 lbl_804B0400[8] = {16, 17, 18, 19, 20, 21, 22, 23};
s32 lbl_804B0420[9] = {0, 2, 3, 4, 5, 6, 7, 8, 9};
s32 lbl_804B0444[10] = {0x20, 2, 2, 2, 2, 2, 2, 2, 2, 0x20};
u16 lbl_804B046C[6] = {0x3A7, 0x3A8, 0x3A9, 0x3AA, 0x3AB, 0};
s32 lbl_8053A210[2] = {0, 1}; // state 5

// FIXME(shotgun): 99.55 %, missing/extra; behaviour drift.
void Tingle_804B0478::update() {
    s32 i;
    switch (mState) {
    case 0:
        if (field_0x240 < 60) {
            field_0x240++;
        } else {
            field_0x240 = 0;
            field_0x244 = -1;
            field_0x248 = 0;
            for (s32 i = 0; i < 4; i++) {
                if (getPlayerLayer_8023DE58(i) < 8) {
                    u16 id = 0x3ae;
                    if (fn_80237060(0) == 2) {
                        id = 0x3af;
                    }
                    spawnEmitter_8013CC50(getPlayerLayer_8023DE58(i), getPlayerPos_8023E724(i), id, 1, 1, NULL, NULL, true, 1.0f);
                    id = 0x3ac;
                    if (fn_80237060(0) == 2) {
                        id = 0x3ad;
                    }
                    mEmitters[i] = spawnEmitter_8013CC50(getPlayerLayer_8023DE58(i), getPlayerPos_8023E724(i), id, 1, 1, NULL, NULL, true, 1.0f);
                }
            }
            field_0x238 = 60;
            mState = 1;
        }
        break;
    case 1: {
        gGameRoot2_8053AB10->field_0x24->mSkipUpdate_0x17d = 1;
        // the original nests two loops over the same counter
        for (i = 0; i < 4; i++) {
            for (i = 0; i < 4; i++) {
                addCalc2_801F71A4(&field_0x260[i].y, getPlayerPos_8023E724(i)->y, 0.3f, 1.0f);
            }
        }
        if (field_0x238 == 0) {
            for (i = 0; i < 4; i++) {
                if (getPlayerLayer_8023DE58(i) >= 8) {
                    const JGeometry::TVec3f* p = getPlayerPos_8023E724(i);
                    field_0x260[i].x = p->x;
                    field_0x260[i].y = p->y;
                    field_0x260[i].z = p->z;
                }
            }
            JGeometry::TVec3f pos;
            JGeometry::TBox2f box = mBox;
            box.i.x += mPos.x;
            box.i.y += mPos.y;
            box.f.x += mPos.x;
            box.f.y += mPos.y;
            fn_8022FEB8(&box, getField_0x4(), mSerial, false, false);
            field_0x244 = fn_8022FD8C(mSerial);
            if (field_0x244 >= 0) {
                if (fn_8038BD08(field_0x244, 0x406, getField_0x4(), pos, 0x28)) {
                    mState = 2;
                }
            }
        }
        break;
    }
    case 2:
        gGameRoot2_8053AB10->field_0x24->mSkipUpdate_0x17d = 1;
        if (fn_80388CAC(field_0x244, mSerial)) {
            if (gGameRoot_8053AAF8->getPlayerCount_80138A30() == 1) {
                startSound_801F0E34(0x5006c, 0);
            }
            fn_80384C58(field_0x244, mSerial);
            field_0x238 = 0x15e;
            field_0x23c = 0x5a;
            for (s32 i = 0; i < 4; i++) {
                if (isPlayerBitSet(gGameRoot_8053AAF8, i) == 1) {
                    if (getPlayerLife_80237774(i) < getPlayerMaxLife_80237810(i) - 4) {
                        healPlayerGroup_80236554(i, getPlayerMaxLife_80237810(i) - getPlayerLife_80237774(i) - 4, true);
                    }
                }
            }
            mState = 3;
        }
        break;
    case 3:
        gGameRoot2_8053AB10->field_0x24->mSkipUpdate_0x17d = 1;
        if (field_0x23c == 30 && gGameRoot_8053AAF8->getPlayerCount_80138A30() > 1) {
            startSound_801F0E34(0x5006c, 0);
        }
        if (field_0x23c == 0) {
            for (s32 i = 0; i < 4; i++) {
                if (mEmitters[i] != NULL) {
                    mEmitters[i]->becomeInvalidEmitter();
                    mEmitters[i] = NULL;
                }
            }
            field_0x248 = 1;
        }
        if (field_0x238 == 0x15c) {
            field_0x251 = 1;
        }
        if (field_0x238 == 0) {
            field_0x238 = 0x46;
            lbl_8053AAA0 = 1;
            lbl_8053AB98 = 1;
            lbl_8053ABE8 = 1;
            mState = 4;
        }
        break;
    case 4:
        gGameRoot2_8053AB10->field_0x24->mSkipUpdate_0x17d = 1;
        if (field_0x238 == 0) {
            lbl_8053AEC8->field_0x59 = field_0x250;
            field_0x250 = 0xff;
            if (lbl_80529DEC.field_0x24f != 0) {
                lbl_80529DEC.field_0x24f--;
            } else {
                lbl_80529DEC.field_0x24f = 0;
            }
            lbl_8053AED0->requestMessage_8043D67C(0x33a, 0, lbl_80529DEC.field_0x24f);
            mAlive = false;
        }
        break;
    case 5:
        field_0x244++;
        if (field_0x244 == 2) {
            field_0x251 = 1;
        }
        if (field_0x234 == 0) {
            field_0x24c = lbl_8053A210[field_0x240];
            field_0x240++;
            field_0x240 = 1;
            if (field_0x240 == 0) {
                field_0x234 = 2;
            } else {
                field_0x234 = 4;
            }
        }
        if (field_0x244 >= 10) {
            mState = 6;
        }
        break;
    case 6:
        field_0x234 = 0;
        field_0x240 = 0;
        mState = 7;
        // fall through
    case 7:
        field_0x244++;
        if (field_0x234 == 0) {
            field_0x24c = lbl_804B03E8[field_0x240];
            field_0x240++;
            field_0x234 = 2;
            if (field_0x240 > 2) {
                field_0x240 = 0;
                mState = 8;
            }
        }
        break;
    case 8:
        field_0x244++;
        if (field_0x234 == 0) {
            field_0x24c = lbl_804B03F4[field_0x240];
            field_0x240++;
            field_0x234 = 2;
            if (field_0x240 > 2) {
                field_0x240 = 0;
            }
        }
        if (field_0x244 >= 300) {
            field_0x240 = 0;
            mState = 9;
        }
        break;
    case 9:
        field_0x244++;
        if (field_0x234 == 0) {
            field_0x24c = lbl_804B0400[field_0x240];
            field_0x240++;
            field_0x234 = 2;
            if (field_0x240 > 7) {
                field_0x240 = 7;
            }
        }
        if (field_0x244 >= 0x15e) {
            field_0x240 = 0;
            field_0x234 = 0;
            mState = 10;
        }
        break;
    case 10:
        if (field_0x234 == 0) {
            field_0x24c = lbl_804B0420[field_0x240];
            field_0x234 = lbl_804B0444[field_0x240];
            field_0x240++;
            if (field_0x240 > 9) {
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
}

// FIXME(shotgun): 99.55 %, regalloc: the field_0x260 pointer and id swap r30/r31; behaviour clean.
void Tingle_804B0478::draw() {
    if (field_0x248 != 0) {
        return;
    }
    s32 id;
    s32 base = 0x34c;
    if (fn_80237060(0) >= 2) {
        base = 0x364;
    }
    if (getField_0x90() == 0) {
        f32 x = mPos.x;
        f32 y = mPos.y;
        f32 z = mPos.z;
        for (int i = 0; i < 4; i++) {
            if (getPlayerLayer_8023DE58(i) >= 8) {
                mPos.x = field_0x260[i].x;
                mPos.y = field_0x260[i].y;
                mPos.z = field_0x260[i].z;
                id = base + field_0x24c;
                s32 layer = getPlayerLayer_8023DE58(i);
                showGbaSprite_803075AC(i - 0x22b, layer, &mPos, id, false, 2, -1, true, 0, 1);
            }
        }
        mPos.x = x;
        mPos.y = y;
        mPos.z = z;
    } else {
        showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, base + field_0x24c, false, 2, -1, true, 0, 1);
    }
}
