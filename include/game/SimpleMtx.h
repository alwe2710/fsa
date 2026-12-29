#ifndef GAME_SIMPLEMTX_H
#define GAME_SIMPLEMTX_H

#include "dolphin/mtx.h"

// Writes a diagonal scale matrix into the 3x3 part of `m`; the translation
// column is the caller's. Several units still carry a private copy.
inline void setScaleMtx(Mtx m, f32 x, f32 y, f32 z) {
    m[0][0] = x;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = y;
    m[1][2] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = z;
}

// Writes the translation column of `m`.
inline void setTrans(Mtx m, f32 x, f32 y, f32 z) {
    m[0][3] = x;
    m[1][3] = y;
    m[2][3] = z;
}

#endif
