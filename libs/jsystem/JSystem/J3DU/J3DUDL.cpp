#if FSA_VERSION == 2  // FSA_VERSION_PAL: the US object of this unit is still empty
#include "JSystem/J3D/J3DShape.h"

// This TU's only content in the EU DOL is a weak copy of
// J3DShapeMtx::getUseMtxNum() (0x80079BC0..0x80079BC8), the base class's
// inline `virtual int getUseMtxNum() const { return 1; }`
// (JSystem/J3D/J3DShape.h, matching doldecomp/mkdd's identical JSystem).
// Nothing else from the real JSystem/J3DU/J3DUDL.cpp (the display-list
// utility file this unit is named for) has been placed yet - dtk's
// splits.txt only carves out this one function's 8 bytes here, the rest
// of the real file's content is still unplaced/NonMatching elsewhere.
//
// The weak copy is only emitted by a TU that actually calls the virtual
// through a J3DShapeMtx pointer (a plain #include is not enough, verified
// empirically: a standalone include with no use compiles to an empty
// object). getJ3DShapeMtxUseMtxNum is a deliberately tiny real callable
// that does this, matching the file's eventual role of touching
// J3DShapeMtx from utility code; it is otherwise unreferenced and the
// linker drops it, leaving only the forced weak copy in the final DOL.
int getJ3DShapeMtxUseMtxNum(J3DShapeMtx* mtx) {
    return mtx->getUseMtxNum();
}
#endif
