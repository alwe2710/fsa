#include "game/GameAudio.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/Map.h"
#include "game/Player.h"
#include "game/ViewLayer.h"
#include "game/act/act_shadow_link_2.h"

static const u32 lbl_8053EF18[2] = {'FLME', 'NULL'};

bool ShadowLink2_804A43E8::fn_801CAEF4(const JGeometry::TVec3f* pos, s32 layer) {
    bool hit = false;
    if (ActorBase_804A5770::isBlocked_0x4C(layer, pos) ||
        ActorBase_804A5770::isBlocked_0x4C(layer, &JGeometry::TVec3f(pos->x - 7.0f, pos->y - 7.0f, pos->z)) ||
        ActorBase_804A5770::isBlocked_0x4C(layer, &JGeometry::TVec3f(7.0f + pos->x, pos->y - 7.0f, pos->z)) ||
        ActorBase_804A5770::isBlocked_0x4C(layer, &JGeometry::TVec3f(pos->x - 7.0f, 7.0f + pos->y, pos->z)) ||
        ActorBase_804A5770::isBlocked_0x4C(layer, &JGeometry::TVec3f(7.0f + pos->x, 7.0f + pos->y, pos->z))) {
        hit = true;
    }
    return hit;
}

bool ShadowLink2_804A43E8::fn_801CAED4(int player) {
    bool ok = false;
    if (field_0x560 != 4 && field_0x560 != player) {
        ok = true;
    }
    return ok;
}

// game/tu_801CB270.cpp: hit spark at `pos` on `layer`.
void fn_801CB4A4(s32 layer, const JGeometry::TVec3f* pos, s32 a, s32 b);

// The contact checks of the shadow's body: a player touching the hit box (or a side box in the
// wall states) knocks the player back and starts the matching reaction state; a player touching
// the body box when the actor is not locked starts state 0x21.
u8 ShadowLink2_804A43E8::checkHitByPlayer_0x5C() {
    switch (mState) {
    case 0x0:
    case 0x1:
    case 0x2:
    case 0x3:
    case 0x4:
    case 0x5:
    case 0x6:
    case 0x7:
    case 0x8:
    case 0x9:
    case 0xA:
    case 0xB:
    case 0xC:
    case 0xD:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1A:
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2F:
        return false;
    }
    bool locked = fn_801C53C4();
    JGeometry::TVec2f where;
    s32 p;
    JGeometry::TVec2f hitPos;
    if (mHitBox.mBox.f.x - mHitBox.mBox.i.x > 0.0f && mHitBox.mBox.f.y - mHitBox.mBox.i.y > 0.0f) {
        f32 savedX0 = mBox.i.x;
        f32 savedY0 = mBox.i.y;
        f32 savedX1 = mBox.f.x;
        f32 savedY1 = mBox.f.y;
        bool hit = false;
        mBox.set(mHitBox.mBox);
        for (p = 0; p < 4; p++) {
            if (p == findOverlappingPlayer_801F285C(&where, NULL, true, p)) {
                if (!fn_801CAED4(p)) {
                    hitPos.x = where.x;
                    hitPos.y = where.y;
                    hit = true;
                    field_0x338 = p;
                    fn_8023B6CC(p);
                    fn_80237948(p, (const JGeometry::TVec2f*)&mPos);
                }
            }
        }
        mBox.set(savedX0, savedY0, savedX1, savedY1);
        if (hit) {
            s32 player = getField_0x338();
            JGeometry::TVec2f d(mPos.x - getPlayerPos_8023E724(player)->x, mPos.y - getPlayerPos_8023E724(player)->y);
            d.normalize();
            d.scale(3.0f);
            mVel_0x3c.x = d.x;
            mVel_0x3c.y = d.y;
            if (field_0x1dc.startTimer_801EAC20(player)) {
                fn_80230FD0(player, 0x20002);
                fn_801CB4A4(mLayer_0x4, &JGeometry::TVec3f(hitPos.x, hitPos.y, 0.0f), 0, 0);
            }
            setState_801C3B7C(0x20);
            mFlags |= 0x80000;
            return false;
        }
    }
    JGeometry::TBox2f box;
    switch (mState) {
    case 0xE:
    case 0xF:
    case 0x11:
    case 0x1B:
    case 0x20:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
        switch (mDir_0x98) {
        case 0:
            box.i.x = 7.0f;
            box.i.y = -8.0f;
            box.f.x = 9.0f;
            box.f.y = 8.0f;
            break;
        case 1:
            box.i.x = -9.0f;
            box.i.y = -8.0f;
            box.f.x = -7.0f;
            box.f.y = 8.0f;
            break;
        case 2:
            box.i.x = -8.0f;
            box.i.y = 7.0f;
            box.f.x = 8.0f;
            box.f.y = 9.0f;
            break;
        case 3:
            box.i.x = -8.0f;
            box.i.y = -9.0f;
            box.f.x = 8.0f;
            box.f.y = -7.0f;
            break;
        }
        break;
    default:
        box.i.x = 1.0f;
        box.f.x = -1.0f;
        box.i.y = box.i.x;
        box.f.y = box.f.x;
        break;
    }
    if (box.f.x - box.i.x > 0.0f && box.f.y - box.i.y > 0.0f) {
        f32 savedX0 = mBox.i.x;
        f32 savedY0 = mBox.i.y;
        f32 savedX1 = mBox.f.x;
        f32 savedY1 = mBox.f.y;
        bool hit = false;
        mBox.set(box);
        for (p = 0; p < 4; p++) {
            if (p == findOverlappingPlayer_801F285C(&where, NULL, true, p)) {
                s32 dir = fn_801D0020(&mPos, p, false);
                if (dir == mDir_0x98) {
                    if (locked) {
                        fn_8023B6CC(p);
                        fn_80237948(p, (const JGeometry::TVec2f*)&mPos);
                    } else if (!fn_801CAED4(p)) {
                        hitPos.x = where.x;
                        hitPos.y = where.y;
                        hit = true;
                        field_0x338 = p;
                        fn_8023B6CC(p);
                        fn_802379E4(p, &mPos);
                    }
                }
            }
        }
        mBox.set(savedX0, savedY0, savedX1, savedY1);
        if (hit) {
            switch (mDir_0x98) {
            case 0:
                hitPos.x = 8.0f + mPos.x;
                break;
            case 1:
                hitPos.x = mPos.x - 8.0f;
                break;
            case 2:
                hitPos.y = 8.0f + mPos.y;
                break;
            case 3:
                hitPos.y = mPos.y - 8.0f;
                break;
            }
            s32 player = getField_0x338();
            JGeometry::TVec2f d(mPos.x - getPlayerPos_8023E724(player)->x, mPos.y - getPlayerPos_8023E724(player)->y);
            d.normalize();
            d.scale(3.0f);
            mVel_0x3c.x = d.x;
            mVel_0x3c.y = d.y;
            if (field_0x1dc.startTimer_801EAC20(player)) {
                startSound_801F0E34(0x400D1, 0);
                fn_801CB4A4(mLayer_0x4, &JGeometry::TVec3f(hitPos.x, hitPos.y, 0.0f), 0, 0);
            }
            setState_801C3B7C(0x20);
            return false;
        }
    }
    u8 result = false;
    if (mBox.f.x - mBox.i.x > 0.0f && mBox.f.y - mBox.i.y > 0.0f) {
        bool touched = false;
        for (p = 0; p < 4; p++) {
            if (p == findOverlappingPlayer_801F285C(NULL, NULL, true, p)) {
                if (locked) {
                    fn_8023B6CC(p);
                    fn_80237948(p, (const JGeometry::TVec2f*)&mPos);
                } else if (fn_801CAED4(p)) {
                    touched = true;
                    field_0x590 = p;
                }
            }
        }
        if (touched) {
            startSound_801F0E34(0x400C0, 0);
            startSound_801F0E34(0x400C7, 0);
            setState_801C3B7C(0x2A);
            if (field_0x564 == 3) {
                fn_8021CDE4(2);
            }
            return false;
        }
        if (!locked) {
            JGeometry::TVec3f savedVel = mVel_0x3c;
            for (p = 0; p < 4; p++) {
                s32 flag;
                if (p == findOverlappingPlayer_801F285C(NULL, &flag, true, p)) {
                    if (takeHit_801F37AC(fn_8023B6CC(p), getPlayerPos_8023E724(p), 0, flag, p)) {
                        result = true;
                        field_0x338 = p;
                    }
                }
            }
            if (result) {
                JGeometry::TVec3f d(mPos.x - getPlayerPos_8023E724(getField_0x338())->x,
                                    mPos.y - getPlayerPos_8023E724(getField_0x338())->y, 0.0f);
                d.normalize();
                mVel_0x3c.set(savedVel);
                d.scale(16.0f);
                mVel_0x3c.add(d);
                mVel_0x3c.z = 0.0f;
                mKnockbackKind_0xf8 = 0;
                if (fn_8021D020() && field_0x564 == 2) {
                    mFlags |= 0x4000000;
                    mHitTimer_0xd8 = 0x30;
                    mHitTimerStart_0xdc = 0x30;
                } else {
                    mFlags &= ~0x4000000;
                    mHitTimer_0xd8 = 0x18;
                    mHitTimerStart_0xdc = 0x18;
                }
                setState_801C3B7C(0x21);
            }
        }
    }
    return result;
}

// Whether something hurts the actor through its hit box: the hit box of player attacks.
// FIXME: 98.16 %, scheduling+regalloc; behaviour clean.
// FIXME(shotgun): register allocation and stack slots differ; early returns are laid out differently.
u8 ShadowLink2_804A43E8::attackPlayers_0x68() {
    u32 bit;
    u8 ret = 0;
    if (field_0x564 != 3) {
        u8 mask = 0xF;
        if (field_0x560 != 4) {
            mask = 1 << field_0x560;
        }
        u8 remaining = mask;
        if (mHitBox.mBox.f.x - mHitBox.mBox.i.x > 0.0f && mHitBox.mBox.f.y - mHitBox.mBox.i.y > 0.0f) {
            u8 hits = mHitBox.fn_8021693C(mask);
            if (hits != 0) {
                bool done = false;
                for (s32 i = 0; i < 4; i++) {
                    bit = 1 << i;
                    if (hits & bit) {
                        fn_802379E4(i, &mPos);
                        if (!done) {
                            done = true;
                            JGeometry::TVec2f d(mPos.x - getPlayerPos_8023E724(i)->x, mPos.y - getPlayerPos_8023E724(i)->y);
                            d.normalize();
                            d.scale(3.0f);
                            mVel_0x3c.x = d.x;
                            mVel_0x3c.y = d.y;
                            setState_801C3B7C(0x20);
                            mFlags |= 0x80000;
                        }
                        remaining &= ~bit;
                    }
                }
            }
            JGeometry::TBox2f saved;
            saved.i.x = mBox.i.x;
            saved.i.y = mBox.i.y;
            saved.f.x = mBox.f.x;
            saved.f.y = mBox.f.y;
            mBox.i.x = mHitBox.mBox.i.x;
            mBox.i.y = mHitBox.mBox.i.y;
            mBox.f.x = mHitBox.mBox.f.x;
            mBox.f.y = mHitBox.mBox.f.y;
            u8 result;
            if (remaining == 0) {
                result = 0;
            } else {
                result = getPlayersInBox_801F2740(-1);
                if (result != 0) {
                    JGeometry::TVec2f v;
                    JGeometry::TVec2f out;
                    getBoxCenter_801F3128(&out);
                    for (s32 j = 0; j < 4; j++) {
                        bit = 1 << j;
                        if (result & bit) {
                            if (remaining & bit) {
                                if (isPlayerOnLowerLayer_801F329C(j)) {
                                    JGeometry::TVec3f in(out.x, out.y, 0.0f);
                                    JGeometry::TVec3f res;
                                    fn_801CD0D0(&in, &res);
                                    v.x = res.x;
                                    v.y = res.y;
                                } else {
                                    v.x = out.x;
                                    v.y = out.y;
                                }
                                hitPlayerGroup_80238548(j, mParamAtcp_0x114, &v, 2);
                            } else {
                                result &= ~bit;
                            }
                        }
                    }
                }
            }
            mBox.i.x = saved.i.x;
            mBox.i.y = saved.i.y;
            mBox.f.x = saved.f.x;
            mBox.f.y = saved.f.y;
            ret = result;
        }
    }
    return ret;
}

bool ShadowLink2_804A43E8::fn_801CA0F8() {
    if (mBox.f.x - mBox.i.x <= 0.0f || mBox.f.y - mBox.i.y <= 0.0f || fn_801C53C4()) {
        return false;
    }
    s32 serial;
    bool hit = false;
    serial = getActorManager_801F856C()->findOverlappingActor_801F82CC(this, field_0x195, 32.0f);
    if (serial >= 0 && serial != mSerial) {
        ActorBase_804A5770* other = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
        if (other != NULL) {
            switch (other->mActorId) {
                case ACTOR_SWBM:
                case ACTOR_FLME:
                    return false;
            }
            JGeometry::TVec3f from(mPos);
            from -= other->mVel_0x3c;
            hit = takeHit_801F37AC(0, &from, 0, other->field_0x168, other->field_0x110);
            if (hit) {
                other->field_0x164 = 1;
                if (mState == 16) {
                    mFlags |= 0x800000;
                } else {
                    setState_801C3B7C(16);
                }
            }
        }
    }
    return hit;
}

// Whether something hit by the actor's second box counts as a hit on the player/arrow/bomb.
bool ShadowLink2_804A43E8::vfunc_0x58() {
    if (mBox2.f.x - mBox2.i.x <= 0.0f || mBox2.f.y - mBox2.i.y <= 0.0f || fn_801C53C4()) {
        return false;
    }
    s32 outPlayer = -1;
    JGeometry::TVec3f bombVel;
    JGeometry::TVec3f arrowVel(0.0f, 0.0f, 0.0f);
    s32 player;
    bool arrow = false;
    bool direct = false;
    bool bomb = false;
    JGeometry::TBox2f box;
    fn_801F317C(&box);
    JGeometry::TVec2f pos2;
    player = fn_8023AE34(&box, mLayer_0x4, &pos2);
    if (player >= 0) {
        arrow = fn_801CC820(player, &arrowVel);
    } else {
        player = fn_8023AA18(&box, mLayer_0x4, &pos2);
        if (player >= 0) {
            direct = true;
        } else {
            player = fn_8023AC74(&box, mLayer_0x4, &pos2);
            if (player >= 0) {
                bomb = fn_801CC538(player, &pos2, &bombVel, &outPlayer);
            } else {
                player = fn_8023AD54(&box, mLayer_0x4, &pos2);
                if (player >= 0) {
                    fn_801CC640(player, &outPlayer, &arrowVel);
                }
            }
        }
    }
    bool hit = false;
    if (player >= 0) {
        JGeometry::TVec3f from = *getPlayerPos_8023E724(player);
        s32 type = 0;
        if (direct) {
            type = 4;
        } else if (bomb) {
            from.set(bombVel);
        } else {
            from.set(mPos - arrowVel);
            if (arrow) {
                type = 3;
            }
        }
        hit = takeHit_801F37AC(0, &from, 0, type, player);
        if (hit) {
            if (mState == 16) {
                mFlags |= 0x800000;
            } else {
                setState_801C3B7C(16);
            }
        }
    }
    return hit;
}

// Moves the actor along the map; lifts the z-offset into the ground plane for the sweep when the
// actor is in the air (state 0x1C) and lands it when it touches ground.
// FIXME: 99.92 %, regalloc-only; behaviour clean.
u8 ShadowLink2_804A43E8::sweepMap_0x64() {
    u8 hit = 0;
    if (!(mFlags & ENEMY_FLAG_NO_MAP_HIT) && mMapBox_0x80.f.x - mMapBox_0x80.i.x > 0.0f && mMapBox_0x80.f.y - mMapBox_0x80.i.y > 0.0f) {
        JGeometry::TVec3f savedPrev = mPrevPos;
        JGeometry::TVec3f savedPos = mPos;
        u8 floorLayer = viewLayerFlag(mLayer_0x4);
        bool lifted = false;
        if (mState == 0x1C && !isOnGround() && floorLayer != 0) {
            lifted = true;
            mPrevPos.y = mPrevPos.y - mPrevPos.z;
            mPrevPos.z = 0.0f;
            mPos.y = mPos.y - mPos.z;
            mPos.z = 0.0f;
        }
        hit = sweepMapBox_801F2618(&mMapHitDir, lbl_8053EFC0);
        if (lifted) {
            mPrevPos.x = savedPrev.x;
            mPrevPos.y = savedPrev.y;
            mPrevPos.z = savedPrev.z;
            if (!hit) {
                mPos.x = savedPos.x;
                mPos.y = savedPos.y;
                mPos.z = savedPos.z;
            } else {
                mPos.z = savedPos.z - (mPos.y - (savedPos.y - savedPos.z));
                mPos.y = savedPos.y;
                fn_801CE800();
            }
        } else if (hit && floorLayer != 0 && !(mFlags & ENEMY_FLAG_LANDED) && mPos.z <= 0.0f &&
                   __fabsf(mMapHitDir.y - -1.0f) < 0.001f && __fabsf(mPos.y - mPrevPos.y) < 0.001f) {
            mPos.z = 0.0f;
            mVel_0x3c.z = 0.0f;
            mFlags |= 0x10;
        }
    }
    return hit;
}

bool ShadowLink2_804A43E8::isBlocked_0x4C(s32 layer, const JGeometry::TVec3f* pos) {
    JGeometry::TVec3f p = *pos;
    if (viewLayerFlag(layer)) {
        p.y = p.y - p.z;
        p.z = 0.0f;
    }
    bool special = false;
    if (p.z <= 0.0f) {
        switch (mState) {
        case 0x11:
        case 0x17:
            special = true;
            break;
        }
    }
    if (special) {
        switch (getTileCollisionCode_8022461C(&p, layer)) {
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2A:
        case 0x2B:
            return false;
        case 3:
            if (getRawTile_80226850(&p, layer) == 0x7A) {
                return false;
            }
            break;
        case 1:
            switch (getRawTile_80226850(&p, layer)) {
            case 0x9B:
            case 0x9C:
            case 0x322:
            case 0x323:
                return false;
            }
            break;
        }
    }
    bool ok = true;
    if (!fn_802265DC(&p, layer, false)) {
        s32 serial = mSerial;
        CollisionBoxes_8020D58C* boxes = fn_8020D58C();
        if (!boxes->mLists[boxes->field_0x1].containsPointOfOther_8020D6AC(layer, &p, serial, lbl_8053EF18)) {
            ok = false;
        }
    }
    return ok;
}
