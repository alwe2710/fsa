#include "game/GameAudio.h"
#include "game/ActorManager.h"
#include "game/Effect.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/Map.h"
#include "game/Player.h"
#include "game/SpriteParams.h"
#include "game/act/act_two_person_liftable_rock_8034C950.h"
#include "game/BgRewrite.h"
#include "game/GameMath.h"
#include "dolphin/mtx.h"

// The point in front of a player, by its facing (getPlayerFacing_80230CFC): (x, y) offsets.
static const f32 lbl_80472190[4][2] = {{16.0f, 0.0f}, {-16.0f, 0.0f}, {0.0f, 16.0f}, {0.0f, -16.0f}};

static inline bool contains(f32 x, f32 y, f32 x0, f32 y0, f32 x1, f32 y1) {
    return x >= x0 && y >= y0 && x < x1 && y < y1;
}

void TwoPersonLiftableRock_804AC950::init() {
    mBox.i.x = -14.0f;
    mBox.i.y = -14.0f;
    mBox.f.x = 14.0f;
    mBox.f.y = 14.0f;
    field_0x1a4 = 2;
    mMapBox_0x80.i.x = -16.0f;
    mMapBox_0x80.i.y = -16.0f;
    mMapBox_0x80.f.x = 16.0f;
    mMapBox_0x80.f.y = 16.0f;
    for (int i = 0; i < 4; i++) {
        field_0x234[i] = -1;
        field_0x25c[i] = 0;
        field_0x320[i].field_0x0 = 1;
        field_0x320[i].field_0x4.z = 0.0f;
        field_0x320[i].field_0x4.y = 0.0f;
        field_0x320[i].field_0x4.x = 0.0f;
        field_0x320[i].field_0x10 = 0;
    }
    field_0x254[0] = -1;
    field_0x254[1] = -1;
    for (int i = 0; i < 4; i++) {
        field_0x244[i] = 0;
    }
    for (int i = 0; i < 8; i++) {
        field_0x260[i].field_0x0 = 0;
        field_0x260[i].field_0x4.z = 0.0f;
        field_0x260[i].field_0x4.y = 0.0f;
        field_0x260[i].field_0x4.x = 0.0f;
        field_0x260[i].field_0x10 = 0;
        field_0x260[i].field_0x14 = -1;
    }
    field_0xb8 = 2;
    field_0x230 = 0;
    field_0x378 = 0;
    field_0x37c = 0;
    field_0x388 = -1;
    field_0x374 = 0;
    field_0x370 = 1;
    field_0x380[0] = (mSpawnParam_0x90 >> 4) & 1;
    field_0x380[3] = (mSpawnParam_0x90 >> 5) & 1;
    field_0x380[1] = 0;
    field_0x380[4] = 0;
    field_0x380[5] = 0;
    field_0x380[2] = 0;
}

// FIXME: 99.33 %, regalloc-only; behaviour clean.
// FIXME(shotgun): float register assignment differs
void TwoPersonLiftableRock_804AC950::vfunc_0x10() {
    s32 tile = getRawTile_80226850(&mPos, mLayer_0x4);
    if ((u32)(tile - 0x64) <= 3 || (u32)(tile - 0x2C2) <= 1 || tile == 0x2D2 || tile == 0x2D3) {
        field_0x380[0] = 1;
        field_0x380[5] = 1;
    }
    if (field_0x370 == 1) {
        f32 x0 = mMapBox_0x80.i.x + mPos.x;
        f32 y0 = mMapBox_0x80.i.y + mPos.y;
        f32 x1 = mMapBox_0x80.f.x + mPos.x;
        f32 y1 = mMapBox_0x80.f.y + mPos.y;
        s32 count = getActorManager_801F856C()->getActorEnd();
        for (s32 i = 0; i < count; i++) {
            ActorBase_804A5770* actor = getActorManager_801F856C()->mActors[i];
            if (actor == NULL || mSerial == actor->mSerial || actor->mAlive != 1 || mLayer_0x4 != actor->mLayer_0x4) {
                continue;
            }
            bool inside = false;
            if (actor->mSpawnPos.x >= x0 && actor->mSpawnPos.y >= y0 && actor->mSpawnPos.x < x1 &&
                actor->mSpawnPos.y < y1) {
                inside = true;
            }
            if (inside != true) {
                continue;
            }
            if (field_0x374 >= 8) {
                break;
            }
            if (actor->mParamDstr_0x1a8 == 1) {
                field_0x380[0] = 1;
                field_0x380[1] = 1;
            } else if (actor->mActorId == 'FTGL') {
                field_0x380[0] = 1;
            }
            field_0x380[4] = 1;
            field_0x260[field_0x374].field_0x0 = actor->mActorId;
            field_0x260[field_0x374].field_0x4 = actor->mSpawnPos;
            field_0x260[field_0x374].field_0x10 = actor->mSpawnParam_0x90;
            field_0x260[field_0x374].field_0x14 = actor->field_0x16c;
            actor->mAlive = false;
            field_0x374++;
        }
    }
}

// FIXME(shotgun): 99.45 %, scheduling+regalloc; behaviour clean.
void TwoPersonLiftableRock_804AC950::update() {
    JGeometry::TBox2f box(mMapBox_0x80);
    f32 x0 = -16.0f;
    f32 y0 = -16.0f;
    f32 x1 = 16.0f;
    f32 y1 = 16.0f;
    box.i.x += mPos.x;
    box.f.x += mPos.x;
    x0 += mPos.x;
    x1 += mPos.x;
    box.i.y += mPos.y;
    box.f.y += mPos.y;
    y0 += mPos.y;
    y1 += mPos.y;
    switch (field_0x230) {
    case 0: {
        fn_80239914(&box, mLayer_0x4, mSerial);
        fn_8020D58C()->addBox(&box, getField_0x4(), mSerial);
        field_0x234[0] = -1;
        field_0x234[1] = -1;
        field_0x234[2] = -1;
        field_0x234[3] = -1;
        field_0x244[0] = 0;
        field_0x244[1] = 0;
        field_0x244[2] = 0;
        field_0x244[3] = 0;
        field_0x388 = -1;
        for (s32 i = 0; i < 4; i++) {
            if (!isPlayerActive_8023F264(i)) {
                continue;
            }
            const JGeometry::TVec3f* ppos = getPlayerPos_8023E724(i);
            f32 px = ppos->x;
            f32 py = ppos->y;
            s32 dir = getPlayerFacing_80230CFC(i);
            px += lbl_80472190[dir][0];
            py += lbl_80472190[dir][1];
            field_0x25c[i] = fn_8022C004(i);
            if (field_0x25c[i] == 1 && fn_8023E8F0(i) == 1 && fn_8023188C(i) == 1 && fn_802319B4(i, 0x11) == 1 &&
                !fn_80234D94(i) && contains(px, py, x0, y0, x1, y1) == 1) {
                field_0x234[i] = dir;
                field_0x244[field_0x234[i]]++;
            } else {
                field_0x25c[i] = 0;
            }
            if (field_0x25c[i] == 1 && field_0x388 == -1 && field_0x244[field_0x234[i]] >= 2) {
                field_0x388 = field_0x234[i];
            }
        }
        if (field_0x388 == -1) {
            break;
        }
        s32 count = 0;
        if (field_0x244[field_0x388] >= 2) {
            f32 dist[4];
            for (s32 i = 0; i < 4; i++) {
                if (field_0x234[i] == field_0x388) {
                    if (fn_8023E8F0(i) == 1) {
                        dist[i] = PSVECDistance(&mPos, getPlayerPos_8023E724(i));
                    } else {
                        field_0x234[i] = -1;
                        dist[i] = 0.0f;
                        field_0x244[field_0x388]--;
                    }
                } else {
                    field_0x234[i] = -1;
                    dist[i] = 0.0f;
                }
            }
            for (s32 j = 0; j < field_0x244[field_0x388] - 2; j++) {
                f32 best = 0.0f;
                s32 far;
                for (s32 k = 0; k < 4; k++) {
                    if (best < dist[k]) {
                        best = dist[k];
                        far = k;
                    }
                }
                if (best > 0.0f) {
                    field_0x234[far] = -1;
                    dist[far] = 0.0f;
                    field_0x244[field_0x388]--;
                }
            }
        }
        if (field_0x244[field_0x388] >= 2) {
            for (s32 i = 0; i < 4; i++) {
                field_0x320[i].field_0x4 = *getPlayerPos_8023E724(i);
                field_0x320[i].field_0x10 = fn_8022CAF8(i);
                if (field_0x234[i] == field_0x388 && count < 2) {
                    if (fn_8022F9E4(i, mSerial, true, false)) {
                        field_0x254[count] = i;
                        count++;
                        if (count >= 2) {
                            if (getScreenFlagBit_0x3C() > 0) {
                                setScreenFlag_0x30(0xFF, true);
                            }
                            field_0x230 = 1;
                            if (field_0x380[5] == 1) {
                                fn_801F3604();
                            }
                            field_0xb8 = 0;
                            field_0x37c = 3;
                        }
                    }
                } else {
                    field_0x234[i] = -1;
                }
            }
        }
        if (field_0x230 == 1) {
            for (s32 i = 0; i < 4; i++) {
                if (arePlayersInSameGroup_8022E438(field_0x254[0], i) == 1 || arePlayersInSameGroup_8022E438(field_0x254[1], i) == 1) {
                    field_0x320[i].field_0x0 = 0;
                }
            }
        }
        break;
    }
    case 1:
        if (field_0xc4) {
            JGeometry::TVec3f held[2];
            JGeometry::TVec3f* next = held;
            for (s32 i = 0; i < 4; i++) {
                if (field_0x234[i] == field_0x388 && field_0x320[i].field_0x0 == 0) {
                    if (field_0x320[i].field_0x10 != fn_8022CAF8(i) ||
                        (fn_8022CAF8(i) == 4 && fn_8022F478(i) == 1)) {
                        fn_80230C6C(i);
                        return;
                    }
                    if (fn_802373EC(i) == 7 && fn_8022C310(i) == 1) {
                        fn_80230C6C(i);
                        return;
                    }
                }
                JGeometry::TVec3f pos(*getPlayerPos_8023E724(i));
                JGeometry::TVec3f prev(field_0x320[i].field_0x4);
                if (field_0x320[i].field_0x0 == 0) {
                    f32 dx = pos.x - prev.x;
                    f32 dy = pos.y - prev.y;
                    if (JGeometry::TUtil<f32>::sqrt(square(dx) + square(dy)) > 2.0f) {
                        fn_8023DFF4(i, &(prev - pos));
                    }
                }
                if (field_0x234[i] == field_0x388) {
                    *next = *fn_8023E7B0(i);
                    next++;
                }
            }
            held[0].add(held[1]);
            held[0].scale(0.5f);
            if (held[0].z > 0.0f) {
                mPos.set(held[0]);
                mLayer_0x4 = getPlayerLayer_8023DE58(field_0xc8);
            }
            if (mPos.z <= 0.0f) {
                fn_8020D58C()->addBox(mSerial);
            } else if (field_0x380[2] == 0) {
                startSound_801F0E34(0x3008C, 0);
                field_0x380[2] = 1;
            }
        } else {
            mVel_0x3c.z += -0.15f;
            mPos.add(mVel_0x3c);
            if (mPos.z < 0.0f || sweepMapBox_801F2618(NULL, false)) {
                if (mPos.z < 0.0f) {
                    if (getRawTile_80226850(&mPos, mLayer_0x4) == 0x90) {
                        gBgRewrite_8053AC98->writeTile_802A381C(&mPos, mLayer_0x4, 0x91);
                    } else if (getRawTile_80226850(&mPos, mLayer_0x4) == 0x91) {
                        gBgRewrite_8053AC98->writeTile_802A381C(&mPos, mLayer_0x4, 0x92);
                    }
                }
                field_0x230 = 2;
                field_0x37c = 0;
            } else {
                s32 mask = getPlayersInBox_801F2740(-1);
                bool hit = false;
                if (mask > 0) {
                    for (s32 i = 0; i < 4; i++) {
                        if (field_0x234[i] != field_0x388 && (mask & (1 << i)) > 0 &&
                            !arePlayersInSameGroup_8022E438(field_0x254[0], i) && !arePlayersInSameGroup_8022E438(field_0x254[1], i)) {
                            hitPlayerGroup_80238548(i, 0, (const JGeometry::TVec2f*)&mPos, 5);
                            hit = true;
                        }
                    }
                }
                if (hit == 1 || fn_801F2B20(0)) {
                    field_0x230 = 2;
                    field_0x37c = 0;
                }
            }
        }
        break;
    case 2:
        die_0x24();
        break;
    }
    if ((field_0x230 == 1 && mPos.z > 0.0f) || field_0x230 == 2) {
        field_0x37c--;
        // FIXME(shotgun): the original loads field_0x370 as a word (lwz) here; init stores a byte.
        if (field_0x37c <= 0 && field_0x380[4] == 1 && field_0x370 == 1) {
            for (s32 i = 0; i < field_0x374; i++) {
                getActorManager_801F856C()->spawnActor_801F9484(field_0x260[i].field_0x0, mLayer_0x4,
                                                                &field_0x260[i].field_0x4, field_0x260[i].field_0x10,
                                                                field_0x260[i].field_0x14, -1);
            }
            field_0x380[4] = 0;
        }
        if (field_0x380[0] == 1) {
            if (field_0x380[1] != 1) {
                playSe_801F0D20(3);
            }
            field_0x380[0] = 0;
        }
    }
}

void TwoPersonLiftableRock_804AC950::draw() {
    SpriteParams_801F5AE0 params;
    params.field_0x1d = -1;
    params.field_0x1c = 0;
    if (field_0xc4 == 1 && mPos.z != 0.0f) {
        params.field_0x20 = 0;
        params.field_0x1d = fn_8023CB24(field_0xc8) + 1;
        params.field_0x1c = fn_8023CA88(field_0xc8);
    }
    JGeometry::TVec3f saved(mPos);
    mPos.y += 8.0f;
    s32 flags = 7;
    if (field_0x230 == 0) {
        flags = -1;
        fn_80307AC8(mSerial, mLayer_0x4, &mPos, 0xC, 0, 0, -1);
    } else {
        showGbaSprite_803075AC(mSerial, mLayer_0x4, &mPos, 0x2B, false, 2, -1, true, 0, 0);
    }
    drawSprite_801F06F0("enemy_both2_sob.bin", 0x2B, &params, flags, 1.0f, 1.0f);
    mPos = saved;
}

void TwoPersonLiftableRock_804AC950::die_0x24() {
    s32 tile = getTileCollisionCode_8022461C(&mPos, mLayer_0x4);
    if (tile == 0xD || tile == 0x3B || tile == 0x39) {
        mPos.z = 0.0f;
        mVel_0x3c.x = 0.0f;
        mVel_0x3c.y = 0.0f;
        mVel_0x3c.z = 0.0f;
        startSound_801F0E34(0x30047, 0);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4F3, -1, 1, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4F4, 0, 0, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4F5, 0, 0, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4F6, 0, 0, NULL, NULL, true, 1.0f);
        mAlive = false;
    } else if (tile == 0xE && fn_802DEB58() == true) {
        mPos.z = 0.0f;
        mVel_0x3c.x = 0.0f;
        mVel_0x3c.y = 0.0f;
        mVel_0x3c.z = 0.0f;
        startSound_801F0E34(0x30047, 0);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4FB, -1, 1, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4FC, 0, 0, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4FD, 0, 0, NULL, NULL, true, 1.0f);
        spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4FE, 0, 0, NULL, NULL, true, 1.0f);
        mAlive = false;
    } else {
        if (mLayer_0x4 >= 8) {
            JGeometry::TVec3f pos(mPos);
            pos.z = 0.0f;
            getActorManager_801F856C()->spawnActor_801F9484('KMRI', mLayer_0x4, &pos, 0, -1, -1);
        } else {
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x8A, 1, 0, NULL, NULL, true, 1.0f);
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x8B, 1, 0, NULL, NULL, true, 1.0f);
        }
        startSound_801F0E34(0x30003, 0);
        mAlive = false;
    }
}

bool TwoPersonLiftableRock_804AC950::isBlocked_0x4C(s32 layer, const JGeometry::TVec3f* pos) {
    return isBlockedCommon_801F132C(layer, pos, &field_0x378);
}

TwoPersonLiftableRock_804AC950::~TwoPersonLiftableRock_804AC950() {}
