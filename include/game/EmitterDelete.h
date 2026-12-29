#ifndef GAME_EMITTERDELETE_H
#define GAME_EMITTERDELETE_H

#include "game/Effect.h"
#include "JSystem/JParticle/JPAEmitter.h"

// Deletes the emitter a member points to, at once, and clears the member:
// inlined in 86 functions of 44 units (lwz field; cmplwi; beq; bl
// getEffectSystem_8013C824; lwz 0xc; lwz field again; bl forceDeleteEmitter; stw 0).
// The manager has to be read through its getter: a plain member read keeps the first load of
// the emitter in a saved register instead of loading it again for the call.
// Proven by act_eyeball_switch's EyeballSwitch_804AE678::die_0x24.
inline void deleteEmitter(JPABaseEmitter** emitter) {
    if (*emitter != NULL) {
        getEffectSystem_8013C824()->getEmitterManager()->forceDeleteEmitter(*emitter);
        *emitter = NULL;
    }
}

// The same without clearing the member: the destructors that delete the emitters of a whole
// array (act GOAL's fn_802A64E8) and update() functions about to free the actor (lwz; bl
// getEffectSystem; lwz 0xc; lwz; bl forceDeleteEmitter, no store of 0).
inline void deleteEmitterKeep(JPABaseEmitter* const* emitter) {
    if (*emitter != NULL) {
        getEffectSystem_8013C824()->getEmitterManager()->forceDeleteEmitter(*emitter);
    }
}

#endif
