#ifndef GAME_DRAWLAYERIMAGE_H
#define GAME_DRAWLAYERIMAGE_H

#include "game/GameGlobals.h"
#include "game/Map.h"

inline void drawLayerImage(s32 layer, const JGeometry::TVec3f* pos, void* image, SpriteParams_801F5AE0* params) {
    if (layer < 8) {
        gGameRoot2_8053AB10->field_0x20->drawTimgImage_802F745C(pos, image, params);
    }
}

#endif
