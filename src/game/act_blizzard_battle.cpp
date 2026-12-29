#include "game/GameAudio.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/Camera.h"
#include "game/Effect.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "game/BoxCenter.h"
#include "game/act/act_blizzard_battle.h"
#include "game/cls_804A8638.h"
#include "JSystem/JParticle/JPAEmitter.h"

inline void BlizzardBattle_8049E7F0::stopEmitter() {
    if (mEmitter != NULL) {
        mEmitter->stopCreateParticle();
    }
}

inline void BlizzardBattle_8049E7F0::playEmitter() {
    if (mEmitter != NULL) {
        mEmitter->playCreateParticle();
    }
}

// The SWEV actor (ACTOR_SWEV, the environment switch control) gets fn_802B39E8.
inline void BlizzardBattle_8049E7F0::notifySwev() {
    s32 serial = getActorManager_801F856C()->findSerialByActorId_801F7A08(ACTOR_SWEV);
    ActorBase_804A5770* swev = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
    if (swev != NULL) {
        static_cast<EnvironmentSwitchControl_804A8638*>(swev)->fn_802B39E8();
    }
}

// A sound and a particle burst at the view's centre, from the camera's translation.
inline void BlizzardBattle_8049E7F0::spawnPuff() {
    JGeometry::TVec3f pos(0.0f, 0.0f, 0.0f);
    Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
    pos.x = -camera->mViewMtx_0x4[0][3];
    pos.y = -camera->mViewMtx_0x4[1][3];
    pos.z = 0.0f;
    startSound_801F0E34(0x30036, 0);
    spawnEmitter_8013CC50(mLayer_0x4, &pos, 0x1bc, 2, 2, NULL, NULL, true, 1.0f);
    field_0x238 = 0;
}

// The phase dispatch: 0 stops the emitter, 1 starts it and notifies SWEV, 2 spawns the puff.
inline void BlizzardBattle_8049E7F0::runPhase() {
    switch (field_0x234) {
    case 0:
        stopEmitter();
        break;
    case 1:
        playEmitter();
        field_0x238 = 0;
        notifySwev();
        break;
    case 2:
        spawnPuff();
        break;
    }
}

// Hits every active player on the actor's layer.
static inline void hitPlayers(BlizzardBattle_8049E7F0* self) {
    for (s32 i = 0; i < 4; i++) {
        if (self->mLayer_0x4 != getPlayerLayer_8023DE58(i) || !isPlayerActive_8023F264(i) || fn_80230188(i) || fn_8022F478(i) ||
            fn_80236D14(i))
        {
            continue;
        }
        JGeometry::TVec3f* player = getPlayerPos_8023E724(i);
        JGeometry::TVec2<f32> p;
        p.x = player->x;
        p.y = player->y;
        p.x += 0.1f;
        p.y -= 0.1f;
        hitPlayerGroup_80238548(i, 1, &p, 1);
        lbl_80529DEC.field_0x239 |= (u8)(1 << i);
    }
}

BlizzardBattle_8049E7F0::BlizzardBattle_8049E7F0() {
    field_0x230 = 0;
    field_0x231 = 0;
    field_0x234 = 0;
    field_0x238 = 0;
    mEmitter = NULL;
}

BlizzardBattle_8049E7F0::~BlizzardBattle_8049E7F0() {
    releaseEmitter_801EE434(mEmitter);
    mEmitter = NULL;
}

// FIXME: 99.92 %, regalloc-only + reloc-name; behaviour clean.
// Only the 0.5f literal's place in the pool differs.
void BlizzardBattle_8049E7F0::init() {
    ActorBase_804A5770::init();
    field_0x230 = mSpawnParam_0x90 & 1;
    field_0x231 = (mSpawnParam_0x90 >> 1) & 1;
    if (mEmitter == NULL) {
        JGeometry::TVec3f pos;
        setCenter(pos, getGameView_802D6A9C()->mVisibleBox);
        mEmitter = spawnEmitter_8013CC50(mLayer_0x4, &pos, 0x58, 1, 0, NULL, NULL, true, 1.0f);
    }
    if (mEmitter != NULL) {
        mEmitter->stopCreateParticle();
    }
}

// FIXME: 99.99 %, reloc-name; behaviour clean.
// Only the 0.1f literal's place in the pool differs (swapped with init's 0.5f).
void BlizzardBattle_8049E7F0::update() {
    ActorBase_804A5770::update();
    switch (field_0x234) {
    case 0:
        if (getScreenFlagBit_0x3C() == 0) {
            field_0x234 = 1;
            runPhase();
        } else if (isScreenFlagSet_0x34()) {
            field_0x234 = 1;
            runPhase();
            if (field_0x231 != 0) {
                playSe_801F0D20(6);
            }
        }
        break;
    case 1: {
        if (getScreenFlagBit_0x3C() > 0 && !isScreenFlagSet_0x34()) {
            field_0x234 = 0;
            runPhase();
        }
        startSound_801F0E34(0x30032, 0);
        field_0x238++;
        s32 limit = 0x12C;
        if (field_0x230 != 0) {
            limit = 0x3E8;
        }
        if (field_0x238 >= limit) {
            field_0x234 = 2;
            runPhase();
        }
        break;
    }
    case 2:
        startSound_801F0E34(0x30032, 0);
        hitPlayers(this);
        field_0x238++;
        if (field_0x238 >= 0xAA) {
            field_0x234 = 1;
            runPhase();
        }
        break;
    }
}
