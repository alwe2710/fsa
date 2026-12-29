#ifndef GAME_ROTMATRIX_H
#define GAME_ROTMATRIX_H

#include "dolphin/mtx.h"
#include "JSystem/JGeometry.h"
#include <math.h>

// game/act_princess_zelda_demo.cpp (owner unit; the callers include effect_system_8013C5C8's fn_8013CAA4). The rotation of `angle` radians about `axis`
// (normalised inside) into the 3x3 part of `m`; the translation is the caller's.
void makeAxisRotation_8010F668(Mtx m, const JGeometry::TVec3f* axis, f32 angle);

// The rotation part of `m` from Euler angles x, y, z (radians; R = Rz Ry Rx),
// every element times `scale`. Inlined in 20 functions of 19 units (draws
// that hand a SpriteParams_801F5AE0 a stack Mtx, e.g. act_hardhat_beetle):
// sin x, sin y, sin z, cos x, cos y, cos z through the double sin / cos
// (bl sin; frsp), then the nine products, each multiplied by scale last.
// The translation column is the caller's. The locals are declared in reverse
// order of use, and `scale` comes before `rot`, to match the callers' registers.
inline void setRotScaleMtx(Mtx m, const JGeometry::TVec3f& rot, f32 scale) {
    f32 sx = sin(rot.x);
    f32 sy = sin(rot.y);
    f32 sz = sin(rot.z);
    f32 cx = cos(rot.x);
    f32 cy = cos(rot.y);
    f32 cz = cos(rot.z);
    m[0][0] = scale * (cy * cz);
    m[1][0] = scale * (cy * sz);
    m[2][0] = scale * -sy;
    m[0][1] = scale * (sx * sy * cz - cx * sz);
    m[1][1] = scale * (sx * sy * sz + cx * cz);
    m[2][1] = scale * (sx * cy);
    m[0][2] = scale * (cx * cz * sy + sx * sz);
    m[1][2] = scale * (cx * sz * sy - sx * cz);
    m[2][2] = scale * (cx * cy);
}

inline void setRotScaleMtx(Mtx m, f32 scale, const JGeometry::TVec3f& rot) {
    f32 cz, cy, cx, sz, sy, sx;
    sx = sin(rot.x);
    sy = sin(rot.y);
    sz = sin(rot.z);
    cx = cos(rot.x);
    cy = cos(rot.y);
    cz = cos(rot.z);
    f32 cxcz = cx * cz;
    f32 sxsy = sx * sy;
    f32 cxsz = cx * sz;
    m[0][0] = scale * (cy * cz);
    m[1][0] = scale * (cy * sz);
    m[2][0] = scale * -sy;
    m[0][1] = scale * (sxsy * cz - cxsz);
    m[1][1] = scale * (sxsy * sz + cxcz);
    m[2][1] = scale * (sx * cy);
    m[0][2] = scale * (cxcz * sy + sx * sz);
    m[1][2] = scale * (cxsz * sy - sx * cz);
    m[2][2] = scale * (cx * cy);
}

// The diagonal scale matrix of `scale` into the 3x3 part of `m` (the three
// components read first, z y x, then the nine stores); the translation column
// is the caller's.
inline void setScaleMtx(Mtx m, const JGeometry::TVec3f& scale) {
    f32 x = scale.x;
    f32 z = scale.z;
    f32 y = scale.y;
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

#endif
