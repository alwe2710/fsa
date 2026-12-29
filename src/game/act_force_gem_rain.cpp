#include "game/GameAudio.h"
#include "game/act/act_force_gem_rain.h"
#include "game/ActorManager.h"
#include "game/Camera.h"
#include "game/GameGlobals.h"
#include "game/ViewLayer.h"
#include "JSystem/JMath/JMath.h"

void ForceGemRain_804A8010::init() {
    field_0x248 = 0;
    field_0x24c = 0;
    field_0x230 = 0;
    field_0x23c = 0;
    field_0x240 = 0;
    field_0x244 = mSpawnParam_0x90 & 0xFF;
    if (!(field_0x244 == 3 || field_0x244 == 0xC)) {
        if (isScreenFlagSet_0x34()) {
            mAlive = false;
        }
    }
    field_0x240 = (mSpawnParam_0x90 >> 12) & 0xFF;
    if (field_0x240 == 0) {
        field_0x240 = 0x100;
    }
    field_0x234 = 1;
    field_0x238 = 0;
    switch (field_0x240) {
    case 0x28:
        field_0x238 = 1;
        break;
    case 0x78:
        field_0x238 = 2;
        break;
    case 0xC8:
        field_0x238 = 3;
        break;
    }
    if (field_0x244 == 2 || field_0x244 == 4 || (u32)field_0x244 <= 1 ||
        (u32)(field_0x244 - 8) <= 3 || field_0x244 == 0xD) {
        field_0x24c = 0x28;
    }
}

// FIXME: 98.48 %, different + reloc-name; behaviour near.
// FIXME: the angle loop's setup (the original copies i's zero into a second register with mr) and
// the order of the 32.0f circle's pos.set differ; also registers and literal names.
void ForceGemRain_804A8010::update() {
    f32 twoRange;
    s32 i;
    s32 layer = mLayer_0x4;
    GameView_804A9950* view = getGameView_802D6A9C();
    JGeometry::TBox2f* box = (layer < 8) ? &view->mVisibleBox : &view->field_0xdc;
    JGeometry::TVec3f pos;

    switch (field_0x230) {
    case 0: {
        if (field_0x244 == 3 || field_0x244 == 0xC) {
            playSe_801F0D20(3);
            field_0x230 = 1;
            break;
        }
        if (!isScreenFlagSet_0x34()) {
            break;
        }
        u32 spawnArg = 0;
        u32 spawnId;
        if (field_0x248 > 0) {
            field_0x248--;
        }
        if (field_0x24c > 0) {
            field_0x24c--;
        }
        if (field_0x24c != 0) {
            if (field_0x244 == 0 || field_0x244 == 1 || field_0x244 == 0xB || field_0x244 == 0xD) {
                Camera_804AA9E4* cam = gGameRoot2_8053AB10->field_0x24;
                if (cam->mFocusOverride_0x7f4 == 0) {
                    cam->mShowWholeArea_0x7f5 = 1;
                }
            }
            return;
        }
        if (field_0x244 == 0 || field_0x244 == 1 || field_0x244 == 0xB || field_0x244 == 0xD) {
            Camera_804AA9E4* cam = gGameRoot2_8053AB10->field_0x24;
            if (cam->mFocusOverride_0x7f4 == 0) {
                cam->mShowWholeArea_0x7f5 = 1;
            }
        }
        {
            switch (field_0x244) {
            case 0:
            case 6:
            case 7:
                playSe_801F0D20(3);
                field_0x230 = 1;
                break;
            case 5:
                field_0x240 = 0x80;
                gAudioMgr_8053AF80->playSystemSound_80458880(6, -1);
                field_0x230 = 3;
                break;
            case 1:
                field_0x240 = 8;
                gAudioMgr_8053AF80->playSystemSound_80458880(6, -1);
                field_0x230 = 3;
                break;
            case 2:
                field_0x240 = 8;
                gAudioMgr_8053AF80->playSystemSound_80458880(6, -1);
                spawnId = 'HBMB';
                spawnArg = 3;
                break;
            case 3:
            case 12:
                break;
            case 4:
                field_0x240 = 8;
                gAudioMgr_8053AF80->playSystemSound_80458880(6, -1);
                spawnId = 'SLR1';
                spawnArg = 5 << 16;
                break;
            case 10:
                field_0x240 = 1;
                spawnId = 'SLR1';
                // Built with an OR, as the original does (one literal folds to a single addi).
                spawnArg = 3 << 16;
                spawnArg |= 0x102;
                break;
            case 8:
                field_0x240 = 2;
                gAudioMgr_8053AF80->playSystemSound_80458880(6, -1);
                spawnId = 'HINO';
                spawnArg = 1;
                break;
            case 9:
                field_0x240 = 8;
                gAudioMgr_8053AF80->playSystemSound_80458880(6, -1);
                spawnId = 'STAL';
                spawnArg = 4;
                break;
            case 11:
                gAudioMgr_8053AF80->playSystemSound_80458880(6, -1);
            // fall through
            case 13:
                spawnId = 'ROPE';
                spawnArg = 0;
                break;
            }
            if (field_0x244 == 2 || field_0x244 == 4 || (u32)(field_0x244 - 8) <= 3 ||
                field_0x244 == 0xD) {
                for (s32 i = 0; i < field_0x240; i++) {
                    if (field_0x244 == 8) {
                        if (i == 0) {
                            pos.set(
                                mPos.x + 48.0f * JMath::sincosTable_.mTable[0x200].first,
                                mPos.y + 48.0f * JMath::sincosTable_.mTable[0x200].second,
                                1000.0f);
                        } else {
                            pos.set(
                                mPos.x + 48.0f * JMath::sincosTable_.mTable[0x600].first,
                                mPos.y + 48.0f * JMath::sincosTable_.mTable[0x600].second,
                                1000.0f);
                        }
                    } else if (field_0x244 == 0xA) {
                        pos.set(mPos);
                        pos.z = 400.0f;
                    } else if (field_0x244 == 0xB || field_0x244 == 0xD) {
                        u32 n = (mSpawnParam_0x90 >> 8) & 0xF;
                        f32 range = 8.0f * (f32)n;
                        if (!range) {
                            range = 64.0f;
                        }
                        twoRange = 2.0f * range;
                        pos.set(
                            mPos.x + (range - twoRange * gGameRoot_8053AAF8->mRandom.get_ufloat_1()),
                            mPos.y + (range - twoRange * gGameRoot_8053AAF8->mRandom.get_ufloat_1()),
                            50.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 300.0f);
                    } else {
                        u16 angle = i * 0x2000;
                        f32 s = JMath::sincosTable_.mTable[angle >> 5].first;
                        f32 c = JMath::sincosTable_.mTable[angle >> 5].second;
                        pos.set(mPos.x + 32.0f * s, mPos.y + 32.0f * c, 1000.0f);
                    }
                    if (viewLayerFlag(mLayer_0x4)) {
                        pos.y = mPos.y;
                        pos.z = 0.0f;
                    }
                    s32 serial = getActorManager_801F856C()->spawnActor_801F9484(spawnId, mLayer_0x4, &pos, spawnArg, -1, -1);
                    if (serial >= 0) {
                        ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                        if (actor != NULL) {
                            actor->mVel_0x3c = JGeometry::TVec3f(0.0f, 0.0f, -1.0f);
                        }
                    }
                }
                field_0x248 = 0x28;
                field_0x230 = 4;
                break;
            }
        }
        break;
    }
    case 1: {
        switch (field_0x238) {
        case 1:
            if (gGameRoot_8053AAF8->getPlayerCount_80138A30() == 2) {
                field_0x240 = 0x50;
            }
            if (gGameRoot_8053AAF8->getPlayerCount_80138A30() > 2) {
                field_0x240 = 0x50;
                field_0x234 = 2;
            }
            break;
        case 2:
            if (gGameRoot_8053AAF8->getPlayerCount_80138A30() == 2) {
                field_0x240 = 0xF0;
            }
            if (gGameRoot_8053AAF8->getPlayerCount_80138A30() > 2) {
                field_0x240 = 0xF0;
                field_0x234 = 2;
            }
            break;
        case 3:
            if (gGameRoot_8053AAF8->getPlayerCount_80138A30() > 1) {
                field_0x240 = 0xFF;
                if (gGameRoot_8053AAF8->getPlayerCount_80138A30() > 2) {
                    field_0x234 = gGameRoot_8053AAF8->getPlayerCount_80138A30() - 1;
                }
            }
            break;
        }
        field_0x230 = 2;
    }
    // fall through
    case 2: {
        Camera_804AA9E4* cam = gGameRoot2_8053AB10->field_0x24;
        if (cam->mFocusOverride_0x7f4 == 0) {
            cam->mShowWholeArea_0x7f5 = 1;
        }
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        for (s32 k = 0; k < 2; k++) {
            if (viewLayerFlag(mLayer_0x4)) {
                if (field_0x244 == 6 || field_0x244 == 7 || field_0x244 == 0xC) {
                    u32 n = (mSpawnParam_0x90 >> 8) & 0xF;
                    f32 range = 8.0f * (f32)n;
                    if (!range) {
                        range = 64.0f;
                    }
                    twoRange = 2.0f * range;
                    pos.x = mPos.x + (range - twoRange * gGameRoot_8053AAF8->mRandom.get_ufloat_1());
                } else {
                    pos.x = box->i.x + (box->f.x - box->i.x) * gGameRoot_8053AAF8->mRandom.get_ufloat_1();
                }
                pos.z = 0.0f;
            } else {
                if (field_0x244 == 6 || field_0x244 == 7 || field_0x244 == 0xC) {
                    u32 n = (mSpawnParam_0x90 >> 8) & 0xF;
                    f32 range = 8.0f * (f32)n;
                    if (!range) {
                        range = 64.0f;
                    }
                    twoRange = 2.0f * range;
                    pos.set(
                        mPos.x + (range - twoRange * gGameRoot_8053AAF8->mRandom.get_ufloat_1()),
                        mPos.y + (range - twoRange * gGameRoot_8053AAF8->mRandom.get_ufloat_1()),
                        50.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 300.0f);
                } else {
                    pos.set(
                        box->i.x + (box->f.x - box->i.x) * gGameRoot_8053AAF8->mRandom.get_ufloat_1(),
                        box->i.y + (box->f.y - box->i.y) * gGameRoot_8053AAF8->mRandom.get_ufloat_1(),
                        50.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 300.0f);
                }
            }
            s32 t = (s32)(100.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1());
            s32 pick;
            if (t < 5) {
                pick = 2;
            } else if (t < 20) {
                pick = 1;
            } else {
                pick = 0;
            }
            getActorManager_801F856C()->spawnActorSimple_801F8544('RUPY', mLayer_0x4, &pos, pick);
            field_0x23c++;
            if (field_0x23c >= field_0x240) {
                break;
            }
        }
        if (field_0x23c < field_0x240) {
            break;
        }
        for (i = 0; i < field_0x234; i++) {
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            if (viewLayerFlag(mLayer_0x4)) {
                pos.y = mPos.y;
                pos.z = 0.0f;
            } else if (field_0x244 == 6 || field_0x244 == 7 || field_0x244 == 0xC) {
                u32 n = (mSpawnParam_0x90 >> 8) & 0xF;
                f32 range = 8.0f * (f32)n;
                if (!range) {
                    range = 64.0f;
                }
                twoRange = 2.0f * range;
                pos.set(
                    mPos.x + (range - twoRange * gGameRoot_8053AAF8->mRandom.get_ufloat_1()),
                    mPos.y + (range - twoRange * gGameRoot_8053AAF8->mRandom.get_ufloat_1()),
                    50.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 300.0f);
            } else {
                pos.set(
                    box->i.x + (box->f.x - box->i.x) * gGameRoot_8053AAF8->mRandom.get_ufloat_1(),
                    box->i.y + (box->f.y - box->i.y) * gGameRoot_8053AAF8->mRandom.get_ufloat_1(),
                    50.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 300.0f);
            }
            if (field_0x244 == 7) {
                getActorManager_801F856C()->spawnActor_801F9484('LPLK', mLayer_0x4, &mPos, 0x400, -1, -1);
                break;
            }
            getActorManager_801F856C()->spawnActorSimple_801F8544('RUPY', mLayer_0x4, &pos, 4);
        }
        break;
    }
    case 3: {
        if (field_0x244 == 1) {
            Camera_804AA9E4* cam = gGameRoot2_8053AB10->field_0x24;
            if (cam->mFocusOverride_0x7f4 == 0) {
                cam->mShowWholeArea_0x7f5 = 1;
            }
        }
        pos.set(
            box->i.x + (box->f.x - box->i.x) * gGameRoot_8053AAF8->mRandom.get_ufloat_1(),
            box->i.y + (box->f.y - box->i.y) * gGameRoot_8053AAF8->mRandom.get_ufloat_1(),
            50.0f * gGameRoot_8053AAF8->mRandom.get_ufloat_1() + 300.0f);
        if (viewLayerFlag(mLayer_0x4)) {
            pos.y = mPos.y;
            pos.z = 0.0f;
        }
        if (field_0x248 == 0) {
            if (field_0x244 == 1) {
                s32 serial = getActorManager_801F856C()->spawnActor_801F9484('HBMB', mLayer_0x4, &pos, 3, -1, -1);
                if (serial >= 0) {
                    ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
                    if (actor != NULL) {
                        actor->mVel_0x3c = JGeometry::TVec3f(0.0f, 0.0f, 1.0f);
                    }
                }
                field_0x248 = 0x1E;
            } else {
                getActorManager_801F856C()->spawnActor_801F9484('POPO', mLayer_0x4, &pos, 1, -1, -1);
            }
            field_0x23c++;
        }
        break;
    }
    case 4:
        if (field_0x244 == 0xB || field_0x244 == 0xD) {
            Camera_804AA9E4* cam = gGameRoot2_8053AB10->field_0x24;
            if (cam->mFocusOverride_0x7f4 == 0) {
                cam->mShowWholeArea_0x7f5 = 1;
            }
        }
        if (field_0x248 == 0) {
            markDead_801F3668();
        }
        break;
    }

    if (field_0x230 == 0) {
        return;
    }
    if (field_0x248 > 0) {
        field_0x248--;
    }
    if (field_0x24c > 0) {
        field_0x24c--;
    }
    if (field_0x230 == 4) {
        return;
    }
    if (field_0x23c < field_0x240) {
        return;
    }
    GameView_804A9950* v = getGameView_802D6A9C();
    v->setSwitchBit_802D8050((mSpawnParam_0x90 >> 22) & 0x1F, true, 0xFF);
    markDead_801F3668();
}

void ForceGemRain_804A8010::draw() {}

ForceGemRain_804A8010::~ForceGemRain_804A8010() {}
