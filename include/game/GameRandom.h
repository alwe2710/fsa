#ifndef GAME_GAMERANDOM_H
#define GAME_GAMERANDOM_H

#include "game/GameGlobals.h"

inline f32 GameRoot_8049EF20::getRandomF() {
    return mRandom.get_ufloat_1();
}

// Draw from the game root in [0, 1), as in randFloat_80154744. The name is ours.
// Two inline levels reproduce the draw temporary's placement after std::sqrtf's
// in Poe::update. Passing the root as this is inferred from register allocation.
inline f32 randomFloat() {
    return gGameRoot_8053AAF8->getRandomF();
}

// A random value in [0, max); the name is ours.
inline f32 randomFloat(f32 max) {
    return randomFloat() * max;
}

// A random value in (-max, max]; the name is ours.
inline f32 getRandFX(f32 max) {
    return max - 2.0f * max * randomFloat();
}

#endif
