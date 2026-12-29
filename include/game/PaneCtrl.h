#ifndef GAME_PANECTRL_H
#define GAME_PANECTRL_H

#include "JSystem/J2D/J2DPane.h"
#include "game/GameState.h"

inline f32 PaneCtrl_804AF86C::getPaneX() const { return mPane->getBounds()->i.x; }
inline f32 PaneCtrl_804AF86C::getPaneY() const { return mPane->getBounds()->i.y; }

#endif
