#include "game/GameAudio.h"
#include "game/act/act_stop_npc.h"
#include "game/act/act_item_pedestal.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/GameGlobals.h"

void StopNPC_804AA2D8::init() {
    if (gGameRoot_8053AAF8->field_0x7e == 0) {
        field_0x230 = 100;
        gGameRoot_8053AAF8->fn_80134FBC(1);
        gAudioMgr_8053AF80->fn_80458658(true);
    } else {
        mAlive = false;
    }
}

StopNPC_804AA2D8::~StopNPC_804AA2D8() {
    fn_802ED140();
}

void StopNPC_804AA2D8::update() {}

void StopNPC_804AA2D8::draw() {}

void StopNPC_804AA2D8::fn_802ED140() {
    s32 end = getActorManager_801F856C()->getActorEnd();
    for (s32 i = 0; i < end; i++) {
        ActorBase_804A5770* actor = getActorManager_801F856C()->mActors[i];
        if (actor != NULL && actor->mActorId == ACTOR_ITMS) {
            static_cast<ItemPedestal_804A82A8*>(actor)->fn_802AC09C();
        }
    }
    gGameRoot_8053AAF8->fn_80134FBC(0);
    gAudioMgr_8053AF80->fn_80458658(false);
    mAlive = false;
}
