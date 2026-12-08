#include "game/GameAudio.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/Map.h"
#include "game/ActorManager.h"
#include "JSystem/JMath/JMath.h"
#include "game/act/act_octorok_rock.h"

// .data: the four facing directions' step order (lbl_8049F548), and the
// frame table indexed by facing * 8 + step (lbl_8049F558).
static s32 lbl_8049F548[4] = {0, 2, 1, 3};
static s32 lbl_8049F558[32] = {
    8,  9,  8,  9,  4,  8,  4,  0,  //
    10, 11, 10, 11, 5,  11, 5,  0,  //
    12, 13, 12, 13, 6,  12, 6,  0,  //
    14, 15, 14, 15, 7,  14, 7,  0,  //
};

void OctorokRock_8049F5D8::init() {
    mBox.set(-2.0f, -2.0f, 2.0f, 2.0f);
    mMapBox_0x80.set(-2.0f, -2.0f, 2.0f, 2.0f);
    field_0x240 = 0;
    field_0x244 = 0;
    field_0x234[0] = 0;
    field_0x234[1] = 0;
    field_0x234[2] = 0;
    field_0x250 = 0;
    field_0x234[0] = 300;
    mDir_0x98 = 0;
    field_0x24c = 0;
    field_0x248 = 0xFF;
    s32 mode = mSpawnParam_0x90;
    if (mode == 3) {
        mBox.set(-6.0f, -6.0f, 6.0f, 6.0f);
        mMapBox_0x80.set(-6.0f, -6.0f, 6.0f, 6.0f);
    }
    switch (mSpawnParam_0x90) {
    case 5:
        field_0x234[0] = 10000;
        field_0x234[2] = 300;
        // fall through
    case 1:
        field_0xb0 = 6;
        break;
    case 2:
        field_0x234[1] = 3;
        mPos.z = 8.0f;
        field_0xb0 = 7;
        break;
    }
    field_0x230 = 0;
}

// Same shape as act_bombchu's isBlocked_0x4C (the blocking tile codes as a != chain, the 0x25 /
// 0x26 results narrowed as bytes).
bool OctorokRock_8049F5D8::isBlocked_0x4C(s32 layer, const JGeometry::TVec3f* pos) {
    s32 serial = mSerial;
    CollisionBoxes_8020D58C* boxes = fn_8020D58C();
    if (boxes->mLists[boxes->field_0x1].containsPointOfOther_8020D6AC(layer, pos, serial, NULL)) {
        return true;
    }
    s32 tile = getTileCollisionCode_8022461C(pos, layer);
    s32 code = getRawTile_80226850(pos, layer);
    if (code == 0x230 || code == 0x231) {
        return false;
    }
    if (tile != 0 && tile != 4 && tile != 5 && tile != 6 && tile != 7 && tile != 2 &&
        tile != 3 && tile != 0x50 && tile != 0xE && tile != 0xC && tile != 0x27 &&
        tile != 0x28 && tile != 0x29 && tile != 0x2A && tile != 0x2B && tile != 0x2C &&
        tile != 0x2D && tile != 0x2E && tile != 0x2F && tile != 0x20 && tile != 0xD &&
        tile != 0x39 && tile != 0x3A && tile != 0x3B && tile != 0x4C && tile != 0x4D &&
        tile != 0x4E && tile != 0x4F && tile != 0x24) {
        if (code == 0x3A || code == 0x3D) {
            return false;
        }
        if (tile == 0x25) {
            return (u8)(getGameView_802D6A9C()->field_0x171 == 0);
        }
        if (tile == 0x26) {
            return (u8)(getGameView_802D6A9C()->field_0x171 == 1);
        }
        if (tile != 0x22 || getGameView_802D6A9C()->field_0x170 == 1) {
            return true;
        }
    }
    return false;
}

// FIXME: 99.92 %, regalloc-only; behaviour clean.
void OctorokRock_8049F5D8::update() {
    s32 facing;
    u8 blocked = 0;
    mPos += mVel_0x3c;
    facing = mDir_0x98;
    switch (field_0x230) {
    case 0:
        if (field_0x234[2] == 0) {
            if (getField_0x90() == 5) {
                mAlive = false;
                break;
            }
            blocked = sweepMapBox_801F2618(NULL, false);
        }
        if (mSpawnParam_0x90 == 2 || mSpawnParam_0x90 == 3) {
            facing = -1;
        }
        if (fn_801F2A10(-1, facing, true, true)) {
            field_0x230 = 1;
            break;
        }
        if (!blocked && !damagePlayersInBox_801F2B7C(mParamAtcp_0x114, -1, true)) {
            break;
        }
        if ((getField_0x90() != 1 && getField_0x90() != 5) || !blocked) {
            if (!blocked) {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x24A, 0, 1, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x24B, 0, 1, NULL, NULL, true, 1.0f);
            } else {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x339, 0, 1, NULL, NULL, true, 1.0f);
            }
            mAlive = false;
        } else {
            startSound_801F0E34(0x30000, 0);
            mVel_0x3c.x = 0.0f;
            mVel_0x3c.y = 0.0f;
            mVel_0x3c.z = 0.0f;
            field_0x240 = 0;
            field_0x234[0] = 0;
            field_0x230 = 3;
        }
        break;
    case 1:
        startSound_801F0E34(0x400D1, 0);
        if (mSpawnParam_0x90 == 1) {
            field_0x234[1] = 100;
            switch (mDir_0x98) {
            case 0:
                field_0x240 = 3;
                break;
            case 1:
                field_0x240 = 1;
                break;
            case 2:
                field_0x240 = 0;
                break;
            case 3:
                field_0x240 = 2;
                break;
            }
            mVel_0x3c.x *= -0.7f;
            mVel_0x3c.y *= -0.7f;
            mVel_0x3c.z = 5.0f;
        } else {
            mVel_0x3c.x *= -0.3f;
            mVel_0x3c.y *= -0.3f;
            mVel_0x3c.z = 3.0f;
        }
        mLife = 0;
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x117, 0, 1, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x118, 0, 1, NULL, NULL, true, 1.0f);
        field_0x230 = 2;
        break;
    case 2:
        if (mSpawnParam_0x90 == 1 && (field_0x234[1] & 1) == 0) {
            field_0x240++;
            field_0x240 &= 3;
            mDir_0x98 = lbl_8049F548[field_0x240];
        }
        field_0x248 -= 10;
        if (field_0x248 < 0) {
            field_0x248 = 0;
        }
        mVel_0x3c.z -= 0.3f;
        if (mPos.z < 0.0f) {
            mAlive = false;
        }
        break;
    case 3:
        if (field_0x234[0] == 0) {
            field_0x234[0] = 1;
            field_0x240 = field_0x240 + 1;
            if (field_0x240 == 6) {
                field_0x234[0] = 30;
            } else if (field_0x240 >= 7) {
                mAlive = false;
            }
        }
        break;
    case 4:
    case 5:
    case 6: {
        field_0xb0 = 0;
        s32 target = field_0x258;
        if (target >= 0) {
            ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(target);
            if (actor != NULL) {
                mPos.x = field_0x254 * JMASinShort(dirToAngle_801F6874(actor->mDir_0x98) - field_0x25c);
                mPos.y = field_0x254 * JMACosShort(dirToAngle_801F6874(actor->mDir_0x98) - field_0x25c);
                mPos.x += actor->mPos.x;
                mPos.y += actor->mPos.y;
                mPos.z = actor->mPos.z;
                f32 dx = mPos.x - actor->mPos.x;
                f32 dy = mPos.y - actor->mPos.y;
                f32 angle = JMath::atanTable_.atan2_(-dx, -dy) *
                            (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180());
                // Through s32 (fctiwz), then the u16 argument (clrlwi 16).
                mDir_0x98 = angleToDir_801F681C(static_cast<u16>(static_cast<s32>(angle)));
                if (field_0x240 < 6) {
                    field_0x240 = field_0x240 + 1;
                } else if (field_0x230 == 6) {
                    field_0x244 = field_0x244 + 1;
                    if (field_0x244 > 0x14) {
                        mAlive = false;
                    }
                }
                break;
            }
        }
        if (field_0x230 == 4) {
            getActorManager_801F856C()->spawnActorSimple_801F8544('RUPY', mLayer_0x4, &mPos, 1);
        }
        mAlive = false;
        break;
    }
    }
    for (s32 i = 0; i < 3; i++) {
        if (field_0x234[i] > 0) {
            field_0x234[i]--;
            if (field_0x230 == 0 && field_0x234[0] == 0) {
                mAlive = false;
            }
        }
    }
    switch (mSpawnParam_0x90) {
    case 2:
    case 4:
        if (field_0x234[1] == 0) {
            field_0x234[1] = 3;
            field_0x24c++;
            field_0x24c &= 3;
        }
        break;
    case 1:
    case 5:
        if (field_0x230 == 0 || field_0x230 == 2) {
            field_0x24c = mDir_0x98;
        } else {
            field_0x24c = lbl_8049F558[mDir_0x98 * 8 + field_0x240];
        }
        break;
    }
}

// FIXME: 94.51 %, scheduling+regalloc; behaviour clean.
void OctorokRock_8049F5D8::draw() {
    SpriteParams_801F5AE0 params;
    params.field_0x10.a = field_0x248;
    s32 state = mSpawnParam_0x90;
    switch (state) {
    case 0:
        if (mLayer_0x4 == 8) {
            GameView_804A9950* view = getGameView_802D6A9C();
            // Order of the box copy's loads and stores still differs.
            JGeometry::TBox2f box;
            box = view->mVisibleBox;
            JGeometry::TVec3f pos(mPos.x, mPos.y, mPos.z);
            pos.x += box.i.x;
            pos.y += box.i.y;
            drawSobSprite_801EF574("enemy_gc_sob.bin", 0x25, &pos, &params);
            drawSpriteScaled_801F02BC("enemy_both2_sob.bin", 0x317, &params, 1, 0, false, 1.0f, 1.0f);
        } else {
            drawSpriteScaled_801F02BC("enemy_gc_sob.bin", 0x25, &params, 1, 0, false, 1.0f, 1.0f);
        }
        break;
    case 4:
        params.field_0x30 = 0x11;
        drawSprite_801F06F0("enemy_gc_sob.bin", field_0x24c + 0xE5, &params, -1, 1.0f, 1.0f);
        break;
    case 1:
    case 5:
        {
            s32 frame = field_0x24c + 0x4c;
            if (mLayer_0x4 < 8) {
                void* res = gGameRoot_8053AAF8->mMsgArchive_0xa8->getResource('SOB ', "enemy_both2_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&mPos, res, frame, &params, 1.0f, 1.0f);
            }
        }
        break;
    case 2:
        drawSpriteScaled_801F02BC("enemy_both2_sob.bin", field_0x24c + 0x170, &params, 7, 0, false, 1.0f, 1.0f);
        break;
    case 3:
        drawSpriteScaled_801F02BC("enemy_both2_sob.bin", 0x1BA, NULL, 0, 0, false, 1.0f, 1.0f);
        break;
    }
}

OctorokRock_8049F5D8::~OctorokRock_8049F5D8() {}
