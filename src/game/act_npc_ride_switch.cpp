#include "game/GameAudio.h"
#include "game/ActorBase.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/GameMath.h"
#include "game/act/act_log_80354D64.h"
#include "game/act/act_npc_ride_switch.h"

void NPCRideSwitch_804AD220::init() {
    mMapBox_0x80.set(-12.0f, -12.0f, 12.0f, 12.0f);
    mBox.set(-12.0f, -12.0f, 12.0f, 12.0f);
    mPos.x = 16.0f * ((s32)mPos.x / 16);
    mPos.y = 16.0f * ((s32)mPos.y / 16);
    field_0x230 = 0;
}

void NPCRideSwitch_804AD220::update() {
    s32 serial = findOverlappingActor_801F2718(ACTOR_MRTA);
    if (serial >= 0) {
        Log_804ACD70* log = static_cast<Log_804ACD70*>(getActorManager_801F856C()->findActorBySerial_801F666C(serial));
        if (log != NULL && log->isAtRest() == true) {
            // Pressed: a log at rest lies within 4 units of this actor's centre.
            JGeometry::TBox2f box(log->mBox);
            box.i.x += log->mPos.x;
            box.i.y += log->mPos.y;
            box.f.x += log->mPos.x;
            box.f.y += log->mPos.y;
            f32 dx = mPos.x - (box.f.x + 0.5f * (box.i.x - box.f.x));
            f32 dy = mPos.y - (box.f.y + 0.5f * (box.i.y - box.f.y));
            if (JGeometry::TUtil<f32>::sqrt(square(dx) + square(dy)) < 4.0f) {
                if (!isScreenFlagSet_0x34()) {
                    setScreenFlag_0x30(0xFF, true);
                }
                return;
            }
        }
    }
    if (isScreenFlagSet_0x34() == true) {
        setScreenFlag_0x30(0xFF, false);
    }
}

void NPCRideSwitch_804AD220::draw() {}

NPCRideSwitch_804AD220::~NPCRideSwitch_804AD220() {}
