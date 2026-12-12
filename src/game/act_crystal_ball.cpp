#include "game/GameAudio.h"
#include "game/act/act_crystal_ball.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "game/Effect.h"
#include "game/ViewLayer.h"
#include "game/RotMatrix.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/Map.h"
#include "game/Message.h"
#include "game/GameMath.h"
#include "std/math.h"

static const s32 lbl_80471760[9] = {5, 10, 15, 20, 25, 30, 35, 40, 45};


// Pattern table: 7 entries per row.
static const s32 lbl_80471784[6][7] = {
    {2, 2, 5, 5, 6, 7, 7},
    {8, 5, 6, 5, 6, 5, 6},
    {8, 6, 8, 6, 8, 5, 7},
    {2, 8, 3, 8, 4, 8, 4},
    {2, 3, 5, 3, 5, 3, 5},
    {2, 3, 4, 8, 5, 6, 7},
};


// The item shown / dropped for ball state `item`; inlined by draw (0x80320D18) and
// die_0x24 (0x80320374).
inline s32 adjustItem_80320374(CrystalBall_804AB308* ball, s32& item) {
    if (gGameRoot_8053AAF8->field_0x7f == 1) {
        if (gGameRoot_8053AAF8->field_0x7e == 1) {
            if (item == 8) {
                if (!fn_802DE814() && ball->field_0x2ad == 1) {
                    item = 3;
                }
            } else if (item == 4) {
                if (!fn_802DE814() && gGameRoot_8053AAF8->getPlayerCount_80138A30() == 2) {
                    item = 3;
                }
            }
        }
        if (item == 7) {
            if (fn_802DE814() == 1 || getPlayerMaxLife_80237810(fn_8022F340(ball->field_0x23c)) != 0x10) {
                item = 6;
            }
        }
        if (item == 2) {
            if (getGameView_802D6A9C()->fn_802D7948() != 0 || ball->mLayer_0x4 >= 8) {
                item = 6;
            }
        }
    }
    return item;
}

CrystalBall_804AB308::~CrystalBall_804AB308() {
    releaseEmitter_801EE434(field_0x2c4);
    releaseEmitter_801EE434(field_0x2c8);
}

void CrystalBall_804AB308::init() {
    field_0x94 = mSpawnParam_0x90 & 0xF;
    field_0x284 = (mSpawnParam_0x90 >> 8) & 0xF;
    field_0x23c = (mSpawnParam_0x90 >> 16) & 3;
    field_0x290 = 0;
    field_0x2c4 = NULL;
    field_0x2c8 = NULL;
    field_0x240 = 0;
    field_0x244 = 0;
    field_0x280 = 0;
    field_0x294 = 0;
    field_0x288 = 0;
    field_0x298 = 1;
    field_0x2a4 = 0;
    field_0x2a5 = 0;
    field_0x2a6 = 1;
    field_0x2ad = 0;
    field_0x2b4 = 0;
    field_0x248 = 0;
    field_0x24c = 0;
    field_0x250 = 0;
    field_0x254 = 0;
    field_0x258 = 0;
    field_0x25c = 0;
    field_0x260 = 0;
    field_0x264 = 0;
    field_0x268 = 0;
    field_0x26c = 0;
    field_0x270 = 0;
    field_0x274 = 0;
    field_0x278 = 900;
    field_0x27c = 0;
    field_0x234 = 1.0f;
    field_0x238 = 0.0f;
    field_0x28c = 0xFF;
    field_0x29c = -1;
    mMapBox_0x80.i.x = -4.0f;
    mMapBox_0x80.i.y = -6.0f;
    mMapBox_0x80.f.x = 4.0f;
    mMapBox_0x80.f.y = 6.0f;
    mBox.i.x = -8.0f;
    mBox.i.y = -8.0f;
    mBox.f.x = 8.0f;
    mBox.f.y = 8.0f;
    mBox2.i.x = -10.0f;
    mBox2.i.y = -14.0f;
    mBox2.f.x = 10.0f;
    mBox2.f.y = 8.0f;
    field_0x2a8 = 0;
    field_0x2ac = 0;
    field_0x2b8.zero();
    field_0x2a0 = -1;
    switch (field_0x94) {
    case 0:
    case 2:
        field_0x248 = 10;
        field_0xb0 = 0x2100A;
        field_0x230 = 0;
        break;
    case 1:
        field_0xb0 = 0;
        if (fn_8022F9E4(field_0x23c, mSerial, false, false) == 1) {
            fn_80322F44();
        } else {
            field_0x230 = 1;
        }
        break;
    case 3:
        field_0xb0 = 0;
        field_0x294 = 2;
        field_0x264 = 2;
        if (fn_8022F9E4(field_0x23c, mSerial, false, false) == 1) {
            field_0x230 = 4;
        } else {
            field_0x230 = 3;
        }
        break;
    }
    if (viewLayerFlag(mLayer_0x4) == 1) {
        mPos.y -= mPos.z;
        mPos.z = 0.0f;
        mVel_0x3c.y -= mVel_0x3c.z;
        mVel_0x3c.z = 0.0f;
    }
    field_0x2b0 = (mSpawnParam_0x90 >> 12) & 0xF;
    if (field_0x2b0 != 0) {
        field_0xb0 = 0;
        field_0x230 = 7;
    }
    if (field_0x230 == 0 && isBlocked_0x4C(mLayer_0x4, &mPos) == 1) {
        mAlive = false;
    }
}

void CrystalBall_804AB308::vfunc_0x54() {
    mPos.z = 0.0f;
    field_0xb0 = 0;
    mBox.i.x = -16.0f;
    mBox.i.y = -16.0f;
    mBox.f.x = 16.0f;
    mBox.f.y = 16.0f;
    getGameView_802D6A9C()->fn_802D79E8(mLayer_0x4, 4.0f, 0.0f, false);
    s32 mask;
    if (gGameRoot_8053AAF8->field_0x7f == 0) {
        mask = damagePlayersInBox_801F2B7C(2, -1, 1);
    } else {
        mask = damagePlayersInBox_801F2B7C(0, -1, 1);
    }
    if (mask > 0) {
        for (s32 i = 0; i < 4; i++) {
            if ((mask >> i) & 1) {
                dropPlayerForceGems_80236074(i, 100, 1);
            }
        }
    }
    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x59, 1, 1, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x5A, 1, 1, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x5B, 1, 1, NULL, NULL, true, 1.0f);
    startSound_801F0E34(0x30001, 0);
}

void CrystalBall_804AB308::fn_80322F44() {
    if (field_0x284 == 0) {
        if (!gGameRoot_8053AAF8->field_0x7e) {
            field_0x288 = 0;
        } else if (gGameRoot_8053AAF8->field_0x7f == 1) {
            s32 hi, lo, base;
            base = hi = lo = fn_80236228(field_0x23c);
            for (s32 i = 0; i < 4; i++) {
                if (!hasPlayerLeader_8022F514(i)) {
                    if (hi < fn_80236228(i)) {
                        hi = fn_80236228(i);
                    }
                    if (lo > fn_80236228(i)) {
                        lo = fn_80236228(i);
                    }
                }
            }
            if (hi == base) {
                field_0x288 = 1;
            } else if (lo == base) {
                field_0x288 = 3;
                if (hi - base >= 500) {
                    field_0x2ad = 1;
                }
            } else {
                field_0x288 = 2;
                if (hi - base >= 500) {
                    field_0x2ad = 1;
                }
            }
        } else {
            field_0x288 = 4;
        }
    } else if (field_0x284 == 1) {
        field_0x288 = 5;
    } else {
        field_0x288 = 5;
    }
    field_0x230 = 2;
    if (field_0x284 == 0) {
        field_0x2b4 = (s32)(7.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) % 7;
    } else if (field_0x284 == 1) {
        field_0x2b4 = (s32)(7.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) % 7;
    } else {
        field_0x2b4 = field_0x284;
    }
    field_0x294 = lbl_80471784[field_0x288][field_0x2b4];
    if (!gGameRoot_8053AAF8->field_0x7f) {
        field_0x260 = 20;
    } else {
        field_0x24c = (s32)(7.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 40;
        field_0x268 = field_0x2b4 - field_0x24c % 7;
        if (field_0x268 < 0) {
            field_0x268 += 7;
        }
        field_0x264 = lbl_80471784[field_0x288][field_0x268];
        field_0x248 = 5;
        field_0x2a6 = 0;
    }
}

void CrystalBall_804AB308::fn_80322BC4() {
    s32 rank = 0;
    s32 n = 0;
    if (!gGameRoot_8053AAF8->field_0x7e) {
        rank = 4;
    } else if (gGameRoot_8053AAF8->field_0x7f == 1) {
        s32 base = fn_80236228(field_0x23c);
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i) == 1 && mLayer_0x4 == getPlayerLayer_8023DE58(i) && !fn_80230188(i) &&
                base < fn_80236228(i)) {
                rank++;
            }
        }
    } else {
        s32 base = getPlayerLife_80237774(field_0x23c);
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerActive_8023F264(i) && mLayer_0x4 == getPlayerLayer_8023DE58(i) && !fn_80230188(i) &&
                base < getPlayerLife_80237774(i)) {
                rank++;
            }
        }
    }
    s32 candidates[10];
    if ((mSpawnParam_0x90 >> 18) & 1) {
        candidates[n] = 10;
        n++;
    }
    if ((mSpawnParam_0x90 >> 19) & 1) {
        candidates[n] = 3;
        n++;
    }
    if ((mSpawnParam_0x90 >> 20) & 1) {
        candidates[n] = 4;
        n++;
    }
    if ((mSpawnParam_0x90 >> 21) & 1) {
        candidates[n] = 8;
        n++;
    }
    if ((mSpawnParam_0x90 >> 22) & 1) {
        candidates[n] = 6;
        n++;
    }
    if ((mSpawnParam_0x90 >> 23) & 1) {
        candidates[n] = 5;
        n++;
    }
    if ((mSpawnParam_0x90 >> 24) & 1) {
        candidates[n] = 7;
        n++;
    }
    if ((mSpawnParam_0x90 >> 25) & 1) {
        candidates[n] = 1;
        n++;
    }
    if ((mSpawnParam_0x90 >> 26) & 1) {
        candidates[n] = 9;
        n++;
    }
    if ((mSpawnParam_0x90 >> 4) & 1) {
        candidates[n] = 2;
        n++;
    }
    field_0x294 = candidates[(s32)((f32)n * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) % n];
    if (field_0x294 != 2) {
        f32 chance;
        switch (rank) {
        case 0:
            chance = 0.9f;
            break;
        case 1:
            chance = 0.6f;
            break;
        case 2:
            chance = 0.4f;
            break;
        case 3:
            chance = 0.1f;
            break;
        case 4:
            chance = 0.5f;
            break;
        }
        if (gGameRoot_8053AAF8->mRandom.get_ufloat_1() >= chance) {
            field_0x298 = 2;
        }
    }
    field_0x230 = 4;
}

void CrystalBall_804AB308::fn_80322964() {
    mBox.i.x = -6.0f;
    mBox.i.y = -6.0f;
    mBox.f.x = 6.0f;
    mBox.f.y = 6.0f;
    JGeometry::TVec3f saved = mPos;
    u8 mask = getPlayersInBox_801F2740(-1);
    if (mask != 0) {
        u8 bit = 1;
        for (s32 i = 0; i < 4; i++) {
            if (mask & bit) {
                JGeometry::TVec3f pp = *getPlayerPos_8023E724(i);
                s32 dx = (s32)std::fabsf(mPos.x - pp.x);
                s32 dy = (s32)std::fabsf(mPos.y - pp.y);
                s32 dir = getPlayerFacing_80230CFC(i);
                if ((dx >= 0 && dx <= 15 && dir == 0) || dir == 1) {
                    if (mPos.x > pp.x) {
                        mPos.x += (f32)((15 - dx) >> 1);
                    } else {
                        mPos.x -= (f32)((15 - dx) >> 1);
                    }
                }
                if (!viewLayerFlag(mLayer_0x4)) {
                    if ((dy >= 0 && dy <= 15 && dir == 3) || dir == 2) {
                        if (mPos.y > pp.y) {
                            mPos.y += (f32)((15 - dy) >> 1);
                        } else {
                            mPos.y -= (f32)((15 - dy) >> 1);
                        }
                    }
                }
            }
            bit <<= 1;
        }
    }
    if (sweepMapBox_801F2618(NULL, false) == 1) {
        mPos = saved;
    }
    mBox.i.x = -8.0f;
    mBox.i.y = -8.0f;
    mBox.f.x = 8.0f;
    mBox.f.y = 8.0f;
}

void CrystalBall_804AB308::fn_803226EC() {
    if (field_0x230 == 0 || ((u32)(field_0x230 - 5) <= 3) || field_0x94 == 2) {
        if (field_0x248 <= 0) {
            field_0x264 ^= 1;
            field_0x248 = 10;
        }
    } else if (field_0x230 == 2) {
        if (field_0x2a6 == 1) {
            if (field_0x260 > 0) {
                if (field_0x248 <= 0) {
                    field_0x264 ^= 1;
                    field_0x248 = 10;
                }
                field_0x260--;
            } else {
                field_0x24c = (s32)(7.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1()) + 40;
                field_0x268 = field_0x2b4 - field_0x24c % 7;
                if (field_0x268 < 0) {
                    field_0x268 += 7;
                }
                field_0x264 = lbl_80471784[field_0x288][field_0x268];
                field_0x248 = 5;
                field_0x2a6 = 0;
            }
        } else if (field_0x248 <= 0) {
            if (field_0x24c > 7) {
                field_0x248 = 5;
            } else {
                if (field_0x24c < 0) {
                    field_0x24c = 0;
                }
                field_0x248 = lbl_80471760[7 - field_0x24c];
            }
            field_0x268++;
            field_0x268 %= 7;
            field_0x264 = lbl_80471784[field_0x288][field_0x268];
            startSound_801F0E34(0x3006A, 0);
            field_0x24c--;
        }
    }
    if (field_0x248 >= 0) {
        field_0x248--;
    }
}

// FIXME(shotgun): 99.04 %, scheduling+regalloc; behaviour clean.
// layer and pos sit in each other's saved register (r30/r28)
bool CrystalBall_804AB308::isBlocked_0x4C(s32 layer, const JGeometry::TVec3f* pos) {
    u16 effectA;
    u16 effectB;
    s32 code = getTileCollisionCode_8022461C(pos, layer);
    getRawTile_80226850(pos, layer);
    if (code == 0x10 || code == 0x11 || code == 0x12 || code == 0x13 || code == 0x14 || code == 0x15 ||
        code == 0x16 || code == 0x17) {
        field_0x274 = 1;
        return false;
    }
    if (field_0x2a8 == 0 && code == 3) {
        if (mPos.z < 0.1f) {
            field_0x2b8.x = 8.0f + (f32)((s32)pos->x & 0xFFF0);
            field_0x2b8.y = 8.0f + (f32)((s32)pos->y & 0xFFF0);
            field_0x2a8 = 1;
            mPos.z = 0.0f;
            mVel_0x3c.set(0.0f, 0.0f, 0.0f);
        }
        return false;
    }
    if (code == 0xE && !field_0x2ac) {
        if (mPos.z < 0.1f) {
            if (fn_802DEB58()) {
                effectA = 0x45E;
                effectB = 0x45F;
            } else if (fn_802DE9A0()) {
                effectA = 0x2A9;
                effectB = 0x2AA;
                startSound_801F0E34(0x5005F, 0);
            } else {
                if (mPos.z < 0.1f) {
                    field_0x2b8.x = 8.0f + (f32)((s32)pos->x & 0xFFF0);
                    field_0x2b8.y = 8.0f + (f32)((s32)pos->y & 0xFFF0);
                    field_0x2a8 = 1;
                    field_0x2ac = 1;
                    mPos.z = 0.0f;
                    mVel_0x3c.set(0.0f, 0.0f, 0.0f);
                }
                return false;
            }
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, effectA, -1, 1, NULL, NULL, true, 2.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, effectB, 0, 0, NULL, NULL, true, 2.0f);
            field_0x2ac = 1;
            markDead_801F3668();
        }
        return false;
    }
    if ((code == 0xD || code == 0x3B) && !field_0x2ac) {
        if (mPos.z < 0.1f) {
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x3D0, 0, 1, NULL, NULL, true, 2.0f);
            markDead_801F3668();
            field_0x2ac = 1;
        }
        return false;
    }
    if (code != 0 && code != 3 && code != 0xE && code != 0xD && code != 0x3B && code != 4 && code != 5 &&
        code != 6 && code != 7 && code != 2 && code != 0x50 && code != 0xC && code != 0x27 && code != 0x28 &&
        code != 0x29 && code != 0x2A && code != 0x2B && code != 0x2C && code != 0x2D && code != 0x2E &&
        code != 0x2F && code != 0x20 && code != 0x39 && code != 0x3A && code != 0x4C && code != 0x4D &&
        code != 0x4E && code != 0x4F) {
        if (getRawTile_80226850(pos, layer) == 0x3A || getRawTile_80226850(pos, layer) == 0x3D) {
            field_0x274 = 0;
            return false;
        }
        if (code == 0x25) {
            if (field_0x274 == 0 && !getGameView_802D6A9C()->field_0x171) {
                return true;
            }
            return false;
        }
        if (code == 0x26) {
            if (field_0x274 == 0 && getGameView_802D6A9C()->field_0x171 == 1) {
                return true;
            }
            return false;
        }
        if (field_0x274 == 0 && (code != 0x22 || getGameView_802D6A9C()->field_0x170 == 1)) {
            return true;
        }
    }
    return false;
}

void CrystalBall_804AB308::vfunc_0x40() {
    mVel_0x3c.zero();
    if (field_0x278 <= 180) {
        field_0x278 = 182;
    }
}

// FIXME(shotgun): 99.87 %, regalloc-only; behaviour near.
// (partial)
void CrystalBall_804AB308::update() {
    if (field_0x230 == 1 || field_0x230 == 3) {
        if (fn_8022F9E4(field_0x23c, mSerial, false, false) == true) {
            if (field_0x230 == 1) {
                fn_80322F44();
            } else {
                field_0x230 = 4;
            }
        }
        return;
    }
    mPos += mVel_0x3c;
    if (field_0x2a8 > 0) {
        addCalc2_801F71A4(&mPos.x, field_0x2b8.x, 0.1f, 1.0f);
        addCalc2_801F71A4(&mPos.y, field_0x2b8.y, 0.1f, 1.0f);
        field_0x238 += 0.1f;
        field_0x234 -= 0.02f;
        if (field_0x234 < 0.1f) {
            markDead_801F3668();
        }
        return;
    }
    switch (field_0x230) {
    case 0:
    case 8: {
        if (!viewLayerFlag(mLayer_0x4)) {
            if (mPos.z > 0.0f) {
                if (field_0x27c == 0) {
                    startSound_801F0E34(0x30048, 0);
                    field_0x27c = 1;
                }
                mVel_0x3c.z -= 0.1f;
            } else if (mPos.z < 0.0f) {
                if (field_0x2a4 == 0) {
                    field_0x230 = 0;
                    sweepMapBox_801F2618(NULL, false);
                    if (field_0x2a8 > 0 || field_0x2ac == 1) {
                        return;
                    }
                    startSound_801F0E34(0x30049, 0);
                    spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x3CF, 0, -1, NULL, NULL, true, 1.5f);
                    field_0x2a4 = 1;
                    mVel_0x3c.z = 0.5f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 0.5f;
                    mVel_0x3c.x = 0.5f - gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                    mVel_0x3c.y = 0.5f - gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                } else {
                    field_0x2a4 = 0;
                    mPos.z = 0.0f;
                    mVel_0x3c.z = 0.0f;
                    mVel_0x3c.y = 0.0f;
                    mVel_0x3c.x = 0.0f;
                }
            }
            if (field_0x230 != 0) {
                break;
            }
            sweepMapBox_801F2618(NULL, false);
        } else {
            JGeometry::TVec3f hitNormal;
            hitNormal.zero();
            sweepMapBox_801F2618(&hitNormal, false);
            if (hitNormal.y == 0.0f) {
                if (field_0x27c == 0) {
                    startSound_801F0E34(0x30048, 0);
                    field_0x27c = 1;
                }
                if (field_0x2a5 == 1) {
                    field_0x2a4 = 0;
                    field_0x2a5 = 0;
                }
                mVel_0x3c.y += 0.15f;
            } else if (field_0x2a4 == 0) {
                startSound_801F0E34(0x30049, 0);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x3CF, 0, -1, NULL, NULL, true, 1.5f);
                field_0x2a4 = 1;
                mVel_0x3c.x = 0.5f - gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                mVel_0x3c.y = -0.5f - gGameRoot_8053AAF8->mRandom.get_ufloat_1();
            } else {
                field_0x2a5 = 1;
                mVel_0x3c.z = 0.0f;
                mVel_0x3c.y = 0.0f;
                mVel_0x3c.x = 0.0f;
                mVel_0x3c.y = 1.0f;
            }
        }
        JGeometry::TVec2<f32> pos(mPos.x, mPos.y);
        JGeometry::TBox2f box(mBox);
        box.addPos(pos);
        field_0x29c = -1;
        if (field_0x2a8 == 0) {
            fn_80322964();
            for (s32 i = 0; i < 4; i++) {
                if (fn_80239C00(i, &box, mLayer_0x4) == true && getPlayerPos_8023E724(i)->z <= 0.0f) {
                    field_0x29c = i;
                    break;
                }
            }
        }
        if (field_0x29c >= 0 && !fn_8023ED8C(field_0x29c) && !fn_8023EBB8(field_0x29c)) {
            field_0x234 = 1.0f;
            field_0xb0 = 0;
            if (gGameRoot_8053AAF8->field_0x7f == 1) {
                if (fn_802308E0(field_0x29c) == true) {
                    field_0x23c = field_0x29c;
                    JGeometry::TVec3f playerPos = *getPlayerPos_8023E724(field_0x29c);
                    JGeometry::TVec3f target(playerPos.x, playerPos.y - 12.0f, playerPos.z);
                    fn_80230498(field_0x29c, &playerPos, 0xED, 0xFF, -0x80, -0x80, true);
                    mPos = target;
                    field_0x258 = 0x5A;
                    field_0x25c = 10;
                    mVel_0x3c.zero();
                    field_0x230 = 5;
                    fn_801F3604();
                }
            } else if (fn_8022F9E4(field_0x29c, mSerial, true, false) == true) {
                field_0x23c = field_0x29c;
                if (field_0x94 == 0) {
                    fn_80322F44();
                    if (mLayer_0x4 >= 8 && gGameRoot_8053AAF8->field_0x7e == 1) {
                        lbl_8053AED0->requestMessage_8043D67C(0x1A1, field_0x29c, 0);
                    }
                } else if (field_0x94 == 2) {
                    fn_80322BC4();
                }
            }
        }
        if (gGameRoot_8053AAF8->field_0x7f == 0) {
            field_0x278--;
            if (field_0x278 <= 0) {
                markDead_801F3668();
            }
        }
        break;
    }
    case 2:
        if (!viewLayerFlag(mLayer_0x4)) {
            if (field_0xc4) {
                const JGeometry::TVec3f* holder = fn_8023E7B0(field_0xc8);
                mPos.set(*holder);
                mLayer_0x4 = getPlayerLayer_8023DE58(field_0xc8);
                field_0x28c = fn_8023BCD4(field_0xc8);
            } else {
                mVel_0x3c.z += -0.1f;
                mPos += mVel_0x3c;
                if (mPos.z < 0.0f || sweepMapBox_801F2618(NULL, false)) {
                    die_0x24();
                }
            }
        } else if (field_0xc4) {
            const JGeometry::TVec3f* holder = fn_8023E7B0(field_0xc8);
            mPos.set(*holder);
            mLayer_0x4 = getPlayerLayer_8023DE58(field_0xc8);
            field_0x28c = fn_8023BCD4(field_0xc8);
        } else {
            if (field_0x26c == 0) {
                mVel_0x3c.y = mVel_0x3c.y - mVel_0x3c.z;
                mPos.y = mPos.y - mPos.z;
                mPos.z = 0.0f;
                mVel_0x3c.z = 0.0f;
                field_0x26c = 1;
            }
            if (field_0x26c == 1) {
                mVel_0x3c.y += 0.15f;
            }
            mPos += mVel_0x3c;
            if (sweepMapBox_801F2618(NULL, false)) {
                die_0x24();
            }
        }
        if (field_0x24c <= 0 && field_0x294 == field_0x264 && field_0x248 <= 1) {
            field_0x248 = 0x5A;
            field_0x230 = 4;
        }
        break;
    case 3:
        field_0x230 = 4;
        break;
    case 4:
        if (!viewLayerFlag(mLayer_0x4)) {
            if (field_0xc4) {
                const JGeometry::TVec3f* holder = fn_8023E7B0(field_0xc8);
                mPos.set(*holder);
                mLayer_0x4 = getPlayerLayer_8023DE58(field_0xc8);
                field_0x290 = (getPlayerFacing_80230CFC(field_0xc8) & 1) << 1;
                field_0x28c = fn_8023BCD4(field_0xc8);
            } else {
                mVel_0x3c.z += -0.1f;
                mPos += mVel_0x3c;
                if (mPos.z < 0.0f || sweepMapBox_801F2618(NULL, false)) {
                    die_0x24();
                }
            }
        } else if (field_0xc4) {
            const JGeometry::TVec3f* holder = fn_8023E7B0(field_0xc8);
            mPos.set(*holder);
            mLayer_0x4 = getPlayerLayer_8023DE58(field_0xc8);
            field_0x28c = fn_8023BCD4(field_0xc8);
        } else {
            if (field_0x26c == 0) {
                mVel_0x3c.y = mVel_0x3c.y - mVel_0x3c.z;
                mPos.y = mPos.y - mPos.z;
                mPos.z = 0.0f;
                mVel_0x3c.z = 0.0f;
                field_0x26c = 1;
            }
            if (field_0x26c == 1) {
                mVel_0x3c.y += 0.15f;
            }
            mPos += mVel_0x3c;
            if (sweepMapBox_801F2618(NULL, false)) {
                die_0x24();
            }
        }
        if (field_0x248 % 30 == 29) {
            startSound_801F0E34(0x3006E, 0);
        }
        break;
    case 5: {
        JGeometry::TVec3f playerPos = *getPlayerPos_8023E724(field_0x29c);
        field_0x258--;
        if (field_0x258 <= 0) {
            if (gGameRoot_8053AAF8->field_0x7e == 1) {
                s32 layer = mLayer_0x4;
                if (layer >= 8 && gGameRoot_8053AAF8->field_0x7e == 1) {
                    lbl_8053AED0->requestMessage_8043D67C(0x1A1, field_0x29c, 0);
                } else {
                    fn_8038BD08(field_0x29c, 0xD3, layer, mPos, true);
                }
            } else {
                s32 layer = mLayer_0x4;
                fn_8038BD08(field_0x29c, 0xD3, layer, mPos, true);
            }
            field_0x230 = 6;
        } else {
            field_0x25c--;
            if (field_0x25c > 0) {
                break;
            }
            field_0x270++;
            if (field_0x270 == 1) {
                mPos.y = playerPos.y - 16.0f;
                field_0x25c = 4;
                fn_80230F44(fn_8022F340(field_0x29c), 0x1000002);
            } else if (field_0x270 <= 3) {
                field_0x270 = 3;
                mPos.y = playerPos.y - 19.0f;
                field_0x25c = 200;
                field_0x2c8 = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x562, 0, 1, NULL, NULL, true, 0.8f);
                field_0x2c4 = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x563, 0, 1, NULL, NULL, true, 0.6f);
            }
            fn_80230498(field_0x29c, &playerPos, 0xED + field_0x270, 0xFF, -0x80, -0x80, true);
        }
        break;
    }
    case 6:
        if (fn_80388EEC(field_0x29c)) {
            s32 serial = field_0x2a0;
            if (serial >= 0) {
                ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (actor) {
                    actor->mAlive = false;
                }
                field_0x2a0 = -1;
            }
            fn_8023061C(field_0x29c, false);
            if (fn_8022F9E4(field_0x29c, mSerial, false, false)) {
                if (field_0x2c4) {
                    field_0x2c4->becomeInvalidEmitter();
                    field_0x2c4 = NULL;
                }
                if (field_0x2c8) {
                    field_0x2c8->becomeInvalidEmitter();
                    field_0x2c8 = NULL;
                }
                field_0x23c = field_0x29c;
                if (field_0x94 == 0) {
                    fn_80322F44();
                } else if (field_0x94 == 2) {
                    fn_80322BC4();
                }
            }
        } else if (field_0x2a0 < 0) {
            field_0x2a0 = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_PEFF, mLayer_0x4, &mPos, (field_0x29c & 3) | 0x24, -1, -1);
        }
        break;
    case 7:
        for (s32 i = 0; i < 4; i++) {
            if (fn_8023A51C(i) == true && getField_0x4() == getPlayerLayer_8023DE58(i)) {
                const JGeometry::TVec3f* p = fn_8023A478(i);
                f32 dx = p->x - mPos.x;
                f32 dy = p->y - mPos.y;
                if (!(square(dx) + square(dy) > 6400.0f)) {
                    s32 dir = -1;
                    switch (field_0x2b0) {
                    case 1:
                    case 6:
                        dir = fn_8023A240() ^ 1;
                        break;
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                        dir = field_0x2b0 - 2;
                        break;
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                        dir = field_0x2b0 - 7;
                        break;
                    }
                    switch (dir) {
                    case 0:
                        mVel_0x3c = JGeometry::TVec3f(2.0f, 0.0f, 2.0f);
                        break;
                    case 1:
                        mVel_0x3c = JGeometry::TVec3f(-2.0f, 0.0f, 2.0f);
                        break;
                    case 2:
                        mVel_0x3c = JGeometry::TVec3f(0.0f, 2.0f, 2.0f);
                        break;
                    case 3:
                        mVel_0x3c = JGeometry::TVec3f(0.0f, -2.0f, 2.0f);
                        break;
                    default:
                        mVel_0x3c = JGeometry::TVec3f(0.0f, 0.0f, 2.0f);
                        break;
                    }
                    field_0x2b0 = 0;
                    field_0xb0 = 0x2100A;
                    field_0x230 = 8;
                    return;
                }
            }
        }
        break;
    }
    fn_803226EC();
}

// FIXME(shotgun): 99.36 %, scheduling+regalloc; behaviour clean.
// setRotScaleMtx's float registers and the li order of flags / held differ
void CrystalBall_804AB308::draw() {
    if (field_0x230 == 0 && field_0x278 <= 180 && (field_0x278 & 2) == 0) {
        return;
    }
    if (field_0x94 == 0 && field_0x230 == 4 && field_0xc4 == 1 && field_0x248 % 30 >= 15) {
        return;
    }
    if (field_0x2b0 >= 6) {
        return;
    }
    if (field_0x28c == 0) {
        return;
    }
    s32 flags = -1;
    bool held = false;
    SpriteParams_801F5AE0 params;
    params.field_0x10.a = field_0x28c;
    params.field_0x2d = 1;
    params.field_0x1d = 1;
    params.field_0x1c = 1;
    Mtx mtx;
    if (field_0x2a8 == 1) {
        PSMTXIdentity(mtx);
        JGeometry::TVec3f rot(0.0f, field_0x238, 0.0f);
        setRotScaleMtx(mtx, rot, field_0x234);
        params.mMtx = mtx;
        params.field_0x1d = 0;
        params.field_0x1c = 0;
        flags = -1;
    }
    if (field_0xc4) {
        params.field_0x20 = 0;
        params.field_0x1d = fn_8023CB24(field_0xc8) + 1;
        params.field_0x1c = fn_8023CA88(field_0xc8);
        held = true;
    } else if (field_0x230 == 5 || field_0x230 == 6) {
        params.field_0x20 = 0;
        params.field_0x1d = fn_8023CB24(field_0x29c) + 1;
        params.field_0x1c = fn_8023CA88(field_0x29c);
        held = true;
    }
    s32 frame = field_0x264;
    frame = adjustItem_80320374(this, frame);
    if (frame == 2) {
        frame = 8;
    } else if (frame == 8) {
        frame = 4;
    } else if (frame == 4) {
        frame = 10;
    }
    drawSprite_801F06F0("enemy_both2_sob.bin", frame + 0x90, &params, flags, 1.0f, 1.0f);
    showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, frame + 0x90, 0, 2, -1, held, 0, 0);
}

// FIXME(shotgun): 99.11 %, scheduling+regalloc + reloc-name; behaviour drift.
void CrystalBall_804AB308::die_0x24() {
    s32 code = getTileCollisionCode_8022461C(&mPos, mLayer_0x4);
    if (code == 3 && mPos.z < 0.1f) {
        field_0x2b8.x = 8.0f + (f32)((s32)mPos.x & 0xFFF0);
        field_0x2b8.y = 8.0f + (f32)((s32)mPos.y & 0xFFF0);
        field_0x2a8 = 1;
        mPos.z = 0.0f;
        mVel_0x3c.set(0.0f, 0.0f, 0.0f);
        return;
    }
    if (code == 0xE && mPos.z < 0.1f) {
        fn_802DEB58();
        if (fn_802DE9A0()) {
            startSound_801F0E34(0x5005F, 0);
        } else {
            field_0x2b8.x = 8.0f + (f32)((s32)mPos.x & 0xFFF0);
            field_0x2b8.y = 8.0f + (f32)((s32)mPos.y & 0xFFF0);
            field_0x2a8 = 1;
            field_0x2ac = 1;
            mPos.z = 0.0f;
            mVel_0x3c.set(0.0f, 0.0f, 0.0f);
            return;
        }
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2A9, -1, 1, NULL, NULL, true, 2.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x2AA, 0, 0, NULL, NULL, true, 2.0f);
        markDead_801F3668();
        return;
    }
    if (code == 0xD || code == 0x3B) {
        if ((code == 0xD && mPos.z < 0.1f) || code == 0x3B) {
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x3D0, 0, 1, NULL, NULL, true, 2.0f);
            markDead_801F3668();
            return;
        }
    }
    if (mLayer_0x4 >= 8) {
        JGeometry::TVec3f p = mPos;
        p.z = 0.0f;
        getActorManager_801F856C()->spawnActor_801F9484(ACTOR_KMRI, mLayer_0x4, &p, 0, -1, -1);
    } else {
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x564, 2, 0, NULL, NULL, true, 0.5f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x503, 1, 0, NULL, NULL, true, 1.0f);
    }
    startSound_801F0E34(0x30003, 0);
    switch (field_0x94) {
    case 0:
    case 1:
    case 3: {
        s32 base = field_0x264;
        s32 item = base;
        if (base < 2) {
            item = field_0x294;
        }
        item = adjustItem_80320374(this, item);
        switch (item) {
        case 2: {
            s32 serial = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_NNJN, mLayer_0x4, &mPos, 1, -1, -1);
            if (serial >= 0) {
                ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (actor != NULL) {
                    actor->mVel_0x3c = JGeometry::TVec3f(0.0f, 0.0f, 2.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1());
                }
            }
            break;
        }
        case 4: {
            s32 param = ((field_0x23c & 3) << 8) + 3;
            getActorManager_801F856C()->spawnActor_801F9484(ACTOR_NIWA, mLayer_0x4, &JGeometry::TVec3f(mPos.x, mPos.y - mPos.z, 0.0f), param, -1, -1);
            break;
        }
        case 6:
            getActorManager_801F856C()->spawnActor_801F9484(ACTOR_RUPY, mLayer_0x4, &mPos, 0x260002, -1, -1);
            break;
        case 5: {
            s32 serial = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BMTY, mLayer_0x4, &mPos, 1, -1, -1);
            if (viewLayerFlag(mLayer_0x4)) {
                if (serial >= 0) {
                    ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                    if (actor != NULL) {
                        if (mVel_0x3c.x == 0.0f) {
                            if (gGameRoot_8053AAF8->mRandom.get_ufloat_1() > 0.5f) {
                                actor->mVel_0x3c = JGeometry::TVec3f(2.5f, 0.0f, 0.0f);
                            } else {
                                actor->mVel_0x3c = JGeometry::TVec3f(-2.5f, 0.0f, 0.0f);
                            }
                        } else {
                            actor->mVel_0x3c = mVel_0x3c;
                        }
                    }
                }
            } else {
                if (serial >= 0) {
                    ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                    if (actor != NULL) {
                        actor->mVel_0x3c = mVel_0x3c;
                    }
                }
                if (mVel_0x3c.x == 0.0f) {
                    s32 a = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BMTY, mLayer_0x4, &JGeometry::TVec3f(mPos.x, mPos.y, 0.0f), 2, -1, -1);
                    if (a >= 0) {
                        ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(a);
                        if (actor != NULL) {
                            f32 v = 0.7f * mVel_0x3c.y;
                            actor->mVel_0x3c = JGeometry::TVec3f(v, v, mVel_0x3c.z);
                        }
                    }
                    s32 b = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BMTY, mLayer_0x4, &mPos, 2, -1, -1);
                    if (b >= 0) {
                        ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(b);
                        if (actor != NULL) {
                            actor->mVel_0x3c = JGeometry::TVec3f(0.7f * -mVel_0x3c.y, 0.7f * mVel_0x3c.y, mVel_0x3c.z);
                        }
                    }
                } else if (mVel_0x3c.y == 0.0f) {
                    s32 a = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BMTY, mLayer_0x4, &mPos, 2, -1, -1);
                    if (a >= 0) {
                        ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(a);
                        if (actor != NULL) {
                            f32 v = 0.7f * mVel_0x3c.x;
                            actor->mVel_0x3c = JGeometry::TVec3f(v, v, mVel_0x3c.z);
                        }
                    }
                    s32 b = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BMTY, mLayer_0x4, &mPos, 2, -1, -1);
                    if (b >= 0) {
                        ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(b);
                        if (actor != NULL) {
                            actor->mVel_0x3c = JGeometry::TVec3f(0.7f * mVel_0x3c.x, 0.7f * -mVel_0x3c.x, mVel_0x3c.z);
                        }
                    }
                }
            }
            break;
        }
        case 7:
            getActorManager_801F856C()->spawnActor_801F9484(ACTOR_BHRT, mLayer_0x4, &mPos, 0, -1, -1);
            break;
        case 3:
        case 8: {
            s32 param;
            if (item == 3) {
                param = ((field_0x23c & 3) << 8) + 0x32;
            } else {
                param = ((field_0x23c & 3) << 8) + 0x38;
            }
            s32 serial = getActorManager_801F856C()->spawnActor_801F9484(ACTOR_NIWA, mLayer_0x4, &JGeometry::TVec3f(mPos.x, mPos.y - mPos.z, 0.0f), param, -1, -1);
            if (serial >= 0) {
                ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                if (actor != NULL) {
                    JGeometry::TVec3f vel = mVel_0x3c;
                    mVel_0x3c.z = 0.0f;
                    actor->mVel_0x3c = mVel_0x3c;
                }
            }
            break;
        }
        }
        break;
    }
    case 2:
        mPos.z = 0.0f;
        getActorManager_801F856C()->spawnActor_801F9484(ACTOR_LSTI, mLayer_0x4, &mPos, field_0x294 | 0x180 | ((field_0x298 & 3) << 22), -1, -1);
        break;
    default:
        break;
    }
    markDead_801F3668();
}
