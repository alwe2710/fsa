#include "game/GameAudio.h"
#include "game/act/act_thwomp_switch.h"
#include "game/Camera.h"
#include "game/GameGlobals.h"
#include "game/GameMath.h"
#include "game/Player.h"

void ThwompSwitch_804A8940::init() {}

// FIXME: 97.06 %, scheduling. Only the addi r4, r29, 0xc for &mPos differs: the
// original computes it in the distance block (right after the first lfs) and
// keeps it for the isOnScreen_8030C2A8(&mPos) call; ours computes it just before
// that call. planarDistSq() or a pos pointer/reference used for dx and dy too gives
// the same 97.06 %.
void ThwompSwitch_804A8940::update() {
    for (s32 i = 0; i < 4; i++) {
        if (fn_8023A51C(i) == 1 && getField_0x4() == getPlayerLayer_8023DE58(i)) {
            JGeometry::TVec3f* playerPos = fn_8023A478(i);
            f32 dx = playerPos->x - mPos.x;
            f32 dy = playerPos->y - mPos.y;
            if (square(dx) + square(dy) > 6400.0f) {
                continue;
            }
            if (mLayer_0x4 != 0) {
                setScreenFlag_0x30(0xFF, true);
                return;
            }
            if (gGameRoot2_8053AB10->field_0x24->isOnScreen_8030C2A8(&mPos) == 1) {
                setScreenFlag_0x30(0xFF, true);
                return;
            }
        }
    }
}

void ThwompSwitch_804A8940::draw() {}

ThwompSwitch_804A8940::~ThwompSwitch_804A8940() {}
