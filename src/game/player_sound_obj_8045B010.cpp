#include "game/GameAudio.h"
#include "game/cls_804B20F8.h"
#include "game/GameGlobals.h"
#include "JSystem/JAudio/System/JASTrack.h"
#include "JSystem/JMath/JMath.h"
#include "float.h"

static const f32 lbl_80491680[4] = {1.0f, 1.1f, 0.9f, 0.85f};

PlayerSoundObj_804B20F8::PlayerSoundObj_804B20F8(s8 kind, JGeometry::TVec3f* pos, JKRHeap* heap, u8 numHandles)
    : ActorSoundObj_804578F4(pos, heap, numHandles), field_0x5c(kind) {}

// FIXME: 99.80 %, regalloc: in the random pitch the original keeps 1.0f in f4, max in f2 and 0.015f
// in f3; ours uses f3, f4 and f2.
JAISoundHandle* PlayerSoundObj_804B20F8::startSound(JAISoundID id) {
    const u8 type = id.mId.mBytes.mGroupId;
    JAISeMgr* seMgr = gAudioMgr_8053AF80->field_0x34;
    switch ((s32)id) {
    case 0x20037:
        startSound(JAISoundID(0x10002));
        break;
    case 0x2001F:
    case 0x20035:
    case 0x20054:
    case 0x20055:
    case 0x20056:
    case 0x2005F:
        seMgr->stopSoundID(JAISoundID(0x10003));
        break;
    case 0x20029:
        startSound(JAISoundID(0x10009));
        break;
    case 0x20032:
        seMgr->stopSoundID(JAISoundID(0x20032));
        break;
    case 0x20049:
        if (getHandleSoundID(id) != NULL) {
            return NULL;
        }
        break;
    case 0x20036:
        break;
    }
    if (type == 1) {
        for (int i = 0; i < numHandles_; i++) {
            JAISound* sound = handles_[i].sound_;
            if (sound != NULL) {
                JAISoundID playing = sound->getID();
                if (playing.mId.mBytes.mGroupId == 1 && playing - 0x10000 != 9 &&
                    playing - 0x10000 != 0xD) {
                    sound->stop(0);
                    break;
                }
            }
        }
    }
    JAISoundHandle* handle = startSound_80456334(id, 0);
    if (handle == NULL) {
        return NULL;
    }
    if (handle->sound_ == NULL) {
        return handle;
    }
    if ((u32)id - 0x20000 != 0x33 && (u32)id - 0x20000 != 0x49) {
        static JMath::TRandom_<JMath::TRandom_fast_> lbl_8053AF8C(0);
        s32 kind = field_0x5c;
        if (kind >= 0 && kind < 4) {
            if (type == 1) {
                handle->sound_->getAuxiliary().movePitch(lbl_80491680[kind], 0);
            } else if (type == 2) {
                f32 max = 1.0f - FLT_EPSILON;
                f32 r = lbl_8053AF8C.get_ufloat(0.03f);
                f32 pitch = 1.0f + (r - 0.015f * max);
                handle->sound_->getAuxiliary().movePitch(pitch, 0);
            }
        }
    }
    return handle;
}

void fn_8045B030(ActorSoundObj_804578F4* obj, u8 index, s8 port9) {
    u32 soundId = lbl_8052DEE0[index];
    JAISoundID id = soundId;
    JAISoundHandle* handle = NULL;
    u8 section = id.mId.mBytes.mSectionId;
    u8 group = id.mId.mBytes.mGroupId;
    if (section == 1) {
        if (id == 0x1000002 || id == 0x1000023) {
            gAudioMgr_8053AF80->fn_80458F04(soundId);
        } else {
            gAudioMgr_8053AF80->startBgm_80458FF0(id, true, false);
        }
        return;
    }
    if (group == 2 || group == 1) {
        handle = obj->startSound(id);
    } else if (group == 0) {
        gAudioMgr_8053AF80->playSystemSound_80458880(id, -1);
    } else {
        handle = obj->startSound_80456334(id, 0);
    }
    if (port9 != 0 && handle != NULL && handle->sound_ != NULL) {
        handle->sound_->getTrack()->writePort(9, port9);
    }
}
