#ifndef GAME_CLS_804A46F4_H
#define GAME_CLS_804A46F4_H

#include "game/EnemyBase.h"

// The shared base of the Shadow Link actors and act_thief: vtable 0x804A46F4.
// Its constructor __ct__12cls_804A46F4Fv (0x801D1974, game/tu_801D11FC.cpp) calls EnemyBase's, stores
// this vtable and initialises 0x2A8-0x33C; its destructor dtor_801C5854
// stores it and then EnemyBase's (act_thief shares it). Named after its
// vtable.
class cls_804A46F4 : public EnemyBase_804A4808 {
public:
    // game/tu_801D11FC.cpp (0x801D1974): EnemyBase's constructor, this
    // vtable, the waypoint list emptied, field_0x32c zeroed, no player.
    cls_804A46F4();

    // game/tu_801D11FC.cpp (0x801D11FC): turns field_0x33c by 0x5B0 either
    // way, toward the angle of mMapHitDir (x, y).
    void fn_801D11FC();
    // game/tu_801D11FC.cpp (0x801D183C): whether player field_0x338 (0-3,
    // isPlayerOnLayer_801F320C) is within `range` (squared against; 0 = any) of mPos and
    // the way to it is blocked (isWayBlocked_801CF888); 0 or 1.
    bool fn_801D183C(f32 range);
    // game/tu_801D11FC.cpp. Picks the way toward the player in field_0x338
    // (canTargetPlayer_801D0B44, isWayBlocked_801CF888) as a list of waypoints, mPath[0] ends up in
    // field_0x32c; returns 0 or 1.
    bool fn_801D12CC();

    // The waypoint list: fn_801D12CC addresses it from 0x2A8.
    struct Path {
        Path() : mCount(0) {}

        // Appends (x, y) unless the list is full.
        void push(const f32& x, const f32& y) {
            s32 n = mCount;
            if (n < 16) {
                mPoints[n].x = x;
                mPoints[n].y = y;
                mCount++;
            }
        }

        // Drops the first waypoint.
        void popFront() {
            if (mCount >= 1) {
                s32 last = mCount - 1;
                for (s32 i = 0; i < last; i++) {
                    const JGeometry::TVec2f& next = mPoints[i + 1];
                    mPoints[i] = next;
                }
                mCount = last;
            }
        }

        /* 0x00 */ s32 mCount;
        /* 0x04 */ JGeometry::TVec2f mPoints[16]; // waypoints (x, y)
    };

    s32 getField_0x338() const { return field_0x338; }
    s16 getField_0x33c() const { return field_0x33c; }
    /* 0x2A8 */ Path mPath;
    /* 0x32C */ JGeometry::TVec3f field_0x32c;
    /* 0x338 */ s32 field_0x338; // a player index, or -1
    /* 0x33C */ s16 field_0x33c; // an angle
    /* 0x33E */ u8 field_0x33e[0x340 - 0x33E];
}; // Size: at least 0x340

#endif
