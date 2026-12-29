#ifndef GAME_BOXTEST_H
#define GAME_BOXTEST_H

#include "JSystem/JGeometry.h"

// Box helpers the Player units inline (player_8026FC20, player_80256C74, player_8023FBF0). Included only where used.

// Whether p (x, y) is in box (min inclusive, max exclusive).
template <typename V>
static inline bool containsPoint(const JGeometry::TBox2f& box, const V& p) {
    return p.x >= box.i.x && p.y >= box.i.y && p.x < box.f.x && p.y < box.f.y;
}

// `box` shrunk (d < 0) or grown by d on every side.
static inline void growBox(JGeometry::TBox2f& box, f32 d) {
    box.i.x -= d;
    box.i.y -= d;
    box.f.x += d;
    box.f.y += d;
}

#endif
