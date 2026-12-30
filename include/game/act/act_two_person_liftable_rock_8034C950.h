#ifndef GAME_ACT_ACT_TWO_PERSON_LIFTABLE_ROCK_8034C950_H
#define GAME_ACT_ACT_TWO_PERSON_LIFTABLE_ROCK_8034C950_H

// Code: game/act_two_person_liftable_rock_8034C950.cpp.

#include "game/ActorBase.h"
#include "game/act/tu_801F9484_elems.h"

// Named after its vtable, 0x804AC950.
class TwoPersonLiftableRock_804AC950 : public ActorBase_804A5770 {
public:
    TwoPersonLiftableRock_804AC950() {}
    /* 0x08 */ virtual ~TwoPersonLiftableRock_804AC950();
    /* 0x0C */ virtual void init();
    /* 0x10 */ virtual void vfunc_0x10();
    /* 0x14 */ virtual void update();
    /* 0x20 */ virtual void draw();
    /* 0x24 */ virtual void die_0x24();
    /* 0x4C */ virtual bool isBlocked_0x4C(s32 layer, const JGeometry::TVec3f* pos);
    inline void respawnCaptured();
    /* 0x230 */ s32 field_0x230;
    /* 0x234 */ s32 field_0x234[4]; // -1 after init
    /* 0x244 */ s32 field_0x244[4];
    /* 0x254 */ s32 field_0x254[2]; // -1 after init
    /* 0x25C */ u8 field_0x25c[4];
    /* 0x260 */ Elem_80200A84 field_0x260[8];
    /* 0x320 */ Elem_80200A80 field_0x320[4];
    /* 0x370 */ s32 field_0x370;
    /* 0x374 */ s32 field_0x374;
    /* 0x378 */ s32 field_0x378; // timer for isBlocked_0x4C (isBlockedCommon_801F132C)
    /* 0x37C */ s32 field_0x37c;
    /* 0x380 */ u8 field_0x380[6];
    /* 0x386 */ u8 field_0x386[2];
    /* 0x388 */ s32 field_0x388; // -1 after init
}; // Size: 0x38C

#endif
