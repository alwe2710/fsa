#include "game/GameAudio.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "dolphin/os.h"
#include "game/cls_804B1A38.h"

// The game directory on the disc: "GC4Sword_usa" in the US build, "GC4Sword_pal" in the EU one.
#if FSA_VERSION == 2  // FSA_VERSION_PAL
#define GC4SWORD_DIR "GC4Sword_pal"
#else
#define GC4SWORD_DIR "GC4Sword_usa"
#endif

static DvdToMainRamCommand_804B0FA0* lbl_8053AEE8;
static DvdMountMemArchiveCommand_804B0FC0* lbl_8053AEEC;

AudioResLoader_804B1A38::AudioResLoader_804B1A38() {
    lbl_8053ADD8 = this;
    field_0x4 = 0;
    if (OSGetSoundMode() == 0) {
        gAudioMgr_8053AF80->fn_804594E4(0);
        lbl_80529DEC.mSoundMode_0x245 = 0;
    } else {
        gAudioMgr_8053AF80->fn_804594E4(1);
        lbl_80529DEC.mSoundMode_0x245 = 1;
    }
}

AudioResLoader_804B1A38::~AudioResLoader_804B1A38() {}

// Called each frame until both files are loaded.
void AudioResLoader_804B1A38::fn_80442810() {
    if (field_0x4 == 0) {
        if (lbl_8053AEE8 == NULL) {
            lbl_8053AEE8 = fn_804019A8("/" GC4SWORD_DIR "/AudioRes/JaiInit.baa", 2, lbl_80529DEC.mSolidHeap_0x4);
            if (lbl_8053AEE8 == NULL) {
                return;
            }
        }
        if (lbl_8053AEEC == NULL) {
            lbl_8053AEEC = requestMountMemArchive_80401E10("/" GC4SWORD_DIR "/AudioRes/Seqs/JaiSeqs.arc", 1, lbl_80529DEC.mSolidHeap_0x4);
            if (lbl_8053AEEC == NULL) {
                return;
            }
        }
        if (lbl_8053AEE8->field_0x4 == 1 && lbl_8053AEEC->field_0x4 == 1) {
            OSReport("audio data load end!!\n");
            lbl_80529DEC.mAudioMgr_0xc->init_80459AE4(lbl_80529DEC.mSolidHeap_0x4, 0x800000,
                                                lbl_8053AEE8->field_0x14, lbl_8053AEEC->field_0x14);
            JKRHeap::free(lbl_8053AEE8->field_0x14, NULL);
            delete lbl_8053AEE8;
            delete lbl_8053AEEC;
            OSReport("auido init end!!\n");
            field_0x4 = 1;
        }
    }
}
