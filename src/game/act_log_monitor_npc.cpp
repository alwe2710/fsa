// Actor MRTC ("Log monitor NPC" in docs/names/actors.tsv): the spawner
// (spawnActor_801F9484) allocates 0x238 bytes for it (0x801FF370) and calls its
// constructor fn_801FF780, which stores the vtable 0x804AD278. It watches
// for a log (MRTA) on top of it, or beside it, and when there is none plays
// sound id 3 through playSe_801F0D20 and removes itself.

#include "game/GameAudio.h"
#include "game/ActorBase.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/act/act_log_80354D64.h"
#include "game/act/act_log_monitor_npc.h"

void LogMonitorNpc_804AD278::init() {
    mMode = mSpawnParam_0x90 & 0xF;
    switch (mMode) {
    case 0:
    case 2:
    case 3:
        mMapBox_0x80.set(-8.0f, -8.0f, 8.0f, 8.0f);
        mBox.set(-8.0f, -8.0f, 8.0f, 8.0f);
        break;
    case 1:
        mMapBox_0x80.set(-16.0f, -16.0f, 16.0f, 16.0f);
        mBox.set(-16.0f, -16.0f, 16.0f, 16.0f);
        break;
    }
    field_0x230 = 0;
}

// Looks for a log whose box overlaps this actor's and that is not raised (z <= 0).
void LogMonitorNpc_804AD278::update() {
    s32 serial = -1;
    switch (mMode) {
    case 0:
    case 1: {
        s32 end = getActorManager_801F856C()->getActorEnd();
        for (s32 i = 0; i < end; i++) {
            ActorBase_804A5770* actor = getActorManager_801F856C()->getActor(i);
            if (actor != NULL && actor->mActorId == ACTOR_MRTA) {
                Log_804ACD70* log = static_cast<Log_804ACD70*>(actor);
                if (log != NULL) {
                    JGeometry::TBox2f box;
                    JGeometry::TBox2f logBox;
                    getBoxAtPos_801F31C4(&box);
                    log->getBoxAtPos_801F31C4(&logBox);
                    JGeometry::TBox2f overlap = box;
                    if (overlap.intersect(logBox) && log->mPos.z <= 0.0f) {
                        serial = log->mSerial;
                        break;
                    }
                }
            }
        }
        if (serial < 0) {
            playSe_801F0D20(3);
            markDead_801F3668();
        }
        break;
    }
    case 2:
    case 3: {
        // Look 40 units to either side of the actor.
        JGeometry::TVec3f pos = mPos;
        switch (mMode) {
        case 2:
            mPos.x -= 40.0f;
            break;
        case 3:
            mPos.y -= 40.0f;
            break;
        }
        for (s32 side = 0; side < 2; side++) {
            s32 end = getActorManager_801F856C()->getActorEnd();
            serial = -1;
            for (s32 i = 0; i < end; i++) {
                ActorBase_804A5770* actor = getActorManager_801F856C()->getActor(i);
                if (actor != NULL && actor->mActorId == ACTOR_MRTA) {
                    Log_804ACD70* log = static_cast<Log_804ACD70*>(actor);
                    if (log != NULL) {
                        JGeometry::TBox2f box;
                        JGeometry::TBox2f logBox;
                        getBoxAtPos_801F31C4(&box);
                        log->getBoxAtPos_801F31C4(&logBox);
                        JGeometry::TBox2f overlap = box;
                        if (overlap.intersect(logBox) && log->mPos.z <= 0.0f) {
                            serial = log->mSerial;
                            break;
                        }
                    }
                }
            }
            if (serial < 0) {
                playSe_801F0D20(3);
                markDead_801F3668();
                break;
            }
            switch (mMode) {
            case 2:
                mPos.x += 80.0f;
                break;
            case 3:
                mPos.y += 80.0f;
                break;
            }
        }
        mPos = pos;
        break;
    }
    }
}

void LogMonitorNpc_804AD278::draw() {}

LogMonitorNpc_804AD278::~LogMonitorNpc_804AD278() {}
