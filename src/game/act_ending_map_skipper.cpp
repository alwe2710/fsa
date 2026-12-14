// The EMSK actor (see game/act/act_ending_map_skipper.h). init stores the low
// 7 bits of the spawn argument; update counts 500 frames down, then sets the
// view's field_0x24/0x28 from a row of a three-row table and calls
// gGameRoot_8053AAF8->fn_80136798(15, 0).

#include "game/GameAudio.h"
#include "game/ActorBase.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/act/act_ending_map_skipper.h"

void EndingMapSkipper_804AA498::init() {
    mIndex = mSpawnParam_0x90 & 0x7F;
    mTimer = 500;
}

// Sets the view's screen (GameView field_0x24/0x28). An inline: the original
// loads the first argument before it calls getGameView_802D6A9C() and the
// second one after, which is how MWCC expands an inline's parameters; the
// call written out in update() fetches the view first.
static inline void setViewScreen(s32 a, s32 b) {
    getGameView_802D6A9C()->fn_802D9FF4(a, b);
}

void EndingMapSkipper_804AA498::update() {
    static const s32 sViewParams[3][2] = {{3, 0}, {2, 5}, {4, 0}};
    mTimer--;
    if (mTimer == 0) {
        setViewScreen(sViewParams[mIndex][0], sViewParams[mIndex][1]);
        gGameRoot_8053AAF8->fn_80136798(15, 0);
    }
}

void EndingMapSkipper_804AA498::draw() {}

EndingMapSkipper_804AA498::~EndingMapSkipper_804AA498() {}
