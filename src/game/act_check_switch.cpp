#include "game/GameAudio.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/act/act_check_switch.h"

void CheckSwitch_804A8BD0::init() {
    mMode = mSpawnParam_0x90 & 0x1F;
    mState = 0;
    update();
}

void CheckSwitch_804A8BD0::update() {
    static const s32 lbl_8046D460[4] = {22, 17, 12, 7};

    switch (mState) {
    case 0:
        if ((mSpawnParam_0x90 >> 27) == 0 || isScreenFlagSet_0x34() == 1) {
            s32 index = randInt_801CD664(100) & 3;
            s32 bit = (mSpawnParam_0x90 >> lbl_8046D460[index]) & 0x1F;
            getGameView_802D6A9C()->setSwitchBit_802D8050(bit, true, 0xFF);
            if (mMode == 0) {
                markDead_801F3668();
            } else if (mMode == 1) {
                mState = 1;
            } else if (mMode == 2) {
                mAlive = false;
            }
        }
        break;
    case 1:
        if (!isScreenFlagSet_0x34()) {
            mState = 0;
        }
        break;
    }
}

void CheckSwitch_804A8BD0::draw() {}

CheckSwitch_804A8BD0::~CheckSwitch_804A8BD0() {}
