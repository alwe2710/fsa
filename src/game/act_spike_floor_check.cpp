#include "game/GameAudio.h"
#include "game/ActorBase.h"
#include "game/ActorManager.h"
#include "game/GameGlobals.h"
#include "game/GameView.h"
#include "game/Map.h"
#include "game/act/act_spike_floor_check.h"

void SpikeFloorCheck_804A8170::init() {
    mType = mSpawnParam_0x90 & 0xFF;
    if ((mType == 0 && isScreenFlagSet_0x34()) || (mType != 0 && getActorManager_801F856C()->mAllDefeated_0x305c == 1)) {
        gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
            gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SCH ', "bg_tenso_sch.bin"), 0x180, 0, 0x40, 0xC0);
        getGameView_802D6A9C()->fn_802D7920(0);
        mAlive = false;
    } else {
        getGameView_802D6A9C()->fn_802D7920(1);
        mState = 0;
        mTimer = 0xF;
    }
}

void SpikeFloorCheck_804A8170::update() {
    switch (mState) {
    case 0:
        mTimer--;
        if (mTimer == 0) {
            gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
                gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SCH ', "bg_tenso_sch.bin"), 0, 0, 0x40, 0xC0);
            mState = 1;
            startSound_801F0E34(0x30015, 0);
        }
        // fall through
    case 1:
        switch (mType) {
        case 0:
            if (isScreenFlagSet_0x34()) {
                playSe_801F0D20(3);
                mState = 2;
                mTimer = 8;
            }
            break;
        case 1:
        default:
            if (getActorManager_801F856C()->mAllDefeated_0x305c == 1) {
                playSe_801F0D20(3);
                mTimer = 8;
                mState = 2;
            }
            break;
        }
        break;
    case 2:
        mTimer--;
        if (mTimer == 0) {
            gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
                gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SCH ', "bg_tenso_sch.bin"), 0xC0, 0, 0x40, 0xC0);
            mState = 3;
            startSound_801F0E34(0x30016, 0);
            mTimer = 2;
        }
        break;
    case 3:
        mTimer--;
        if (mTimer == 0) {
            gGameRoot2_8053AB10->field_0x20->loadTileImages_802FA160(
                gGameRoot_8053AAF8->GAME_RES_ARCHIVE->getResource('SCH ', "bg_tenso_sch.bin"), 0x180, 0, 0x40, 0xC0);
            getGameView_802D6A9C()->fn_802D7920(0);
            mAlive = false;
        }
        break;
    default:
        mAlive = false;
        break;
    }
}

void SpikeFloorCheck_804A8170::draw() {}

SpikeFloorCheck_804A8170::~SpikeFloorCheck_804A8170() {}
