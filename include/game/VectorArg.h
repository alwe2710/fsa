#ifndef GAME_VECTORARG_H
#define GAME_VECTORARG_H

#include "JSystem/JGeometry/Vec.h"

// Borrow a vector for a pointer-taking call. A temporary bound to the reference
// lives through the enclosing call only. Never store the returned pointer.
inline const JGeometry::TVec2f* vectorArg(const JGeometry::TVec2f& v) { return &v; }
inline const JGeometry::TVec3f* vectorArg(const JGeometry::TVec3f& v) { return &v; }

#endif
