#include "game/GameAudio.h"
#include "game/GameGlobals.h"
#include "game/GameRandom.h"
#include "game/PlayerBit.h"
#include "game/GameState.h"
#include "game/Effect.h"
#include "game/ActorBase.h"
#include "game/Map.h"
#include "game/Message.h"
#include "game/act/button_icons_80440BF4.h"
#include "game/cls_804B16A8.h"
#include "game/cls_804B20F8.h"
#include "game/connect_screen_803F0A54.h"
#include "JSystem/J2D/J2DScreen.h"
#include "JSystem/J2D/J2DPicture.h"
#include "JSystem/J2D/J2DGrafContext.h"
#include "JSystem/J2D/J2DAnimation.h"
#include "JSystem/J2D/J2DAnmLoader.h"
#include "dolphin/os.h"
#include "JSystem/JUtility/JUTVideo.h"

// Entered when the state changes (index: the new state).
static ConnectScreen_804B0F10::StateFunc lbl_804B0BDC[13] = {
    &ConnectScreen_804B0F10::fn_803F3324, &ConnectScreen_804B0F10::fn_803F3310, &ConnectScreen_804B0F10::fn_803F32E8,
    &ConnectScreen_804B0F10::fn_803F2B78, &ConnectScreen_804B0F10::fn_803F2B5C, &ConnectScreen_804B0F10::fn_803F2B48,
    &ConnectScreen_804B0F10::fn_803F2AEC, &ConnectScreen_804B0F10::fn_803F267C, &ConnectScreen_804B0F10::fn_803F2660,
    &ConnectScreen_804B0F10::fn_803F2580, &ConnectScreen_804B0F10::fn_803F1C70, &ConnectScreen_804B0F10::fn_803F1C5C,
    &ConnectScreen_804B0F10::fn_803F1C18,
};

// Run each frame by fn_803FC304 (index: the state).
static ConnectScreen_804B0F10::StateFunc lbl_804B0D14[13] = {
    &ConnectScreen_804B0F10::fn_803FB9E4, &ConnectScreen_804B0F10::fn_803FB6F4, &ConnectScreen_804B0F10::fn_803FAA88,
    &ConnectScreen_804B0F10::fn_803F9EA8, &ConnectScreen_804B0F10::fn_803F943C, &ConnectScreen_804B0F10::fn_803F8AE4,
    &ConnectScreen_804B0F10::fn_803F8FBC, &ConnectScreen_804B0F10::fn_803F8354, &ConnectScreen_804B0F10::fn_803F8050,
    &ConnectScreen_804B0F10::fn_803F726C, &ConnectScreen_804B0F10::fn_803F715C, &ConnectScreen_804B0F10::fn_803F5A0C,
    &ConnectScreen_804B0F10::fn_803F59A0,
};

// Run each frame by fn_803FC46C (index: the state).
static ConnectScreen_804B0F10::StateFunc lbl_804B0E4C[13] = {
    &ConnectScreen_804B0F10::fn_803F5410, &ConnectScreen_804B0F10::fn_803F5410, &ConnectScreen_804B0F10::fn_803F5410,
    &ConnectScreen_804B0F10::fn_803F4120, &ConnectScreen_804B0F10::fn_803F4120, &ConnectScreen_804B0F10::fn_803F4120,
    &ConnectScreen_804B0F10::fn_803F4120, &ConnectScreen_804B0F10::fn_803F38A4, &ConnectScreen_804B0F10::fn_803F38A4,
    &ConnectScreen_804B0F10::fn_803F38A4, &ConnectScreen_804B0F10::fn_803F35B0, &ConnectScreen_804B0F10::fn_803F35B0,
    &ConnectScreen_804B0F10::fn_803F358C,
};

// Pane x offsets (lhax, index 0-3) read by fn_803F1C70 and fn_803F5A0C
// (not written yet).
static const s16 lbl_80543710[4] = {-25, 25, 77, 77};

// .rodata: the unit's tables in address order (the functions address them
// off one base); u64 tables are J2DPane::search tags. Same table set and
// layout as the twin game/adv_entry_screen_803E1668.cpp (AdvEntryScreen_804B0B00), here for 2-4
// players.
static const f32 lbl_80478A60[16] = {
    50.0f, 206.0f, 50.0f, 206.0f, 60.0f, 60.0f, 132.0f, 132.0f, 87.0f, 464.0f, 87.0f, 464.0f, 159.0f, 159.0f, 327.0f, 327.0f,
};
// Sprite frame offsets for field_0x210[0] % 30 (the player sprites' idle
// animation).
static const s32 lbl_80478AA0[30] = {
    0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6,
};
static const u64 lbl_80478B18[20] = {
    'Pmbabb07', 'Pmbabb06', 'Pmbabb05', 'Pmbabb04', 'Pmbabb03', 'Pmbabb02', 'Pmbabb01', 'Pmbab05', 'Pmbab04',
    'Pmbab03', 'Pmbab02', 'Pmbab01', 'Pmbam02', 'Pmbam01', 'Pmbalk02', 'Pmbal02', 'Pmbalk01', 'Pmbal01', 'Pmba02',
    'Pmba01',
};
static const u64 lbl_80478BB8[3][6] = {
    {'Pnop03', 'Pnop04', 'Pnopb05', 'Pnopb06', 'Pnopb07', 'Pnopb08'},
    {'Pnop05', 'Pnop06', 'Pnopb09', 'Pnopb10', 'Pnopb11', 'Pnopb12'},
    {'Pnop07', 'Pnop08', 'Pnopb13', 'Pnopb14', 'Pnopb15', 'Pnopb16'},
};
static const u64 lbl_80478C48[24] = {
    'Plibl02', 'Plibl03', 'Plibl04', 'Plw01', 'Plw02', 'Plw03', 'Plw04', 'Plw05', 'Plw06', 'Plw07', 'Plw08', 'Plw09',
    'Plw10', 'Plili02', 'Plili03', 'Plili04', 'Plib01', 'Plib02', 'Plib03', 'Plib04', 'Plib05', 'Plibk01', 'Plibk02',
    'Plibk03',
};
static const u64 lbl_80478D08[18] = {
    'P2pli01', 'P2pli02', 'P2pli03', 'P2pli04', 'P3pli01', 'P3pli02', 'P3pli03', 'P3pli04', 'P3pli05', 'P3pli06',
    'P4pli01', 'P4pli02', 'P4pli03', 'P4pli04', 'P4pli05', 'P4pli06', 'P4pli07', 'P4pli08',
};
static const u64 lbl_80478D98[11] = {
    'Ttkg01', 'Ttkg02', 'Ptkgb01', 'Ptkgbk01', 'Ptkgb02', 'Ptkgbk02', 'Ptkgb03', 'Ptkgb04', 'Ptkgb05', 'Ptkgbk03',
    'Ptkgbk04',
};
static const u64 lbl_80478DF0[6] = {
    'Tten01', 'Tten02', 'Ptgba01', 'Ptgba02', 'Ptn01', 'Ptn02',
};
static const u64 lbl_80478E20[34] = {
    'Pcgps01', 'Pcgp01', 'Pcgba01', 'Pcgbak01', 'Pcgps02', 'Pcgp02', 'Pcgba02', 'Pcgbak02', 'Pcgps03', 'Pcgp03',
    'Pcgba03', 'Pcgbak03', 'Pcgps04', 'Pcgp04', 'Pcgba04', 'Pcgbak04', 'Pcc01', 'Pccaa01', 'Pcc02', 'Pccaa02',
    'Pcc03', 'Pccaa03', 'Pcc04', 'Pccaa04', 'Pcca01', 'Pcca02', 'Pcca03', 'Pcca04', 'Pcca05', 'Pcca06', 'Pcca07',
    'Pcca08', 'Pccu01', 'Pccuk01',
};
static const u64 lbl_80478F30[4][9] = {
    {'Ppln01', 'Pplli01', 'Ppllb01', 'Ppllb02', 'Ppllb03', 'Ppllb04', 'Ppllb05', 'Ppllbk01', 'Ppllbk02'},
    {'Ppln02', 'Pplli02', 'Ppllb11', 'Ppllb12', 'Ppllb13', 'Ppllb14', 'Ppllb15', 'Ppllbk11', 'Ppllbk12'},
    {'Ppln03', 'Pplli03', 'Ppllb21', 'Ppllb22', 'Ppllb23', 'Ppllb24', 'Ppllb25', 'Ppllbk21', 'Ppllbk22'},
    {'Ppln04', 'Pplli04', 'Ppllb31', 'Ppllb32', 'Ppllb33', 'Ppllb34', 'Ppllb35', 'Ppllbk31', 'Ppllbk32'},
};
static const u64 lbl_80479050[20] = {
    'Pmbabb07', 'Pmbabb06', 'Pmbabb05', 'Pmbabb04', 'Pmbabb03', 'Pmbabb02', 'Pmbabb01', 'Pmbab05', 'Pmbab04',
    'Pmbab03', 'Pmbab02', 'Pmbab01', 'Pmbam02', 'Pmbam01', 'Pmbalk02', 'Pmbal02', 'Pmbalk01', 'Pmbal01', 'Pmba02',
    'Pmba01',
};
static const u64 lbl_804790F0[3][5] = {
    {'Tsta01', 'Pstab01', 'Pstab02', 'Pstab03', 'Pstab04'},
    {'Than01', 'Phanb01', 'Phanb02', 'Phanb03', 'Phanb04'},
    {'Trule01', 'Prub01', 'Prub02', 'Prub03', 'Prub04'},
};
static const u64 lbl_80479168[26] = {
    'Pcon01', 'Pcon02', 'Pgba01', 'Pgba02', 'Pnop01', 'Pnop02', 'Plwa01', 'Plwa02', 'Plwa03', 'Plwa04', 'Plwa05',
    'Plwa06', 'Plwa07', 'Plwa08', 'Plwa09', 'Plwa10', 'Plibk01', 'Plibk02', 'Plibk03', 'Plibk04', 'Plibk11',
    'Plibk12', 'Plibk05', 'Plibkk01', 'Plibkk02', 'Plibkk03',
};
static const u64 lbl_80479238[4] = {
    'Pplli01', 'Pplli02', 'Pplli03', 'Pplli04',
};
static const u64 lbl_80479258[4] = {
    'Pcgbak01', 'Pcgbak02', 'Pcgbak03', 'Pcgbak04',
};
static const u64 lbl_80479278[4] = {
    'Pcgba01', 'Pcgba02', 'Pcgba03', 'Pcgba04',
};
static const u64 lbl_80479298[4] = {
    'Pcgp01', 'Pcgp02', 'Pcgp03', 'Pcgp04',
};
static const u64 lbl_804792B8[4] = {
    'Pcgps01', 'Pcgps02', 'Pcgps03', 'Pcgps04',
};
static const u64 lbl_804792D8[4] = {
    'Ppln01', 'Ppln02', 'Ppln03', 'Ppln04',
};
static const u64 lbl_804792F8[4][4] = {
    {'Pcc01', 'Pccaa01', 'Pcca01', 'Pcca02'},
    {'Pcc02', 'Pccaa02', 'Pcca03', 'Pcca04'},
    {'Pcc03', 'Pccaa03', 'Pcca05', 'Pcca06'},
    {'Pcc04', 'Pccaa04', 'Pcca07', 'Pcca08'},
};
static const u64 lbl_80479378[4] = {
    'Par01', 'Par02', 'Par03', 'Par04',
};
static const u64 lbl_80479398[4] = {
    'Ndatay01', 'Ndatay02', 'Ndatay03', 'Ndatay04',
};
static const u64 lbl_804793B8[4] = {
    'Pbcur01', 'Pbcur02', 'Pbcur03', 'Pbcur04',
};
static const u64 lbl_804793D8[4] = {
    'Pscur01', 'Pscur02', 'Pscur03', 'Pscur04',
};
static const u64 lbl_804793F8[4] = {
    'Paccur02', 'Paccur04', 'Paccur06', 'Paccur08',
};
static const u64 lbl_80479418[4] = {
    'Paccur01', 'Paccur03', 'Paccur05', 'Paccur07',
};
static const u64 lbl_80479438[4] = {
    'P1s03', 'P2s03', 'P3s03', 'P4s03',
};
static const u64 lbl_80479458[4] = {
    'P1sk03', 'P2sk03', 'P3sk03', 'P4sk03',
};
static const u64 lbl_80479478[4] = {
    'P1s02', 'P2s02', 'P3s02', 'P4s02',
};
static const u64 lbl_80479498[4] = {
    'P1sk02', 'P2sk02', 'P3sk02', 'P4sk02',
};
static const u64 lbl_804794B8[4] = {
    'P1s01', 'P2s01', 'P3s01', 'P4s01',
};
static const u64 lbl_804794D8[4] = {
    'P1sk01', 'P2sk01', 'P3sk01', 'P4sk01',
};
// The rupee digit textures (the strings are emitted here, between the tag
// tables, as in game/adv_entry_screen_803E1668.cpp).
static const char* lbl_804B0EE8[10] = {
    "kk_rupyNum_00.bti", "kk_rupyNum_01.bti", "kk_rupyNum_02.bti", "kk_rupyNum_03.bti",
    "kk_rupyNum_04.bti", "kk_rupyNum_05.bti", "kk_rupyNum_06.bti", "kk_rupyNum_07.bti",
    "kk_rupyNum_08.bti", "kk_rupyNum_09.bti",
};
static const u64 lbl_804795C0[4][6] = {
    {'Pp1lf01', 'Pp1lf02', 'Pp1lf03', 'Pp1lf04', 'Pp1lf05', 'Pp1lf06'},
    {'Pp2lf01', 'Pp2lf02', 'Pp2lf03', 'Pp2lf04', 'Pp2lf05', 'Pp2lf06'},
    {'Pp3lf01', 'Pp3lf02', 'Pp3lf03', 'Pp3lf04', 'Pp3lf05', 'Pp3lf06'},
    {'Pp4lf01', 'Pp4lf02', 'Pp4lf03', 'Pp4lf04', 'Pp4lf05', 'Pp4lf06'},
};
static const u64 lbl_80479680[4][6] = {
    {'Pp1lfk01', 'Pp1lfk02', 'Pp1lfk03', 'Pp1lfk04', 'Pp1lfk05', 'Pp1lfk06'},
    {'Pp2lfk01', 'Pp2lfk02', 'Pp2lfk03', 'Pp2lfk04', 'Pp2lfk05', 'Pp2lfk06'},
    {'Pp3lfk01', 'Pp3lfk02', 'Pp3lfk03', 'Pp3lfk04', 'Pp3lfk05', 'Pp3lfk06'},
    {'Pp4lfk01', 'Pp4lfk02', 'Pp4lfk03', 'Pp4lfk04', 'Pp4lfk05', 'Pp4lfk06'},
};
static const u64 lbl_80479740[4][6] = {
    {'Pp1lf09', 'Pp1lf10', 'Pp1lf11', 'Pp1lf12', 'Pp1lf13', 'Pp1lf14'},
    {'Pp2lf09', 'Pp2lf10', 'Pp2lf11', 'Pp2lf12', 'Pp2lf13', 'Pp2lf14'},
    {'Pp3lf09', 'Pp3lf10', 'Pp3lf11', 'Pp3lf12', 'Pp3lf13', 'Pp3lf14'},
    {'Pp4lf09', 'Pp4lf10', 'Pp4lf11', 'Pp4lf12', 'Pp4lf13', 'Pp4lf14'},
};
static const u64 lbl_80479800[4][6] = {
    {'Pp1lfk09', 'Pp1lfk10', 'Pp1lfk11', 'Pp1lfk12', 'Pp1lfk13', 'Pp1lfk14'},
    {'Pp2lfk09', 'Pp2lfk10', 'Pp2lfk11', 'Pp2lfk12', 'Pp2lfk13', 'Pp2lfk14'},
    {'Pp3lfk09', 'Pp3lfk10', 'Pp3lfk11', 'Pp3lfk12', 'Pp3lfk13', 'Pp3lfk14'},
    {'Pp4lfk09', 'Pp4lfk10', 'Pp4lfk11', 'Pp4lfk12', 'Pp4lfk13', 'Pp4lfk14'},
};
static const u64 lbl_804798C0[3] = {
    'Pnopb08', 'Pnopb12', 'Pnopb16',
};
static const u64 lbl_804798D8[3] = {
    'Plibl02', 'Plibl03', 'Plibl04',
};
static const u64 lbl_804798F0[3] = {
    'Plili02', 'Plili03', 'Plili04',
};
static const u64 lbl_80479908[3] = {
    'Pblk01', 'Pblk02', 'Pblk03',
};
static const u64 lbl_80479920[3][4] = {
    {'P2pli01', 'P2pli02', 0, 0},
    {'P3pli01', 'P3pli02', 'P3pli03', 0},
    {'P4pli01', 'P4pli02', 'P4pli03', 'P4pli04'},
};

// The frame a row starts to slide in: each row starts `step` frames after the one before it.
static inline s32 rowStart(s32 row, s32 step) {
    return row * step;
}

// A pane's initial alpha scaled by rate. The constructor fades every pane
// out with rate 0.0f: the original still multiplies (the constants reloaded
// for each loop), as in the twin game/adv_entry_screen_803E1668.cpp.
static inline u8 fadeAlpha(u8 alpha, f32 rate) {
    return alpha * rate;
}

// Sets the 2-bit field `player` of root->field_0x83 to `kind`.
static inline void setPlayerKind(GameRoot_8049EF20* root, s32 player, u8 kind) {
    root->field_0x83 &= ~(u8)(3 << (2 * player));
    root->field_0x83 |= (u8)(kind << (2 * player));
}

static inline s16 nextUnconnected(s16 start, s32 last) {
    s16 cur = start;
    for (s32 i = 0; i <= last; i++) {
        cur++;
        if (cur > last) {
            cur = 0;
        }
        if (!(gGameRoot_8053AAF8->mPlayerMask & (u8)(1 << (cur + 4)))) {
            return cur;
        }
        if (cur == start) {
            return -1;
        }
    }
    return -1;
}

// Sets bit `i` of gGameRoot_8053AAF8->mPlayerMask and the 2-bit field `i` of
// field_0x83 to 1 for the field_0x1ac + 2 players that take part, and clears
// both for the others.
static inline void setEntries(ConnectScreen_804B0F10* self) {
    for (s32 i = 0; i < 4; i++) {
        if (i < self->field_0x1ac + 2) {
            gGameRoot_8053AAF8->mPlayerMask |= (u8)(1 << i);
            setPlayerKind(gGameRoot_8053AAF8, i, 1);
        } else {
            gGameRoot_8053AAF8->mPlayerMask &= ~(u8)(1 << i);
            setPlayerKind(gGameRoot_8053AAF8, i, 0);
        }
    }
}

// The menu cursor's blink counters, stepped at the start of a menu state.
static inline void stepBlink(ConnectScreen_804B0F10* self) {
    if (self->field_0x240[0] != 0) {
        self->field_0x240[0]++;
        if (self->field_0x240[0] > 10) {
            self->field_0x240[0] = 0;
        }
    }
    self->field_0x210[0]++;
    if (self->field_0x210[0] >= 30) {
        self->field_0x210[0] = 0;
    }
}

static inline void updateHandicapCursor(ConnectScreen_804B0F10* self, s32 i) {
    if (i <= self->field_0x1ac + 1) {
        if (self->field_0x1b0[i] < 3) {
            self->mHandicapScreen_0x10->search(lbl_804793B8[i])->hide();
            self->mHandicapScreen_0x10->search(lbl_804793D8[i])->show();
            self->mHandicapScreen_0x10->search(lbl_804793F8[i])->hide();
        } else if (self->field_0x1b0[i] == 3) {
            self->mHandicapScreen_0x10->search(lbl_804793B8[i])->hide();
            self->mHandicapScreen_0x10->search(lbl_804793D8[i])->show();
            self->mHandicapScreen_0x10->search(lbl_804793F8[i])->show();
        } else {
            self->mHandicapScreen_0x10->search(lbl_804793B8[i])->show();
            self->mHandicapScreen_0x10->search(lbl_804793D8[i])->hide();
            self->mHandicapScreen_0x10->search(lbl_804793F8[i])->hide();
        }
    } else {
        self->mHandicapScreen_0x10->search(lbl_804793B8[i])->hide();
        self->mHandicapScreen_0x10->search(lbl_804793D8[i])->hide();
        self->mHandicapScreen_0x10->search(lbl_804793F8[i])->hide();
    }
    s32 state = self->field_0x1b0[i];
    if (state <= 3) {
        f32 x = self->mHandicapScreen_0x10->search(lbl_804793D8[i])->getBounds()->i.x;
        self->mHandicapScreen_0x10->search(lbl_804793D8[i])->move(x, lbl_80543710[state]);
    }
}

// The cursor moved: restart its blink and play sound 0x26.
static inline void cursorMoved(ConnectScreen_804B0F10* self) {
    self->field_0x240[0] = 1;
    self->field_0x1d0[0] = 30;
    gAudioMgr_8053AF80->playSystemSound_80458880(0x26, -1);
}

static inline void stepCursorTimer(ConnectScreen_804B0F10* self) {
    self->field_0x1d0[0]++;
    if (self->field_0x1d0[0] >= 60) {
        self->field_0x1d0[0] = 0;
    }
}

// The centre of a pane of mEntryConScreen_0xc. Macros: the original evaluates the tag
// expression (table index, field_0x1ac and all) again for each search, and
// reads the size before the second search.
#define PANE_CENTRE_X(dst, tag)                                                    \
    do {                                                                           \
        f32 size = mEntryConScreen_0xc->search(tag)->getWidth();                             \
        dst = size / 2 + mEntryConScreen_0xc->search(tag)->getGlobalBounds().i.x;         \
    } while (0)
#define PANE_CENTRE_Y(dst, tag)                                                    \
    do {                                                                           \
        f32 size = mEntryConScreen_0xc->search(tag)->getHeight();                            \
        dst = size / 2 + mEntryConScreen_0xc->search(tag)->getGlobalBounds().i.y;         \
    } while (0)

// The rupee count of handicap field_0x1e0[i] as three digit textures.
inline void ConnectScreen_804B0F10::setRupeeDigits(s32 i) {
    s32 rupees = fn_80403070(field_0x1e0[i]);
    const ResTIMG* tex = (const ResTIMG*)getMain2DResource_804030C4('TIMG', lbl_804B0EE8[rupees / 100]);
    static_cast<J2DPicture*>(mHandicapScreen_0x10->search(lbl_804794B8[i]))->changeTexture(tex, 0);
    static_cast<J2DPicture*>(mHandicapScreen_0x10->search(lbl_804794D8[i]))->changeTexture(tex, 0);
    tex = (const ResTIMG*)getMain2DResource_804030C4('TIMG', lbl_804B0EE8[rupees % 100 / 10]);
    static_cast<J2DPicture*>(mHandicapScreen_0x10->search(lbl_80479478[i]))->changeTexture(tex, 0);
    static_cast<J2DPicture*>(mHandicapScreen_0x10->search(lbl_80479498[i]))->changeTexture(tex, 0);
    tex = (const ResTIMG*)getMain2DResource_804030C4('TIMG', lbl_804B0EE8[rupees % 10]);
    static_cast<J2DPicture*>(mHandicapScreen_0x10->search(lbl_80479438[i]))->changeTexture(tex, 0);
    static_cast<J2DPicture*>(mHandicapScreen_0x10->search(lbl_80479458[i]))->changeTexture(tex, 0);
}

// The fn_8040305C - 1 markers of player i in the four marker tables.
inline void ConnectScreen_804B0F10::setMarkers(s32 i) {
    s32 j;
    s32 count = fn_8040305C(field_0x1f0[i]) - 1;
    for (j = 0; j < 6; j++) {
        if (j < count) {
            mHandicapScreen_0x10->search(lbl_804795C0[i][j])->show();
            mHandicapScreen_0x10->search(lbl_80479680[i][j])->show();
            mHandicapScreen_0x10->search(lbl_80479740[i][j])->hide();
            mHandicapScreen_0x10->search(lbl_80479800[i][j])->hide();
        } else if (j == count) {
            mHandicapScreen_0x10->search(lbl_804795C0[i][j])->hide();
            mHandicapScreen_0x10->search(lbl_80479680[i][j])->hide();
            mHandicapScreen_0x10->search(lbl_80479740[i][j])->show();
            mHandicapScreen_0x10->search(lbl_80479800[i][j])->show();
        } else {
            mHandicapScreen_0x10->search(lbl_804795C0[i][j])->hide();
            mHandicapScreen_0x10->search(lbl_80479680[i][j])->hide();
            mHandicapScreen_0x10->search(lbl_80479740[i][j])->hide();
            mHandicapScreen_0x10->search(lbl_80479800[i][j])->hide();
        }
    }
}

// Screen coordinates (640 x 480 layout scaled to 280 x 210) of a point on
// the current render mode.
static inline f32 toSpriteX(f32 x) {
    return 280.0f * x / (s32)JUTVideo::getManager()->getRenderMode()->fbWidth;
}

static inline f32 toSpriteY(f32 y) {
    return 210.0f * (8.0f + y) / (s32)JUTVideo::getManager()->getRenderMode()->efbHeight;
}

// The same point scaled to 224 x 168 (the effect layer).
static inline f32 toEffectX(f32 x) {
    return 224.0f * x / (s32)JUTVideo::getManager()->getRenderMode()->fbWidth;
}

static inline f32 toEffectY(f32 y) {
    return 168.0f * (8.0f + y) / (s32)JUTVideo::getManager()->getRenderMode()->efbHeight;
}

// FIXME: 99.55 %, regalloc-only; behaviour clean.
// Registers only, in most loops (e.g. the first loop's array
// pointers are r24 / r27 in the original, r27 / r28 here).
// Builds the seven screens and their panes' start state (structure as the
// twin AdvEntryScreen_804B0B00::AdvEntryScreen_804B0B00, game/adv_entry_screen_803E1668.cpp).
ConnectScreen_804B0F10::ConnectScreen_804B0F10() {
    field_0x1a4 = 0;
    field_0x1a8 = 0;
    field_0x1ac = lbl_80529DEC.field_0x23d;
    mConnectedCount_0x1c0 = 0;
    field_0x252 = 0;
    field_0x25b = 0;
    field_0x25c = 0;
    mPrevState_0x1c8 = 0;
    mState_0x1c4 = 0;
    mNextState_0x1cc = 0;
    for (int i = 0; i < 4; i++) {
        field_0x1d0[i] = 0;
        field_0x1e0[i] = fn_80403414(i);
        field_0x1f0[i] = fn_804033D4(i);
        field_0x200[i] = fn_8040336C(i);
        field_0x210[i] = 0;
        field_0x1b0[i] = 1;
        field_0x240[i] = 0;
    }
    field_0x248 = 0;
    field_0x24a = 0;
    mFadeState_0x25e = 0;
    mFadeAlpha_0x25d = 0;
    field_0x24c = 0;
    field_0x350 = 4;

    mScreen = new J2DScreen;
    mScreen->setPriority("bat_n_player.blo", 0x1100000, lbl_80529DEC.mEntryArchive_0x28);
    mEntryScreen_0x8 = new J2DScreen;
    mEntryScreen_0x8->setPriority("bat_entry.blo", 0x1100000, lbl_80529DEC.mEntryArchive_0x28);
    mEntryConScreen_0xc = new J2DScreen;
    mEntryConScreen_0xc->setPriority("bat_entry_con.blo", 0x1100000, lbl_80529DEC.mEntryArchive_0x28);
    mHandicapScreen_0x10 = new J2DScreen;
    mHandicapScreen_0x10->setPriority("handicap.blo", 0x1100000, lbl_80529DEC.mEntryArchive_0x28);
    mBackScreen_0x14 = new J2DScreen;
    mBackScreen_0x14->setPriority("bat_back.blo", 0x1100000, lbl_80529DEC.mEntryArchive_0x28);
    for (int i = 0; i < 4; i++) {
        mArrowAnimScreens_0x18[i] = new J2DScreen;
        mArrowAnimScreens_0x18[i]->setPriority("entry_arrow_anim.blo", 0x1100000, lbl_80529DEC.mEntryArchive_0x28);
        mConnectAnimScreens_0x28[i] = new J2DScreen;
        mConnectAnimScreens_0x28[i]->setPriority("entry_connect_anim.blo", 0x1100000, lbl_80529DEC.mEntryArchive_0x28);
        static_cast<J2DPicture*>(mConnectAnimScreens_0x28[i]->search('Pccaa00'))
            ->setBlackWhite(JUtility::TColor(0x82, 0x82, 0xA0, 0xFF), JUtility::TColor(0x82, 0x82, 0xA0, 0x00));
    }
    OSInitFastCast();
    void* arrowAnm = getEntryArchiveResource_804031C4('SCRN', "entry_arrow_anim.bck");
    void* connectAnm = getEntryArchiveResource_804031C4('SCRN', "entry_connect_anim.bck");
    for (int i = 0; i < 4; i++) {
        mArrowAnms_0x38[i] = static_cast<J2DAnmTransform*>(J2DAnmLoaderDataBase::load(arrowAnm));
        mConnectAnms_0x48[i] = static_cast<J2DAnmTransform*>(J2DAnmLoaderDataBase::load(connectAnm));
        mArrowAnimScreens_0x18[i]->search('NULL_001')->setAnimation(mArrowAnms_0x38[i]);
        mConnectAnimScreens_0x28[i]->search('Ndatay00')->setAnimation(mConnectAnms_0x48[i]);
        field_0x220[i] = 0;
        field_0x230[i] = 0;
        mEntryScreen_0x8->search(lbl_80479378[i])->hide();
    }
    field_0x24e = -1;
    field_0x250 = -1;

    // mScreen: the initial alphas, then every pane faded out.
    for (int i = 0; i < 20; i++) {
        field_0x25f[i] = mScreen->search(lbl_80478B18[i])->getAlpha();
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 6; j++) {
            field_0x273[i][j] = mScreen->search(lbl_80478BB8[i][j])->getAlpha();
        }
    }
    for (int i = 0; i < 24; i++) {
        field_0x285[i] = mScreen->search(lbl_80478C48[i])->getAlpha();
    }
    for (int i = 0; i < 18; i++) {
        field_0x29d[i] = mScreen->search(lbl_80478D08[i])->getAlpha();
    }
    for (int i = 0; i < 20; i++) {
        mScreen->search(lbl_80478B18[i])->setAlpha(fadeAlpha(field_0x25f[i], 0.0f));
    }
    // Four rows over the three-row table (the twin's 4 x 6 loop): the
    // original reads row 3 from the next table and field_0x285.
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 6; j++) {
            mScreen->search(lbl_80478BB8[i][j])->setAlpha(fadeAlpha(field_0x273[i][j], 0.0f));
        }
    }
    for (int i = 0; i < 24; i++) {
        mScreen->search(lbl_80478C48[i])->setAlpha(fadeAlpha(field_0x285[i], 0.0f));
    }
    for (int i = 0; i < 18; i++) {
        mScreen->search(lbl_80478D08[i])->setAlpha(fadeAlpha(field_0x29d[i], 0.0f));
    }
    field_0x258 = 156;
    mPscuro02X_0xec = mScreen->search('Pscuro02')->getBounds()->i.x;
    mPscuro02Y_0xf0 = mScreen->search('Pscuro02')->getBounds()->i.y;
    mPmbabb07X_0x108 = mScreen->search('Pmbabb07')->getBounds()->i.x;
    mPmbabb07Y_0x10c = mScreen->search('Pmbabb07')->getBounds()->i.y;
    field_0x110 = 0.0f;
    field_0x114 = 0.0f;
    mPnopbX_0x118[0] = mScreen->search('Pnopb08')->getBounds()->i.x;
    mPnopbY_0x124[0] = mScreen->search('Pnopb08')->getBounds()->i.y;
    field_0x130[0] = 0.0f;
    mPnopbX_0x118[1] = mScreen->search('Pnopb12')->getBounds()->i.x;
    mPnopbY_0x124[1] = mScreen->search('Pnopb12')->getBounds()->i.y;
    field_0x130[1] = 0.0f;
    mPnopbX_0x118[2] = mScreen->search('Pnopb16')->getBounds()->i.x;
    mPnopbY_0x124[2] = mScreen->search('Pnopb16')->getBounds()->i.y;
    field_0x130[2] = 0.0f;
    mNdata02X_0x13c = mScreen->search('Ndata02')->getBounds()->i.x;
    mNdata02Y_0x140 = mScreen->search('Ndata02')->getBounds()->i.y;
    field_0x144 = 0.0f;
    mNdata05X_0x148 = mScreen->search('Ndata05')->getBounds()->i.x;
    mNdata05Y_0x14c = mScreen->search('Ndata05')->getBounds()->i.y;
    mNdata07X_0x150 = mScreen->search('Ndata07')->getBounds()->i.x;
    mNdata07Y_0x154 = mScreen->search('Ndata07')->getBounds()->i.y;
    field_0x158 = 0.0f;

    // mEntryScreen_0x8 (the entry screen).
    for (int i = 0; i < 4; i++) {
        mEntryScreen_0x8->search(lbl_80479238[i])->hide();
        for (int j = 0; j < 2; j++) {
            mEntryScreen_0x8->search(lbl_804792F8[i][j])->hide();
        }
    }
    for (int i = 0; i < 11; i++) {
        field_0x2af[i] = mEntryScreen_0x8->search(lbl_80478D98[i])->getAlpha();
    }
    for (int i = 0; i < 6; i++) {
        field_0x2ba[i] = mEntryScreen_0x8->search(lbl_80478DF0[i])->getAlpha();
    }
    for (int i = 0; i < 34; i++) {
        field_0x2c4[i] = mEntryScreen_0x8->search(lbl_80478E20[i])->getAlpha();
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 9; j++) {
            field_0x2ee[i][j] = mEntryScreen_0x8->search(lbl_80478F30[i][j])->getAlpha();
        }
    }
    field_0x253 = mEntryScreen_0x8->search(lbl_80479258[0])->getAlpha();
    field_0x254 = mEntryScreen_0x8->search(lbl_80479278[0])->getAlpha();
    field_0x255 = mEntryScreen_0x8->search(lbl_80479298[0])->getAlpha();
    for (int i = 0; i < 11; i++) {
        mEntryScreen_0x8->search(lbl_80478D98[i])->setAlpha(fadeAlpha(field_0x2af[i], 0.0f));
    }
    for (int i = 0; i < 6; i++) {
        mEntryScreen_0x8->search(lbl_80478DF0[i])->setAlpha(fadeAlpha(field_0x2ba[i], 0.0f));
    }
    for (int i = 0; i < 34; i++) {
        mEntryScreen_0x8->search(lbl_80478E20[i])->setAlpha(fadeAlpha(field_0x2c4[i], 0.0f));
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 9; j++) {
            mEntryScreen_0x8->search(lbl_80478F30[i][j])->setAlpha(fadeAlpha(field_0x2ee[i][j], 0.0f));
        }
    }
    JUTResFont* font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Tten02'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Tten01'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Ttkg02'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Ttkg01'))->setFont(font);
    getMessageText_803832BC(static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Tten02'))->getStringPtr(), 0xA6, 0, NULL, NULL);
    getMessageText_803832BC(static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Tten01'))->getStringPtr(), 0xA6, 0, NULL, NULL);
    mEntryNdata03X_0x94 = mEntryScreen_0x8->search('Ndata03')->getBounds()->i.x;
    mEntryNdata03Y_0x98 = mEntryScreen_0x8->search('Ndata03')->getBounds()->i.y;
    field_0x9c = 0.0f;
    mEntryNdata05X_0xa0 = mEntryScreen_0x8->search('Ndata05')->getBounds()->i.x;
    mEntryNdata05Y_0xa4 = mEntryScreen_0x8->search('Ndata05')->getBounds()->i.y;
    field_0xa8 = 0.0f;
    mEntryNdata06X_0xac = mEntryScreen_0x8->search('Ndata06')->getBounds()->i.x;
    mEntryNdata06Y_0xb0 = mEntryScreen_0x8->search('Ndata06')->getBounds()->i.y;
    field_0xb4 = 0.0f;
    field_0xb8 = 0.0f;
    mEntryPpllbkX_0xbc[0] = mEntryScreen_0x8->search('Ppllbk02')->getBounds()->i.x;
    mEntryPpllbkY_0xcc[0] = mEntryScreen_0x8->search('Ppllbk02')->getBounds()->i.y;
    field_0xdc[0] = 0.0f;
    mEntryPpllbkX_0xbc[1] = mEntryScreen_0x8->search('Ppllbk12')->getBounds()->i.x;
    mEntryPpllbkY_0xcc[1] = mEntryScreen_0x8->search('Ppllbk12')->getBounds()->i.y;
    field_0xdc[1] = 0.0f;
    mEntryPpllbkX_0xbc[2] = mEntryScreen_0x8->search('Ppllbk22')->getBounds()->i.x;
    mEntryPpllbkY_0xcc[2] = mEntryScreen_0x8->search('Ppllbk22')->getBounds()->i.y;
    field_0xdc[2] = 0.0f;
    mEntryPpllbkX_0xbc[3] = mEntryScreen_0x8->search('Ppllbk32')->getBounds()->i.x;
    mEntryPpllbkY_0xcc[3] = mEntryScreen_0x8->search('Ppllbk32')->getBounds()->i.y;
    field_0xdc[3] = 0.0f;

    // mEntryConScreen_0xc (the connect screen).
    for (int i = 0; i < 20; i++) {
        field_0x312[i] = mEntryConScreen_0xc->search(lbl_80479050[i])->getAlpha();
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5; j++) {
            field_0x326[i][j] = mEntryConScreen_0xc->search(lbl_804790F0[i][j])->getAlpha();
        }
    }
    for (int i = 0; i < 26; i++) {
        field_0x335[i] = mEntryConScreen_0xc->search(lbl_80479168[i])->getAlpha();
    }
    for (int i = 0; i < 20; i++) {
        mEntryConScreen_0xc->search(lbl_80479050[i])->setAlpha(fadeAlpha(field_0x312[i], 0.0f));
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5; j++) {
            mEntryConScreen_0xc->search(lbl_804790F0[i][j])->setAlpha(fadeAlpha(field_0x326[i][j], 0.0f));
        }
    }
    for (int i = 0; i < 26; i++) {
        mEntryConScreen_0xc->search(lbl_80479168[i])->setAlpha(fadeAlpha(field_0x335[i], 0.0f));
    }
    mConPmbabb07X_0x15c = mEntryConScreen_0xc->search('Pmbabb07')->getBounds()->i.x;
    mConPmbabb07Y_0x160 = mEntryConScreen_0xc->search('Pmbabb07')->getBounds()->i.y;
    field_0x164 = 0.0f;
    field_0x168 = 0.0f;
    field_0x16c[0] = mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.x;
    field_0x178[0] = mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.y;
    field_0x184[0] = 0.0f;
    field_0x16c[1] = mEntryConScreen_0xc->search('Phanb04')->getBounds()->i.x;
    field_0x178[1] = mEntryConScreen_0xc->search('Phanb04')->getBounds()->i.y;
    field_0x184[1] = 0.0f;
    field_0x16c[2] = mEntryConScreen_0xc->search('Prub04')->getBounds()->i.x;
    field_0x178[2] = mEntryConScreen_0xc->search('Prub04')->getBounds()->i.y;
    field_0x184[2] = 0.0f;
    mConPlibkk03X_0x190 = mEntryConScreen_0xc->search('Plibkk03')->getBounds()->i.x;
    mConPlibkk03Y_0x194 = mEntryConScreen_0xc->search('Plibkk03')->getBounds()->i.y;
    field_0x198 = 0.0f;
    field_0x259 = 156;
    mConPscuro02X_0xf4 = mEntryConScreen_0xc->search('Pscuro02')->getBounds()->i.x;
    mConPscuro02Y_0xf8 = mEntryConScreen_0xc->search('Pscuro02')->getBounds()->i.y;
    field_0xfc[0] = mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.y;
    field_0xfc[1] = mEntryConScreen_0xc->search('Phanb04')->getBounds()->i.y;
    field_0xfc[2] = mEntryConScreen_0xc->search('Prub04')->getBounds()->i.y;
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mEntryConScreen_0xc->search('Trule01'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mEntryConScreen_0xc->search('Than01'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mEntryConScreen_0xc->search('Tsta01'))->setFont(font);
    mEntryConScreen_0xc->search('P1pli01')->hide();
    mEntryConScreen_0xc->search('P2pli01')->hide();
    mEntryConScreen_0xc->search('P2pli02')->hide();
    mEntryConScreen_0xc->search('P3pli01')->hide();
    mEntryConScreen_0xc->search('P3pli02')->hide();
    mEntryConScreen_0xc->search('P3pli03')->hide();
    mEntryConScreen_0xc->search('P4pli01')->hide();
    mEntryConScreen_0xc->search('P4pli02')->hide();
    mEntryConScreen_0xc->search('P4pli03')->hide();
    mEntryConScreen_0xc->search('P4pli04')->hide();
    mEntryConScreen_0xc->search('Pgba02')->hide();
    mEntryConScreen_0xc->search('Pcon02')->show();

    // mHandicapScreen_0x10 (the handicap screen).
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr01'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr02'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr03'))->setFont(font);
    font = lbl_8053AD78->mFont;
    static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr04'))->setFont(font);
    getMessageText_803832BC(static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr01'))->getStringPtr(), 0xF5, 0, NULL, NULL);
    getMessageText_803832BC(static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr02'))->getStringPtr(), 0xF5, 0, NULL, NULL);
    getMessageText_803832BC(static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr03'))->getStringPtr(), 0xF5, 0, NULL, NULL);
    getMessageText_803832BC(static_cast<J2DTextBox*>(mHandicapScreen_0x10->search('Tstr04'))->getStringPtr(), 0xF5, 0, NULL, NULL);
    field_0x25a = 156;
    mPaccur02X_0x19c = mHandicapScreen_0x10->search('Paccur02')->getBounds()->i.x;
    mPaccur02Y_0x1a0 = mHandicapScreen_0x10->search('Paccur02')->getBounds()->i.y;
    mPthabb07Pane_0x60 = new PaneCtrl_804AF86C;
    mPthabb07Pane_0x60->setPane_80402F04(mHandicapScreen_0x10->search('Pthabb07'));
    mPstrbPanes_0x64[0] = new PaneCtrl_804AF86C;
    mPstrbPanes_0x64[0]->setPane_80402F04(mHandicapScreen_0x10->search('Pstrb14'));
    mPstrbPanes_0x64[1] = new PaneCtrl_804AF86C;
    mPstrbPanes_0x64[1]->setPane_80402F04(mHandicapScreen_0x10->search('Pstrb24'));
    mPstrbPanes_0x64[2] = new PaneCtrl_804AF86C;
    mPstrbPanes_0x64[2]->setPane_80402F04(mHandicapScreen_0x10->search('Pstrb34'));
    mPstrbPanes_0x64[3] = new PaneCtrl_804AF86C;
    mPstrbPanes_0x64[3]->setPane_80402F04(mHandicapScreen_0x10->search('Pstrb44'));
    mButtonGuidePane_0x74 = lbl_8053AED8->field_0x8;
    const ResTIMG* tex = (const ResTIMG*)getMain2DResource_804030C4('TIMG', "kk_kettei_01.bti");
    lbl_8053AED8->fn_80440D78(tex);
    lbl_8053AED8->fn_80440CE4((const ResTIMG*)getMain2DResource_804030C4('TIMG', "kk_modoru_01.bti"));
    field_0x58 = new RuleScreen_804B16A8;
    tex = (const ResTIMG*)getMain2DResource_804030C4('TIMG', "kk_black.bti");
    mFadePicture_0x5c = new J2DPicture(tex);
    mFadePicture_0x5c->setBlackWhite(JUtility::TColor(0x000000FF), JUtility::TColor(0x00000000));
    field_0x88 = 0.0f;
    field_0x8c = 0.0f;
    field_0x90 = 0.0f;
    for (int i = 0; i < 4; i++) {
        mPlayerSoundObjs_0x78[i] = new PlayerSoundObj_804B20F8(i, NULL, NULL, 8);
    }
}

ConnectScreen_804B0F10::~ConnectScreen_804B0F10() {
    delete mEntryScreen_0x8;
    mEntryScreen_0x8 = NULL;
    delete mScreen;
    mScreen = NULL;
    delete mEntryConScreen_0xc;
    mEntryConScreen_0xc = NULL;
    delete mHandicapScreen_0x10;
    mHandicapScreen_0x10 = NULL;
    delete mBackScreen_0x14;
    mBackScreen_0x14 = NULL;
    for (s32 i = 0; i < 4; i++) {
        delete mArrowAnimScreens_0x18[i];
        mArrowAnimScreens_0x18[i] = NULL;
        delete mArrowAnms_0x38[i];
        mArrowAnms_0x38[i] = NULL;
        delete mConnectAnimScreens_0x28[i];
        mConnectAnimScreens_0x28[i] = NULL;
        delete mConnectAnms_0x48[i];
        mConnectAnms_0x48[i] = NULL;
    }
    delete mPthabb07Pane_0x60;
    mPthabb07Pane_0x60 = NULL;
    for (s32 i = 0; i < 4; i++) {
        delete mPstrbPanes_0x64[i];
        mPstrbPanes_0x64[i] = NULL;
    }
    delete field_0x58;
    field_0x58 = NULL;
    delete mFadePicture_0x5c;
    mFadePicture_0x5c = NULL;
    for (s32 i = 0; i < 4; i++) {
        delete mPlayerSoundObjs_0x78[i];
        mPlayerSoundObjs_0x78[i] = NULL;
    }
}

void ConnectScreen_804B0F10::fn_803FC5E4(u8 flag) {
    lbl_8053AEC0->fn_804310CC();
    if (flag) {
        mState_0x1c4 = 7;
        fn_803F267C();
    } else {
        if (lbl_8053AD30->fn_8030A308(getPlayerInputSlot_8030AAF4(0)) && lbl_8053AD30->fn_8030A308(getPlayerInputSlot_8030AAF4(1))) {
            field_0x1ac = 0;
            for (s32 i = 2; i < 4; i++) {
                if (!lbl_8053AD30->fn_8030A308(getPlayerInputSlot_8030AAF4(i))) {
                    break;
                }
                field_0x1ac++;
            }
        }
        mState_0x1c4 = 0;
        fn_803F3324();
    }
    field_0x350 = 4;
}

void ConnectScreen_804B0F10::fn_803FC46C() {
    gGameRoot2_8053AB10->setPort_8013B490();
    mBackScreen_0x14->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
    if (mState_0x1c4 != 13) {
        (this->*lbl_804B0E4C[mState_0x1c4])();
    } else {
        (this->*lbl_804B0E4C[mPrevState_0x1c8])();
    }
    drawFade();
}

void ConnectScreen_804B0F10::fn_803FC304() {
    mConnectedCount_0x1c0 = 0;
    for (s32 i = 0; i < 4; i++) {
        if (i <= field_0x1ac + 1) {
            if (lbl_8053AD30->fn_8030A308(getPlayerInputSlot_8030AAF4(i))) {
                gGameRoot_8053AAF8->mPlayerMask |= (u8)(1 << (i + 4));
                mConnectedCount_0x1c0++;
            } else {
                gGameRoot_8053AAF8->mPlayerMask &= ~(u8)(1 << (i + 4));
            }
        } else {
            gGameRoot_8053AAF8->mPlayerMask &= ~(u8)(1 << (i + 4));
        }
    }
    if (mFadeState_0x25e == 0 || mState_0x1c4 == 4) {
        if (mState_0x1c4 != 13) {
            (this->*lbl_804B0D14[mState_0x1c4])();
        } else {
            (this->*lbl_804B0D14[mPrevState_0x1c8])();
        }
        for (s32 i = 0; i < 4; i++) {
            mPlayerSoundObjs_0x78[i]->fn_80456154();
        }
    }
}

static inline void slideAndFade(ConnectScreen_804B0F10* self, int start, int duration, f32 dist, f32& out, const u64* tags, const u8* alphas, int count) {
    if (self->field_0x240[0] > start) {
        if (self->field_0x240[0] < start + duration) {
            int rem = duration - (self->field_0x240[0] - start);
            out = dist * ((f32)(rem * rem) / (f32)(duration * duration));
            f32 alpha = (f32)(self->field_0x240[0] - start) / (f32)duration;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < count; i++) {
                self->mScreen->search(tags[i])->setAlpha(fadeAlpha(alphas[i], alpha));
            }
        } else {
            out = 0.0f;
            for (int i = 0; i < count; i++) {
                self->mScreen->search(tags[i])->setAlpha(fadeAlpha(alphas[i], 1.0f));
            }
        }
    }
}

static inline void slideAndFade2(ConnectScreen_804B0F10* self, int start, int duration, f32 dist, f32& out1, f32& out2, const u64* tags1, const u8* alphas1, int count1, const u64* tags2, const u8* alphas2, int count2) {
    if (self->field_0x240[0] > start) {
        if (self->field_0x240[0] < start + duration) {
            int rem = duration - (self->field_0x240[0] - start);
            out1 = out2 = dist * ((f32)(rem * rem) / (f32)(duration * duration));
            f32 alpha = (f32)(self->field_0x240[0] - start) / (f32)duration;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < count1; i++) {
                self->mScreen->search(tags1[i])->setAlpha(fadeAlpha(alphas1[i], alpha));
            }
            for (int i = 0; i < count2; i++) {
                self->mScreen->search(tags2[i])->setAlpha(fadeAlpha(alphas2[i], alpha));
            }
        } else {
            out1 = out2 = 0.0f;
            for (int i = 0; i < count1; i++) {
                self->mScreen->search(tags1[i])->setAlpha(fadeAlpha(alphas1[i], 1.0f));
            }
            for (int i = 0; i < count2; i++) {
                self->mScreen->search(tags2[i])->setAlpha(fadeAlpha(alphas2[i], 1.0f));
            }
        }
    }
}

static inline void slideOnly(ConnectScreen_804B0F10* self, int start, int duration, f32 dist, f32& out) {
    if (self->field_0x240[0] > start) {
        if (self->field_0x240[0] < start + duration) {
            int rem = duration - (self->field_0x240[0] - start);
            out = dist * ((f32)(rem * rem) / (f32)(duration * duration));
        } else {
            out = 0.0f;
        }
    }
}

// The inner loops swap their counter and pointer registers; .sdata2 @NNN names.
// Update state 0: slides the player-count screen mScreen in and fades it
// up (field_0x240[0] counts the frames: the title from 0 to 25, the box
// from 25 to 45, the three count rows 5 frames apart, the rest from 0 to
// 15), then enters state 1 at 75.
// FIXME: 98.90 %, missing/extra; behaviour near.
void ConnectScreen_804B0F10::fn_803FB9E4() {
    field_0x240[0]++;
    slideAndFade(this, 0, 25, -150.0f, field_0x110, lbl_80478B18, field_0x25f, 20);
    slideOnly(this, 25, 20, -100.0f, field_0x114);
    for (int i = 0; i < 3; i++) {
        if (field_0x240[0] > i * 5) {
            if (field_0x240[0] < i * 5 + 10) {
                s32 d = 10 - (field_0x240[0] - rowStart(i, 5));
                field_0x130[i] = -350.0f * ((f32)(d * d) / 100.0f);
                f32 alpha = (f32)(field_0x240[0] - rowStart(i, 5)) / 10.0f;
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                for (int j = 0; j < 6; j++) {
                    mScreen->search(lbl_80478BB8[i][j])->setAlpha(fadeAlpha(field_0x273[i][j], alpha));
                }
            } else {
                field_0x130[i] = 0.0f;
                for (int j = 0; j < 6; j++) {
                    mScreen->search(lbl_80478BB8[i][j])->setAlpha(fadeAlpha(field_0x273[i][j], 1.0f));
                }
            }
        }
    }
    slideAndFade2(this, 0, 15, 400.0f, field_0x144, field_0x158, lbl_80478C48, field_0x285, 24, lbl_80478D08, field_0x29d, 18);
    if (field_0x240[0] >= 75) {
        field_0x240[0] = 0;
        fn_803F3310();
    }
    mScreen->search('Pmbabb07')->move(mPmbabb07X_0x108, mPmbabb07Y_0x10c + field_0x110);
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0x114);
    // The y of each row is read one element on (the original reads
    // mPnopbY_0x124[1..3], the last one being field_0x130[0]).
    mScreen->search('Pnopb08')->move(mPnopbX_0x118[0] + field_0x130[0], mPnopbY_0x124[1]);
    mScreen->search('Pnopb12')->move(mPnopbX_0x118[1] + field_0x130[1], mPnopbY_0x124[2]);
    mScreen->search('Pnopb16')->move(mPnopbX_0x118[2] + field_0x130[2], field_0x130[0]);
    mScreen->search('Ndata02')->move(mNdata02X_0x13c + field_0x144, mNdata02Y_0x140);
    mScreen->search('Ndata05')->move(mNdata05X_0x148 + field_0x158, mNdata05Y_0x14c);
    mScreen->search('Ndata07')->move(mNdata07X_0x150 + field_0x158, mNdata07Y_0x154);
    f32 y = mScreen->search('Pscuro02')->getBounds()->i.y;
    mScreen->search('Pscuro02')->move(mPscuro02X_0xec + field_0x130[field_0x1ac], y);
}

void ConnectScreen_804B0F10::fn_803FB6F4() {
    stepBlink(this);
    if (lbl_8053AD30->fn_80309C4C(0x1100, 1)) {
        field_0x1a8 = 0;
        gGameRoot_8053AAF8->field_0x7e = 1;
        if (mConnectedCount_0x1c0 == field_0x1ac + 2) {
            for (s32 i = 0; i < 4; i++) {
                if (i < field_0x1ac + 2) {
                    gGameRoot_8053AAF8->mPlayerMask |= (u8)(1 << i);
                    setPlayerKind(gGameRoot_8053AAF8, i, 1);
                } else {
                    gGameRoot_8053AAF8->mPlayerMask &= ~(u8)(1 << i);
                    setPlayerKind(gGameRoot_8053AAF8, i, 0);
                }
            }
            mNextState_0x1cc = 13;
        }
        fn_803F32E8();
        if (field_0x1ac != lbl_80529DEC.field_0x23d) {
            for (s32 i = 0; i < 4; i++) {
                lbl_80529DEC.field_0x140[i] = 0;
            }
            lbl_80529DEC.field_0x64 = -1;
            lbl_80529DEC.fn_80403680();
        }
        lbl_80529DEC.field_0x23d = field_0x1ac;
        gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
    } else if (lbl_8053AD30->fn_80309C4C(0x200, 1)) {
        field_0x350 = 2;
        gAudioMgr_8053AF80->playSystemSound_80458880(12, -1);
    } else if (lbl_8053AD30->fn_80309A9C(4, 1)) {
        field_0x1ac++;
        if (field_0x1ac >= 3) {
            field_0x1ac = 0;
        }
        cursorMoved(this);
    } else if (lbl_8053AD30->fn_80309A9C(8, 1)) {
        field_0x1ac--;
        if (field_0x1ac < 0) {
            field_0x1ac = 2;
        }
        cursorMoved(this);
    }
    stepCursorTimer(this);
}

static inline void slideOutOnly(ConnectScreen_804B0F10* self, int start, int duration, f32 dist, f32& out) {
    if (self->field_0x240[0] > start) {
        if (self->field_0x240[0] < start + duration) {
            int t = self->field_0x240[0] - start;
            out = dist * ((f32)(t * t) / (f32)(duration * duration));
        } else {
            out = dist;
        }
    }
}

// FIXME(shotgun): 97.56 %, missing/extra; behaviour near.
// Ours uses a 0x70-byte frame instead of 0x80 and one fewer immediate 5.
void ConnectScreen_804B0F10::fn_803FAA88() {
    s32 others[2];
    s32* dst = others;
    for (s32 i = 0; i < 3; i++) {
        if (i != field_0x1ac) {
            *dst++ = i;
        }
    }
    field_0x240[0]++;
    if (field_0x240[0] > 20) {
        if (field_0x240[0] < 28) {
            field_0x110 = -150.0f * ((f32)((field_0x240[0] - 20) * (field_0x240[0] - 20)) / 64.0f);
            f32 alpha = (f32)(8 - (field_0x240[0] - 20)) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 20; i++) {
                mScreen->search(lbl_80478B18[i])->setAlpha(fadeAlpha(field_0x25f[i], alpha));
            }
        } else {
            field_0x110 = -150.0f;
            for (int i = 0; i < 20; i++) {
                mScreen->search(lbl_80478B18[i])->setAlpha(fadeAlpha(field_0x25f[i], 0.0f));
            }
        }
    }
    slideOutOnly(this, 0, 8, -100.0f, field_0x114);
    for (int i = 0; i < 2; i++) {
        if (field_0x240[0] > i * 5) {
            if (field_0x240[0] < i * 5 + 8) {
                s32 idx = others[i];
                field_0x130[idx] = -350.0f * ((f32)((field_0x240[0] - i * 5) * (field_0x240[0] - i * 5)) / 64.0f);
                f32 alpha = (f32)(8 - (field_0x240[0] - i * 5)) / 8.0f;
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                for (int j = 0; j < 6; j++) {
                    mScreen->search(lbl_80478BB8[idx][j])->setAlpha(fadeAlpha(field_0x273[idx][j], alpha));
                }
            } else {
                s32 idx = others[i];
                field_0x130[idx] = -350.0f;
                for (int j = 0; j < 6; j++) {
                    mScreen->search(lbl_80478BB8[idx][j])->setAlpha(fadeAlpha(field_0x273[idx][j], 0.0f));
                }
            }
        }
    }
    if (field_0x240[0] > 15) {
        if (field_0x240[0] < 23) {
            field_0x130[field_0x1ac] = -350.0f * ((f32)((field_0x240[0] - 15) * (field_0x240[0] - 15)) / 64.0f);
            s32 row = field_0x1ac;
            f32 alpha = (f32)(8 - (field_0x240[0] - 15)) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int j = 0; j < 6; j++) {
                mScreen->search(lbl_80478BB8[row][j])->setAlpha(fadeAlpha(field_0x273[row][j], alpha));
            }
        } else {
            field_0x130[field_0x1ac] = -350.0f;
            s32 row = field_0x1ac;
            for (int j = 0; j < 6; j++) {
                mScreen->search(lbl_80478BB8[row][j])->setAlpha(fadeAlpha(field_0x273[row][j], 0.0f));
            }
        }
    }
    if (field_0x240[0] > 15) {
        if (field_0x240[0] < 23) {
            field_0x144 = field_0x158 = 400.0f * ((f32)((field_0x240[0] - 15) * (field_0x240[0] - 15)) / 64.0f);
            f32 alpha = (f32)(8 - (field_0x240[0] - 15)) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 24; i++) {
                mScreen->search(lbl_80478C48[i])->setAlpha(fadeAlpha(field_0x285[i], alpha));
            }
            for (int i = 0; i < 18; i++) {
                mScreen->search(lbl_80478D08[i])->setAlpha(fadeAlpha(field_0x29d[i], alpha));
            }
        } else {
            field_0x144 = field_0x158 = 400.0f;
            for (int i = 0; i < 24; i++) {
                mScreen->search(lbl_80478C48[i])->setAlpha(fadeAlpha(field_0x285[i], 0.0f));
            }
            for (int i = 0; i < 18; i++) {
                mScreen->search(lbl_80478D08[i])->setAlpha(fadeAlpha(field_0x29d[i], 0.0f));
            }
        }
    }
    if (field_0x240[0] >= 28) {
        if (mNextState_0x1cc == 13) {
            if (mConnectedCount_0x1c0 == field_0x1ac + 2) {
                pool_80543748();
            } else {
                fn_803F2B78();
            }
        } else {
            field_0x25c = 0;
            (this->*lbl_804B0BDC[3])();
        }
    }
    if (field_0x240[0] >= 53) {
        field_0x240[0] = 0;
    }
    field_0x1d0[0]++;
    if (field_0x1d0[0] >= 30) {
        field_0x1d0[0] = 0;
    }
    mScreen->search('Pmbabb07')->move(mPmbabb07X_0x108, mPmbabb07Y_0x10c + field_0x110);
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0x114);
    mScreen->search('Pnopb08')->move(mPnopbX_0x118[0] + field_0x130[0], mPnopbY_0x124[1]);
    mScreen->search('Pnopb12')->move(mPnopbX_0x118[1] + field_0x130[1], mPnopbY_0x124[2]);
    mScreen->search('Pnopb16')->move(mPnopbX_0x118[2] + field_0x130[2], field_0x130[0]);
    mScreen->search('Ndata02')->move(mNdata02X_0x13c + field_0x144, mNdata02Y_0x140);
    mScreen->search('Ndata05')->move(mNdata05X_0x148 + field_0x158, mNdata05Y_0x14c);
    mScreen->search('Ndata07')->move(mNdata07X_0x150 + field_0x158, mNdata07Y_0x154);
    f32 y = mScreen->search('Pscuro02')->getBounds()->i.y;
    mScreen->search('Pscuro02')->move(mPscuro02X_0xec + field_0x130[field_0x1ac], y);
}

// FIXME: 99.15 %, missing/extra; behaviour near.
// The inner loops swap their counter and pointer registers; .sdata2 @NNN names.
// Update state 3: slides the GBA connection screen field_0x8 in and fades
// it up (field_0x240[0] counts the frames: the message box from 0 to 25,
// the title from 25 to 45, the player rows 5 frames apart), plays each
// connected player's pane animation (as fn_803F8AE4) once its row is in
// place, then enters state 5 at 75.
void ConnectScreen_804B0F10::fn_803F9EA8() {
    field_0x240[0]++;
    s32 frame = field_0x240[0];
    if (frame > 0) {
        if (frame < 25) {
            field_0x9c = -300.0f * ((f32)((25 - frame) * (25 - frame)) / 625.0f);
            field_0xa8 = -100.0f * ((f32)((25 - field_0x240[0]) * (25 - field_0x240[0])) / 625.0f);
            f32 alpha = (f32)field_0x240[0] / 25.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 34; i++) {
                mEntryScreen_0x8->search(lbl_80478E20[i])->setAlpha(fadeAlpha(field_0x2c4[i], alpha));
            }
            alpha = (f32)field_0x240[0] / 25.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 11; i++) {
                mEntryScreen_0x8->search(lbl_80478D98[i])->setAlpha(fadeAlpha(field_0x2af[i], alpha));
            }
        } else {
            field_0x9c = field_0xa8 = 0.0f;
            for (int i = 0; i < 34; i++) {
                mEntryScreen_0x8->search(lbl_80478E20[i])->setAlpha(fadeAlpha(field_0x2c4[i], 1.0f));
            }
            for (int i = 0; i < 11; i++) {
                mEntryScreen_0x8->search(lbl_80478D98[i])->setAlpha(fadeAlpha(field_0x2af[i], 1.0f));
            }
        }
    }
    if (field_0x240[0] > 25) {
        if (field_0x240[0] < 45) {
            field_0xb4 = -200.0f * ((f32)((20 - (field_0x240[0] - 25)) * (20 - (field_0x240[0] - 25))) / 400.0f);
            field_0xb8 = -200.0f * ((f32)((20 - (field_0x240[0] - 25)) * (20 - (field_0x240[0] - 25))) / 400.0f);
            f32 alpha = (f32)(field_0x240[0] - 25) / 20.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 6; i++) {
                mEntryScreen_0x8->search(lbl_80478DF0[i])->setAlpha(fadeAlpha(field_0x2ba[i], alpha));
            }
        } else {
            field_0xb4 = field_0xb8 = 0.0f;
            for (int i = 0; i < 6; i++) {
                mEntryScreen_0x8->search(lbl_80478DF0[i])->setAlpha(fadeAlpha(field_0x2ba[i], 1.0f));
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        if (field_0x240[0] > i * 5) {
            if (field_0x240[0] < i * 5 + 15) {
                field_0xdc[i] = 200.0f * ((f32)((15 - (field_0x240[0] - rowStart(i, 5))) * (15 - (field_0x240[0] - rowStart(i, 5)))) / 225.0f);
                f32 alpha = (f32)(field_0x240[0] - rowStart(i, 5)) / 15.0f;
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                for (int j = 0; j < 9; j++) {
                    mEntryScreen_0x8->search(lbl_80478F30[i][j])->setAlpha(fadeAlpha(field_0x2ee[i][j], alpha));
                }
            } else {
                field_0xdc[i] = 0.0f;
                for (int j = 0; j < 9; j++) {
                    mEntryScreen_0x8->search(lbl_80478F30[i][j])->setAlpha(fadeAlpha(field_0x2ee[i][j], 1.0f));
                }
            }
        }
    }
    field_0x248++;
    if (field_0x248 >= 100) {
        field_0x248 = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gGameRoot_8053AAF8->mPlayerMask & (u8)(1 << (i + 4))) && field_0xdc[i] == 0.0f) {
            field_0x210[i]++;
            if (field_0x210[i] >= 130) {
                field_0x210[i] = 100;
            }
            if (field_0x210[i] == 11) {
                mPlayerSoundObjs_0x78[i]->field_0x44 = 0;
                mPlayerSoundObjs_0x78[i]->field_0x45 = 0;
                mPlayerSoundObjs_0x78[i]->startSound(0x10001);
            } else if (field_0x210[i] == 36) {
                f32 size = mEntryScreen_0x8->search(lbl_80479238[i])->getWidth();
                field_0x88 = toEffectX(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.x);
                size = mEntryScreen_0x8->search(lbl_80479238[i])->getHeight();
                field_0x8c = toEffectY(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.y);
                field_0x90 = 0.0f;
                mPlayerSoundObjs_0x78[i]->field_0x44 = 0;
                mPlayerSoundObjs_0x78[i]->field_0x45 = 0;
                mPlayerSoundObjs_0x78[i]->startSound(0x2000E);
                JGeometry::TVec3f pos(field_0x88 + 7.0f, field_0x8c - 27.0f, field_0x90);
                spawnEmitter_8013CC50(0, &pos, 0xCB, 1, 0, NULL, NULL, true, 1.0f);
                JGeometry::TVec3f pos2(field_0x88 + 7.0f, field_0x8c - 27.0f, field_0x90);
                spawnEmitter_8013CC50(0, &pos2, 0xCC, 1, 0, NULL, NULL, true, 1.0f);
            }
        } else {
            field_0x210[i] = 0;
        }
    }
    if (field_0x240[0] >= 75) {
        field_0x240[0] = 0;
        fn_803F2B48();
    }
    mEntryScreen_0x8->search('Ndata03')->move(mEntryNdata03X_0x94, mEntryNdata03Y_0x98 + field_0x9c);
    mEntryScreen_0x8->search('Ndata05')->move(mEntryNdata05X_0xa0, mEntryNdata05Y_0xa4 + field_0xa8);
    mEntryScreen_0x8->search('Ndata06')->move(mEntryNdata06X_0xac, mEntryNdata06Y_0xb0 + field_0xb4);
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0xb8);
    mEntryScreen_0x8->search('Ppllbk02')->move(mEntryPpllbkX_0xbc[0], mEntryPpllbkY_0xcc[0] + field_0xdc[0]);
    mEntryScreen_0x8->search('Ppllbk12')->move(mEntryPpllbkX_0xbc[1], mEntryPpllbkY_0xcc[1] + field_0xdc[1]);
    mEntryScreen_0x8->search('Ppllbk22')->move(mEntryPpllbkX_0xbc[2], mEntryPpllbkY_0xcc[2] + field_0xdc[2]);
    mEntryScreen_0x8->search('Ppllbk32')->move(mEntryPpllbkX_0xbc[3], mEntryPpllbkY_0xcc[3] + field_0xdc[3]);
}

// FIXME(shotgun): 97.60 %, missing/extra; behaviour drift.
// Ours omits two cmpwi against zero and combines loop counters.
void ConnectScreen_804B0F10::fn_803F943C() {
    field_0x240[0]++;
    if (field_0x240[0] > 0) {
        if (field_0x240[0] < 8) {
            field_0x9c = -300.0f * ((f32)(field_0x240[0] * field_0x240[0]) / 64.0f);
            field_0xa8 = -100.0f * ((f32)(field_0x240[0] * field_0x240[0]) / 64.0f);
            f32 alpha = (f32)(8 - field_0x240[0]) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 34; i++) {
                mEntryScreen_0x8->search(lbl_80478E20[i])->setAlpha(fadeAlpha(field_0x2c4[i], alpha));
            }
            alpha = (f32)(8 - field_0x240[0]) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 11; i++) {
                mEntryScreen_0x8->search(lbl_80478D98[i])->setAlpha(fadeAlpha(field_0x2af[i], alpha));
            }
        } else {
            field_0x9c = -300.0f;
            field_0xa8 = -100.0f;
            for (int i = 0; i < 34; i++) {
                mEntryScreen_0x8->search(lbl_80478E20[i])->setAlpha(fadeAlpha(field_0x2c4[i], 0.0f));
            }
            for (int i = 0; i < 11; i++) {
                mEntryScreen_0x8->search(lbl_80478D98[i])->setAlpha(fadeAlpha(field_0x2af[i], 0.0f));
            }
        }
    }
    if (field_0x240[0] > 0) {
        if (field_0x240[0] < 8) {
            field_0xb4 = -200.0f * ((f32)(field_0x240[0] * field_0x240[0]) / 64.0f);
            field_0xb8 = -200.0f * ((f32)(field_0x240[0] * field_0x240[0]) / 64.0f);
            f32 alpha = (f32)(8 - field_0x240[0]) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 6; i++) {
                mEntryScreen_0x8->search(lbl_80478DF0[i])->setAlpha(fadeAlpha(field_0x2ba[i], alpha));
            }
        } else {
            field_0xb4 = -200.0f;
            field_0xb8 = -200.0f;
            for (int i = 0; i < 6; i++) {
                mEntryScreen_0x8->search(lbl_80478DF0[i])->setAlpha(fadeAlpha(field_0x2ba[i], 0.0f));
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        if (field_0x240[0] > i * 5) {
            if (field_0x240[0] < i * 5 + 8) {
                s32 idx = 3 - i;
                field_0xdc[idx] = 200.0f * ((f32)((field_0x240[0] - i * 5) * (field_0x240[0] - i * 5)) / 64.0f);
                f32 alpha = (f32)(8 - (field_0x240[0] - i * 5)) / 8.0f;
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                for (int j = 0; j < 9; j++) {
                    mEntryScreen_0x8->search(lbl_80478F30[idx][j])->setAlpha(fadeAlpha(field_0x2ee[idx][j], alpha));
                }
            } else {
                s32 idx = 3 - i;
                field_0xdc[idx] = 200.0f;
                for (int j = 0; j < 9; j++) {
                    mEntryScreen_0x8->search(lbl_80478F30[idx][j])->setAlpha(fadeAlpha(field_0x2ee[idx][j], 0.0f));
                }
            }
        }
    }
    if (field_0x240[0] >= 23) {
        setEntries(this);
        if (mConnectedCount_0x1c0 == field_0x1ac + 2) {
            pool_80543748();
        } else {
            fn_803F2B78();
        }
        field_0x240[0] = 0;
    }
    mEntryScreen_0x8->search('Ndata03')->move(mEntryNdata03X_0x94, mEntryNdata03Y_0x98 + field_0x9c);
    mEntryScreen_0x8->search('Ndata05')->move(mEntryNdata05X_0xa0, mEntryNdata05Y_0xa4 + field_0xa8);
    mEntryScreen_0x8->search('Ndata06')->move(mEntryNdata06X_0xac, mEntryNdata06Y_0xb0 + field_0xb4);
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0xb8);
    mEntryScreen_0x8->search('Ppllbk02')->move(mEntryPpllbkX_0xbc[0], mEntryPpllbkY_0xcc[0] + field_0xdc[0]);
    mEntryScreen_0x8->search('Ppllbk12')->move(mEntryPpllbkX_0xbc[1], mEntryPpllbkY_0xcc[1] + field_0xdc[1]);
    mEntryScreen_0x8->search('Ppllbk22')->move(mEntryPpllbkX_0xbc[2], mEntryPpllbkY_0xcc[2] + field_0xdc[2]);
    mEntryScreen_0x8->search('Ppllbk32')->move(mEntryPpllbkX_0xbc[3], mEntryPpllbkY_0xcc[3] + field_0xdc[3]);
}

void ConnectScreen_804B0F10::fn_803F8FBC() {
    switch (field_0x25c) {
    case 0:
        if (lbl_8053AEC0->fn_804317AC()) {
            field_0x25c = 1;
        }
        break;
    case 2:
        if (lbl_8053AEC0->fn_80431740()) {
            field_0x25c = 0;
            mPrevState_0x1c8 = mState_0x1c4;
            mState_0x1c4 = 5;
        }
        break;
    case 3:
        if (lbl_8053AEC0->fn_80431740()) {
            field_0x25c = 0;
            field_0x350 = 2;
        }
        break;
    default:
        if (mConnectedCount_0x1c0 == field_0x1ac + 2) {
            field_0x25c = 2;
            gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
        } else if (lbl_8053AD30->fn_80309C4C(0x1100, lbl_80529DEC.field_0x23d + 2)) {
            field_0x25c = 2;
            gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
        } else if (lbl_8053AD30->fn_80309C4C(0x200, lbl_80529DEC.field_0x23d + 2)) {
            field_0x25c = 2;
            gAudioMgr_8053AF80->playSystemSound_80458880(12, -1);
        }
        break;
    }
    field_0x248++;
    if (field_0x248 >= 100) {
        field_0x248 = 0;
    }
    field_0x24a++;
    if (field_0x24a >= 100) {
        field_0x24a = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        if (gGameRoot_8053AAF8->mPlayerMask & (u8)(1 << (i + 4))) {
            field_0x210[i]++;
            if (field_0x210[i] >= 130) {
                field_0x210[i] = 100;
            }
            if (field_0x210[i] == 11) {
                mPlayerSoundObjs_0x78[i]->field_0x44 = 0;
                mPlayerSoundObjs_0x78[i]->field_0x45 = 0;
                mPlayerSoundObjs_0x78[i]->startSound(0x10001);
            } else if (field_0x210[i] == 36) {
                f32 size = mEntryScreen_0x8->search(lbl_80479238[i])->getWidth();
                field_0x88 = toEffectX(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.x);
                size = mEntryScreen_0x8->search(lbl_80479238[i])->getHeight();
                field_0x8c = toEffectY(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.y);
                field_0x90 = 0.0f;
                mPlayerSoundObjs_0x78[i]->field_0x44 = 0;
                mPlayerSoundObjs_0x78[i]->field_0x45 = 0;
                mPlayerSoundObjs_0x78[i]->startSound(0x2000E);
                JGeometry::TVec3f pos(field_0x88 + 7.0f, field_0x8c - 27.0f, field_0x90);
                spawnEmitter_8013CC50(0, &pos, 0xCB, 1, 0, NULL, NULL, true, 1.0f);
                JGeometry::TVec3f pos2(field_0x88 + 7.0f, field_0x8c - 27.0f, field_0x90);
                spawnEmitter_8013CC50(0, &pos2, 0xCC, 1, 0, NULL, NULL, true, 1.0f);
            }
        } else {
            field_0x210[i] = 0;
        }
    }
}

void ConnectScreen_804B0F10::fn_803F8AE4() {
    if (field_0x25c == 255) {
        fn_803F2AEC();
    } else if (lbl_8053AD30->fn_80309C4C(0x1100, lbl_80529DEC.field_0x23d + 2)) {
        if (mConnectedCount_0x1c0 == field_0x1ac + 2) {
            field_0x1a8 = 0;
            for (s32 i = 0; i < 4; i++) {
                field_0x1e0[i] = fn_80403414(i);
                field_0x1f0[i] = fn_804033D4(i);
                field_0x200[i] = fn_8040336C(i);
            }
            for (s32 i = 0; i < 4; i++) {
                field_0x1b0[i] = 1;
            }
            fn_803F2B5C();
            gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
        } else {
            fn_803F2AEC();
        }
    } else if (lbl_8053AD30->fn_80309C4C(0x200, lbl_80529DEC.field_0x23d + 2)) {
        (this->*lbl_804B0BDC[0])();
        gAudioMgr_8053AF80->playSystemSound_80458880(12, -1);
    }
    field_0x1d0[0]++;
    if (field_0x1d0[0] >= 60) {
        field_0x1d0[0] = 0;
    }
    field_0x248++;
    if (field_0x248 >= 100) {
        field_0x248 = 0;
    }
    field_0x24a++;
    if (field_0x24a >= 100) {
        field_0x24a = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        if (gGameRoot_8053AAF8->mPlayerMask & (u8)(1 << (i + 4))) {
            field_0x210[i]++;
            if (field_0x210[i] >= 130) {
                field_0x210[i] = 100;
            }
            if (field_0x210[i] == 11) {
                mPlayerSoundObjs_0x78[i]->field_0x44 = 0;
                mPlayerSoundObjs_0x78[i]->field_0x45 = 0;
                mPlayerSoundObjs_0x78[i]->startSound(0x10001);
            } else if (field_0x210[i] == 36) {
                f32 size = mEntryScreen_0x8->search(lbl_80479238[i])->getWidth();
                field_0x88 = toEffectX(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.x);
                size = mEntryScreen_0x8->search(lbl_80479238[i])->getHeight();
                field_0x8c = toEffectY(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.y);
                field_0x90 = 0.0f;
                mPlayerSoundObjs_0x78[i]->field_0x44 = 0;
                mPlayerSoundObjs_0x78[i]->field_0x45 = 0;
                mPlayerSoundObjs_0x78[i]->startSound(0x2000E);
                JGeometry::TVec3f pos(field_0x88 + 7.0f, field_0x8c - 27.0f, field_0x90);
                spawnEmitter_8013CC50(0, &pos, 0xCB, 1, 0, NULL, NULL, true, 1.0f);
                JGeometry::TVec3f pos2(field_0x88 + 7.0f, field_0x8c - 27.0f, field_0x90);
                spawnEmitter_8013CC50(0, &pos2, 0xCC, 1, 0, NULL, NULL, true, 1.0f);
            }
        } else {
            field_0x210[i] = 0;
        }
    }
}

// FIXME: 98.82 %, missing/extra; behaviour near.
// The inner loops swap their counter and pointer registers; .sdata2 @NNN names.
// Update state 7: slides mEntryConScreen_0xc's game-select panes in and fades them up
// (field_0x240[0] counts the frames: the title from 0 to 25, the rows
// 10 frames apart, the rule box from 0 to 15), then enters state 8 at 75.
void ConnectScreen_804B0F10::fn_803F8354() {
    field_0x240[0]++;
    int i;
    s32 frame = field_0x240[0];
    if (frame > 0) {
        if (frame < 25) {
            s32 d = 25 - frame;
            field_0x164 = -200.0f * ((f32)(d * d) / 625.0f);
            f32 alpha = (f32)field_0x240[0] / 25.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 20; i++) {
                mEntryConScreen_0xc->search(lbl_80479050[i])->setAlpha(fadeAlpha(field_0x312[i], alpha));
            }
        } else {
            field_0x164 = 0.0f;
            for (int i = 0; i < 20; i++) {
                mEntryConScreen_0xc->search(lbl_80479050[i])->setAlpha(fadeAlpha(field_0x312[i], 1.0f));
            }
        }
    }
    if (field_0x240[0] > 25) {
        if (field_0x240[0] < 45) {
            s32 d = 20 - (field_0x240[0] - 25);
            field_0x168 = -200.0f * ((f32)(d * d) / 400.0f);
        } else {
            field_0x168 = 0.0f;
        }
    }
    for (int i = 0; i < 3; i++) {
        if (field_0x240[0] > i * 10) {
            if (field_0x240[0] < i * 10 + 15) {
                s32 d = 15 - (field_0x240[0] - rowStart(i, 10));
                field_0x184[i] = 300.0f * ((f32)(d * d) / 225.0f);
                f32 alpha = (f32)(field_0x240[0] - rowStart(i, 10)) / 15.0f;
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                for (int j = 0; j < 5; j++) {
                    mEntryConScreen_0xc->search(lbl_804790F0[i][j])->setAlpha(fadeAlpha(field_0x326[i][j], alpha));
                }
            } else {
                field_0x184[i] = 0.0f;
                for (int j = 0; j < 5; j++) {
                    mEntryConScreen_0xc->search(lbl_804790F0[i][j])->setAlpha(fadeAlpha(field_0x326[i][j], 1.0f));
                }
            }
        }
    }
    frame = field_0x240[0];
    if (frame > 0) {
        if (frame < 15) {
            s32 d = 15 - frame;
            field_0x198 = -450.0f * ((f32)(d * d) / 225.0f);
            f32 alpha = (f32)field_0x240[0] / 15.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (i = 0; i < 26; i++) {
                mEntryConScreen_0xc->search(lbl_80479168[i])->setAlpha(fadeAlpha(field_0x335[i], alpha));
            }
        } else {
            field_0x198 = 0.0f;
            for (int i = 0; i < 26; i++) {
                mEntryConScreen_0xc->search(lbl_80479168[i])->setAlpha(fadeAlpha(field_0x335[i], 1.0f));
            }
        }
    }
    if (field_0x240[0] >= 75) {
        field_0x240[0] = 0;
        fn_803F2660();
    }
    mEntryConScreen_0xc->search('Pmbabb07')->move(mConPmbabb07X_0x15c, mConPmbabb07Y_0x160 + field_0x164);
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0x168);
    mEntryConScreen_0xc->search('Pstab04')->move(field_0x16c[0] + field_0x184[0], field_0x178[0]);
    mEntryConScreen_0xc->search('Phanb04')->move(field_0x16c[1] + field_0x184[1], field_0x178[1]);
    mEntryConScreen_0xc->search('Prub04')->move(field_0x16c[2] + field_0x184[2], field_0x178[2]);
    mEntryConScreen_0xc->search('Plibkk03')->move(mConPlibkk03X_0x190 + field_0x198, mConPlibkk03Y_0x194);
    f32 y = mEntryConScreen_0xc->search('Pscuro02')->getBounds()->i.y;
    mEntryConScreen_0xc->search('Pscuro02')->move(mConPscuro02X_0xf4, y);
}

void ConnectScreen_804B0F10::fn_803F8050() {
    stepBlink(this);
    if (mConnectedCount_0x1c0 != field_0x1ac + 2) {
        field_0x25c = 255;
        (this->*lbl_804B0BDC[3])();
    } else if (lbl_8053AD30->fn_80309C4C(0x1100, lbl_80529DEC.field_0x23d + 2)) {
        if (field_0x1a8 < 3) {
            mNextState_0x1cc = 13;
            fn_803F2580();
        }
        gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
    } else if (lbl_8053AD30->fn_80309C4C(0x200, lbl_80529DEC.field_0x23d + 2)) {
        mNextState_0x1cc = 0;
        (this->*lbl_804B0BDC[9])();
        gAudioMgr_8053AF80->playSystemSound_80458880(12, -1);
    } else if (lbl_8053AD30->fn_80309A9C(4, lbl_80529DEC.field_0x23d + 2)) {
        field_0x1a8++;
        if (field_0x1a8 >= 3) {
            field_0x1a8 = 0;
        }
        cursorMoved(this);
    } else if (lbl_8053AD30->fn_80309A9C(8, lbl_80529DEC.field_0x23d + 2)) {
        field_0x1a8--;
        if (field_0x1a8 < 0) {
            field_0x1a8 = 2;
        }
        cursorMoved(this);
    }
    stepCursorTimer(this);
}

// FIXME(shotgun): 99.10 %, scheduling+regalloc; behaviour clean.
// The pointer at offset 0x5F0 uses r24 instead of r21 and the counter uses r20 instead of r24.
void ConnectScreen_804B0F10::fn_803F726C() {
    if (field_0x1ac != 2) {
        if (field_0x210[0] < 100) {
            field_0x210[0] = 0;
        } else if (field_0x210[0] < 112) {
            field_0x210[0]++;
        } else if (field_0x210[0] < 212) {
            field_0x210[0] = 112;
        } else {
            field_0x210[0]++;
            if (field_0x210[0] >= 224) {
                field_0x210[0] = 0;
            }
        }
    }
    field_0x240[0]++;
    if (field_0x240[0] > 20) {
        if (field_0x240[0] < 28) {
            field_0x164 = -200.0f * ((f32)((field_0x240[0] - 20) * (field_0x240[0] - 20)) / 64.0f);
            f32 alpha = (f32)(8 - (field_0x240[0] - 20)) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 20; i++) {
                mEntryConScreen_0xc->search(lbl_80479050[i])->setAlpha(fadeAlpha(field_0x312[i], alpha));
            }
        } else {
            field_0x164 = -200.0f;
            for (int i = 0; i < 20; i++) {
                mEntryConScreen_0xc->search(lbl_80479050[i])->setAlpha(fadeAlpha(field_0x312[i], 0.0f));
            }
        }
    }
    s32 frame = field_0x240[0];
    if (frame > 0) {
        if (frame < 10) {
            field_0x168 = -200.0f * ((f32)(frame * frame) / 100.0f);
        } else {
            field_0x168 = -200.0f;
        }
    }
    s16 others[2];
    s16* src = others;
    s16* dst = others;
    for (s32 i = 0; i < 3; i++) {
        if (i != field_0x1a8) {
            *dst++ = i;
        }
    }
    if (mNextState_0x1cc == 0) {
        for (int i = 0; i < 3; i++) {
            if (field_0x240[0] > i * 10) {
                if (field_0x240[0] < i * 10 + 10) {
                    field_0x184[i] = 300.0f * ((f32)((field_0x240[0] - i * 10) * (field_0x240[0] - i * 10)) / 100.0f);
                    f32 alpha = (f32)(10 - (field_0x240[0] - i * 30)) / 10.0f;
                    if (alpha < 0.0f) {
                        alpha = 0.0f;
                    } else if (alpha > 1.0f) {
                        alpha = 1.0f;
                    }
                    for (int j = 0; j < 5; j++) {
                        mEntryConScreen_0xc->search(lbl_804790F0[i][j])->setAlpha(fadeAlpha(field_0x326[i][j], alpha));
                    }
                } else {
                    field_0x184[i] = 300.0f;
                    for (int j = 0; j < 5; j++) {
                        mEntryConScreen_0xc->search(lbl_804790F0[i][j])->setAlpha(fadeAlpha(field_0x326[i][j], 0.0f));
                    }
                }
            }
        }
    } else {
        for (int i = 0; i < 2; i++, src++) {
            if (field_0x240[0] > i * 10) {
                if (field_0x240[0] < i * 10 + 10) {
                    s16 idx = *src;
                    field_0x184[idx] = 300.0f * ((f32)((field_0x240[0] - i * 10) * (field_0x240[0] - i * 10)) / 100.0f);
                    f32 alpha = (f32)(10 - (field_0x240[0] - i * 30)) / 10.0f;
                    if (alpha < 0.0f) {
                        alpha = 0.0f;
                    } else if (alpha > 1.0f) {
                        alpha = 1.0f;
                    }
                    for (int j = 0; j < 5; j++) {
                        mEntryConScreen_0xc->search(lbl_804790F0[idx][j])->setAlpha(fadeAlpha(field_0x326[idx][j], alpha));
                    }
                } else {
                    s16 idx = *src;
                    field_0x184[idx] = 300.0f;
                    for (int j = 0; j < 5; j++) {
                        mEntryConScreen_0xc->search(lbl_804790F0[idx][j])->setAlpha(fadeAlpha(field_0x326[idx][j], 0.0f));
                    }
                }
            }
        }
        if (field_0x240[0] > 15) {
            if (field_0x240[0] < 23) {
                field_0x184[field_0x1a8] = 300.0f * ((f32)((field_0x240[0] - 15) * (field_0x240[0] - 15)) / 64.0f);
                s32 row = field_0x1a8;
                f32 alpha = (f32)(8 - (field_0x240[0] - 15)) / 8.0f;
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                for (int j = 0; j < 5; j++) {
                    mEntryConScreen_0xc->search(lbl_804790F0[row][j])->setAlpha(fadeAlpha(field_0x326[row][j], alpha));
                }
            } else {
                field_0x184[field_0x1a8] = 300.0f;
                s32 row = field_0x1a8;
                for (int j = 0; j < 5; j++) {
                    mEntryConScreen_0xc->search(lbl_804790F0[row][j])->setAlpha(fadeAlpha(field_0x326[row][j], 0.0f));
                }
            }
        }
    }
    if (field_0x240[0] > 15) {
        if (field_0x240[0] < 23) {
            field_0x198 = -450.0f * ((f32)((field_0x240[0] - 15) * (field_0x240[0] - 15)) / 64.0f);
            f32 alpha = (f32)(8 - (field_0x240[0] - 15)) / 8.0f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            for (int i = 0; i < 26; i++) {
                mEntryConScreen_0xc->search(lbl_80479168[i])->setAlpha(fadeAlpha(field_0x335[i], alpha));
            }
        } else {
            field_0x198 = -450.0f;
            for (int i = 0; i < 26; i++) {
                mEntryConScreen_0xc->search(lbl_80479168[i])->setAlpha(fadeAlpha(field_0x335[i], 0.0f));
            }
        }
    }
    if (field_0x240[0] >= 48) {
        if (mNextState_0x1cc == 0) {
            pool_80543748();
        } else if (field_0x1a8 == 0) {
            pool_80543748();
        } else if (field_0x1a8 == 1) {
            if (mFadeState_0x25e == 0) {
                mNextState_0x1cc = 10;
                mFadeState_0x25e = 1;
            }
        } else {
            if (mFadeState_0x25e == 0) {
                mNextState_0x1cc = 12;
                mFadeState_0x25e = 1;
            }
        }
        field_0x240[0] = 0;
    }
    field_0x1d0[0]++;
    if (field_0x1d0[0] >= 30) {
        field_0x1d0[0] = 0;
    }
    mEntryConScreen_0xc->search('Pmbabb07')->move(mConPmbabb07X_0x15c, mConPmbabb07Y_0x160 + field_0x164);
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0x168);
    mEntryConScreen_0xc->search('Pstab04')->move(field_0x16c[0] + field_0x184[0], field_0x178[0]);
    mEntryConScreen_0xc->search('Phanb04')->move(field_0x16c[1] + field_0x184[1], field_0x178[1]);
    mEntryConScreen_0xc->search('Prub04')->move(field_0x16c[2] + field_0x184[2], field_0x178[2]);
    mEntryConScreen_0xc->search('Plibkk03')->move(mConPlibkk03X_0x190 + field_0x198, mConPlibkk03Y_0x194);
    f32 y = mEntryConScreen_0xc->search('Pscuro02')->getBounds()->i.y;
    mEntryConScreen_0xc->search('Pscuro02')->move(mConPscuro02X_0xf4 + field_0x184[field_0x1a8], y);
}

void ConnectScreen_804B0F10::fn_803F715C() {
    u8 done0 = false;
    u8 done1 = false;
    u8 done2 = false;
    field_0x24c++;
    if (field_0x24c > 0) {
        done0 = mPthabb07Pane_0x60->animateMoveY_80402940(22, 0, -200.0f, 0.0f);
    }
    if (field_0x24c > 16) {
        done1 = mButtonGuidePane_0x74->animateMoveY_80402940(24, 0, -200.0f, 0.0f);
    }
    for (s32 i = 0; i < 4; i++) {
        if (i <= field_0x1ac + 1 && field_0x24c > i * 5 + 4) {
            done2 = mPstrbPanes_0x64[i]->animateMoveY_80402940(18, 0, 150.0f, 0.0f);
        }
    }
    if (done0 && done1 && done2) {
        mPrevState_0x1c8 = mState_0x1c4;
        mState_0x1c4 = 11;
    }
}

void ConnectScreen_804B0F10::fn_803F5A0C() {
    for (s32 i = 0; i < 4; i++) {
        if (field_0x240[i] != 0) {
            field_0x240[i]++;
            if (field_0x240[i] >= 10) {
                field_0x240[i] = 0;
            }
        }
        if (i <= field_0x1ac + 1) {
            if (lbl_8053AD30->fn_80309D6C(getPlayerInputSlot_8030AAF4(i), 0x1000)) {
                if (field_0x1b0[0] == 4 && field_0x1b0[1] == 4 && field_0x1b0[2] == 4 && field_0x1b0[3] == 4) {
                    field_0x1a8 = 0;
                    for (s32 j = 0; j < 4; j++) {
                        if (j <= field_0x1ac) {
                            field_0x240[j] = 1;
                        }
                    }
                    if (mFadeState_0x25e == 0) {
                        mNextState_0x1cc = 7;
                        mFadeState_0x25e = 1;
                    }
                } else {
                    for (s32 j = 0; j < 4; j++) {
                        if (field_0x1b0[j] != 4) {
                            fn_804034D4(j, field_0x1e0[j]);
                            fn_80403494(j, field_0x1f0[j]);
                            fn_80403454(j, field_0x200[j]);
                            field_0x1b0[j] = 4;
                            field_0x240[j] = 1;
                            field_0x1d0[j] = 30;
                            updateHandicapCursor(this, j);
                        }
                    }
                }
                gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
                return;
            } else if (lbl_8053AD30->fn_80309D6C(getPlayerInputSlot_8030AAF4(i), 0x100)) {
                if (field_0x1b0[0] == 4 && field_0x1b0[1] == 4 && field_0x1b0[2] == 4 && field_0x1b0[3] == 4) {
                    field_0x1a8 = 0;
                    for (s32 j = 0; j < 4; j++) {
                        if (j <= field_0x1ac) {
                            field_0x240[j] = 1;
                        }
                    }
                    if (mFadeState_0x25e == 0) {
                        mNextState_0x1cc = 7;
                        mFadeState_0x25e = 1;
                    }
                    gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
                } else if (field_0x1b0[i] == 3) {
                    fn_804034D4(i, field_0x1e0[i]);
                    fn_80403494(i, field_0x1f0[i]);
                    fn_80403454(i, field_0x200[i]);
                    field_0x1b0[i] = 4;
                    field_0x240[i] = 1;
                    field_0x1d0[i] = 30;
                    updateHandicapCursor(this, i);
                    gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
                    if (field_0x1b0[0] == 4 && field_0x1b0[1] == 4 && field_0x1b0[2] == 4 && field_0x1b0[3] == 4) {
                        field_0x1a8 = 0;
                        for (s32 j = 0; j < 4; j++) {
                            if (j <= field_0x1ac + 1) {
                                field_0x240[j] = 1;
                            }
                        }
                        if (mFadeState_0x25e == 0) {
                            mNextState_0x1cc = 7;
                            mFadeState_0x25e = 1;
                        }
                        return;
                    }
                } else if (field_0x1b0[i] < 3) {
                    switch (field_0x1b0[i]) {
                    case 0: {
                        field_0x1e0[i]++;
                        if (field_0x1e0[i] > 3) {
                            field_0x1e0[i] = 0;
                        }
                        setRupeeDigits(i);
                        gAudioMgr_8053AF80->playSystemSound_80458880(0x26, -1);
                        break;
                    }
                    case 1: {
                        field_0x1f0[i]++;
                        if (field_0x1f0[i] > 2) {
                            field_0x1f0[i] = 0;
                        }
                        setMarkers(i);
                        gAudioMgr_8053AF80->playSystemSound_80458880(0x26, -1);
                        break;
                    }
                    case 2:
                        field_0x200[i]++;
                        if (field_0x200[i] > 2) {
                            field_0x200[i] = 0;
                        }
                        gAudioMgr_8053AF80->playSystemSound_80458880(0x26, -1);
                        break;
                    }
                }
            } else if (lbl_8053AD30->fn_80309D6C(getPlayerInputSlot_8030AAF4(i), 0x200)) {
                gAudioMgr_8053AF80->playSystemSound_80458880(12, -1);
                if (field_0x1b0[i] == 4) {
                    field_0x1b0[i] = 3;
                    field_0x1d0[i] = 30;
                    updateHandicapCursor(this, i);
                } else {
                    for (s32 j = 0; j < 4; j++) {
                        if (j <= field_0x1ac && field_0x1b0[j] == 4) {
                            field_0x240[j] = 1;
                        }
                    }
                    if (mFadeState_0x25e == 0) {
                        mNextState_0x1cc = 7;
                        mFadeState_0x25e = 1;
                    }
                    return;
                }
            } else if (lbl_8053AD30->fn_80309D48(getPlayerInputSlot_8030AAF4(i), 8)) {
                if (field_0x1b0[i] == 3) {
                    field_0x1b0[i] = 1;
                    field_0x1d0[i] = 30;
                    updateHandicapCursor(this, i);
                    gAudioMgr_8053AF80->playSystemSound_80458880(0x26, -1);
                }
            } else if (lbl_8053AD30->fn_80309D48(getPlayerInputSlot_8030AAF4(i), 4)) {
                if (field_0x1b0[i] == 1) {
                    field_0x1b0[i] = 3;
                    field_0x1d0[i] = 30;
                    updateHandicapCursor(this, i);
                    if (field_0x1b0[i] == 3) {
                        field_0x240[i] = 1;
                    }
                    gAudioMgr_8053AF80->playSystemSound_80458880(0x26, -1);
                }
            }
        }
        field_0x1d0[i]++;
        if (field_0x1d0[i] >= 60) {
            field_0x1d0[i] = 0;
        }
    }
}

void ConnectScreen_804B0F10::fn_803F59A0() {
    if (field_0x58->fn_804366B8() != 0) {
        if (mFadeState_0x25e == 0) {
            mNextState_0x1cc = 7;
            mFadeState_0x25e = 1;
        }
        field_0x1a8 = 0;
        gAudioMgr_8053AF80->playSystemSound_80458880(11, -1);
    }
}

// FIXME: 99.23 %, scheduling+regalloc; behaviour clean.
// Registers only: the loop's table pointers (r29 / r30) and the float
// locals (lit, x, offset) sit in other registers.
// Draws states 2-4 (the player-count menu, mScreen): the cursor
// 'Pscuro01' / 'Pscuro02' fades with field_0x1d0[0] (in state 4 it fades to
// 230 over 15 frames, then by (n - 15)^2 / 225), the chosen count's pane
// (field_0x1ac) bounces with field_0x240[0] and shows its lit version at
// 80 * the fade; the others show the plain one.
void ConnectScreen_804B0F10::fn_803F5410() {
    f32 lit;
    f32 alpha;
    f32 t;
    if (mState_0x1c4 != 2) {
        if (field_0x1d0[0] < 30) {
            t = (f32)(field_0x1d0[0] * field_0x1d0[0]) / 900.0f;
        } else {
            s32 rest = field_0x1d0[0] - 30;
            t = 1.0f - (f32)(rest * rest) / 900.0f;
        }
        alpha = t * field_0x258;
    } else {
        if (field_0x1d0[0] < 15) {
            t = (f32)(field_0x1d0[0] * field_0x1d0[0]) / 225.0f;
        } else {
            s32 rest = field_0x1d0[0] - 15;
            t = 1.0f - (f32)(rest * rest) / 225.0f;
        }
        alpha = 230.0f * t;
    }
    s32 bounce;
    if (mState_0x1c4 == 1 || (mState_0x1c4 == 2 && field_0x240[0] <= 10)) {
        if (field_0x240[0] < 5) {
            bounce = field_0x240[0];
        } else {
            bounce = 10 - field_0x240[0];
        }
    } else {
        bounce = 0;
    }
    lit = 80.0f * t;
    f32 offset = 5.0f * (f32)(bounce * bounce) / 25.0f;
    for (s32 i = 0; i < 3; i++) {
        if (i == field_0x1ac) {
            f32 x = mScreen->search(lbl_804798C0[i])->getBounds()->i.x;
            mScreen->search(lbl_804798C0[i])->move(x, mPnopbY_0x124[i] + offset);
            if (i == 0) {
                f32 shadeX = mScreen->search('Pscuro02')->getBounds()->i.x;
                mScreen->search('Pscuro02')->move(shadeX, mPscuro02Y_0xf0 + offset);
            } else {
                f32 top = mScreen->search(lbl_804798C0[0])->getBounds()->i.y;
                f32 y = mPscuro02Y_0xf0 + mScreen->search(lbl_804798C0[i])->getBounds()->i.y - top;
                f32 shadeX = mScreen->search('Pscuro02')->getBounds()->i.x;
                mScreen->search('Pscuro02')->move(shadeX, y);
            }
            mScreen->search(lbl_804798D8[i])->hide();
            mScreen->search(lbl_804798F0[i])->show();
            mScreen->search(lbl_804798F0[i])->setAlpha(lit);
        } else {
            f32 x = mScreen->search(lbl_804798C0[i])->getBounds()->i.x;
            mScreen->search(lbl_804798C0[i])->move(x, mPnopbY_0x124[i]);
            mScreen->search(lbl_804798D8[i])->show();
            mScreen->search(lbl_804798F0[i])->hide();
        }
    }
    mScreen->search('Pscuro01')->setAlpha(alpha);
    mScreen->search('Pscuro02')->setAlpha(alpha);
    mScreen->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
    lbl_8053AED8->draw_80440EE8();
}

// FIXME(shotgun): 99.17 %, missing/extra; behaviour clean.
// Left: the else value of `t` goes through f0 (fmr f24) in the original.
void ConnectScreen_804B0F10::fn_803F4120() {
    for (s32 i = 0; i < 4; i++) {
        if (isPlayerBitSet(gGameRoot_8053AAF8, i + 4) != 0) {
            u8 alpha;
            if (field_0x210[i] == 0) {
                field_0x25b &= ~(1 << i);
                alpha = 0;
            } else if (field_0x210[i] < 36) {
                alpha = 150.0f * ((f32)(field_0x210[i] * field_0x210[i]) / 1296.0f);
            } else {
                if (field_0x248 == 0) {
                    field_0x25b |= (1 << i);
                }
                if (field_0x25b & (1 << i)) {
                    if (field_0x248 < 50) {
                        alpha = 105.0f * ((f32)(field_0x248 * field_0x248) / 2500.0f) + 150.0f;
                    } else {
                        alpha = 105.0f * ((f32)((50 - (field_0x248 - 50)) * (50 - (field_0x248 - 50))) / 2500.0f) + 150.0f;
                    }
                } else {
                    alpha = 150;
                }
            }
            mEntryScreen_0x8->search(lbl_804792B8[i])->setAlpha(alpha);
            if (field_0x25b & (1 << (i + 4))) {
                field_0x25b &= ~(1 << (i + 4));
                mEntryScreen_0x8->search(lbl_80479258[i])->setAlpha(field_0x253);
                mEntryScreen_0x8->search(lbl_80479278[i])->setAlpha(field_0x254);
                mEntryScreen_0x8->search(lbl_80479298[i])->setAlpha(field_0x255);
            }
        } else {
            mEntryScreen_0x8->search(lbl_804792B8[i])->setAlpha(0);
            if (lbl_8053AD30->fn_8030A388(getPlayerInputSlot_8030AAF4(i))) {
                if (!(field_0x25b & (1 << (i + 4))) && field_0x24a == 50) {
                    field_0x25b |= (1 << (i + 4));
                }
                if (field_0x25b & (1 << (i + 4))) {
                    f32 t;
                    if (field_0x24a < 50) {
                        t = (f32)(field_0x24a * field_0x24a) / 2500.0f;
                    } else {
                        t = (f32)((50 - (field_0x24a - 50)) * (50 - (field_0x24a - 50))) / 2500.0f;
                    }
                    mEntryScreen_0x8->search(lbl_80479258[i])->setAlpha(field_0x253 * t);
                    mEntryScreen_0x8->search(lbl_80479278[i])->setAlpha(field_0x254 * t);
                    mEntryScreen_0x8->search(lbl_80479298[i])->setAlpha(field_0x255 * t);
                }
            } else if (field_0x25b & (1 << (i + 4))) {
                field_0x25b &= ~(1 << (i + 4));
                mEntryScreen_0x8->search(lbl_80479258[i])->setAlpha(field_0x253);
                mEntryScreen_0x8->search(lbl_80479278[i])->setAlpha(field_0x254);
                mEntryScreen_0x8->search(lbl_80479298[i])->setAlpha(field_0x255);
            }
        }
    }
    mEntryScreen_0x8->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
    if (mState_0x1c4 != 3) {
        if (field_0x220[0] == 0 && field_0x220[1] == 0 && field_0x220[2] == 0 && field_0x220[3] == 0) {
            field_0x24e = nextUnconnected(field_0x24e, field_0x1ac + 1);
            if (field_0x24e != -1) {
                field_0x220[field_0x24e]++;
            }
        }
        if (field_0x230[0] == 0 && field_0x230[1] == 0 && field_0x230[2] == 0 && field_0x230[3] == 0) {
            field_0x250 = nextUnconnected(field_0x250, field_0x1ac + 1);
            if (field_0x250 != -1) {
                field_0x230[field_0x250]++;
            }
        }
    }
    for (s32 i = 0; i <= field_0x1ac + 1; i++) {
        if (field_0x220[i] != 0) {
            field_0x220[i]++;
            if (field_0x220[i] >= mArrowAnms_0x38[i]->getFrameMax()) {
                field_0x220[i] = 0;
            }
            mArrowAnms_0x38[i]->setFrame(field_0x220[i]);
            mArrowAnimScreens_0x18[i]->search('NULL_001')->animationTransform();
            if (i == field_0x24e && field_0x220[i] == mArrowAnms_0x38[i]->getFrameMax() - 10) {
                s16 next = nextUnconnected(field_0x24e, field_0x1ac + 1);
                if (next != -1 && field_0x24e != next) {
                    field_0x24e = next;
                    field_0x220[next]++;
                    mArrowAnms_0x38[i]->setFrame(field_0x220[next]);
                    mArrowAnimScreens_0x18[next]->search('NULL_001')->animationTransform();
                }
            }
        }
        if (field_0x230[i] != 0) {
            field_0x230[i]++;
            if (field_0x230[i] >= mConnectAnms_0x48[i]->getFrameMax()) {
                field_0x230[i] = 0;
            }
            mConnectAnms_0x48[i]->setFrame(field_0x230[i]);
            mConnectAnimScreens_0x28[i]->search('Ndatay00')->animationTransform();
            if (i == field_0x250 && field_0x230[i] == mConnectAnms_0x48[i]->getFrameMax() - 10) {
                s16 next = nextUnconnected(field_0x250, field_0x1ac + 1);
                if (next != -1 && field_0x250 != next) {
                    field_0x250 = next;
                    field_0x230[next]++;
                    mConnectAnms_0x48[i]->setFrame(field_0x230[next]);
                    mConnectAnimScreens_0x28[next]->search('Ndatay00')->animationTransform();
                }
            }
        }
        f32 w1 = mArrowAnimScreens_0x18[i]->search('NULL_001')->getWidth();
        J2DPane* pane = mEntryScreen_0x8->search(lbl_80479378[i]);
        f32 x = mEntryScreen_0x8->search('NULL_001')->getBounds()->i.x +
                mEntryScreen_0x8->search(lbl_80479378[i])->getBounds()->i.x;
        x += (pane->getWidth() - w1) / 2;
        f32 h1 = mArrowAnimScreens_0x18[i]->search('NULL_001')->getHeight();
        pane = mEntryScreen_0x8->search(lbl_80479378[i]);
        f32 y = mEntryScreen_0x8->search('NULL_001')->getBounds()->i.y +
                mEntryScreen_0x8->search(lbl_80479378[i])->getBounds()->i.y;
        y += (pane->getHeight() - h1) / 2;
        mArrowAnimScreens_0x18[i]->search('NULL_001')->move(x, y);
        f32 x2 = mEntryScreen_0x8->search('Ndata03')->getBounds()->i.x +
                 mEntryScreen_0x8->search(lbl_80479398[i])->getBounds()->i.x;
        f32 y0 = mConnectAnimScreens_0x28[i]->search('Pccaa00')->getBounds()->i.y;
        f32 y2 = mEntryScreen_0x8->search(lbl_804792F8[i][1])->getBounds()->i.y +
                 (mEntryScreen_0x8->search('Ndata03')->getBounds()->i.y +
                  mEntryScreen_0x8->search(lbl_80479398[i])->getBounds()->i.y) -
                 y0;
        mConnectAnimScreens_0x28[i]->search('Ndatay00')->move(x2, y2);
        mConnectAnimScreens_0x28[i]->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
        if (mState_0x1c4 != 3 && !(gGameRoot_8053AAF8->mPlayerMask & (u8)(1 << (i + 4)))) {
            mArrowAnimScreens_0x18[i]->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
        }
    }
    JGeometry::TBox2f box(0.0f, 0.0f, 224.0f, 168.0f);
    gGameRoot2_8053AB10->fn_8013B414(&box, true);
    for (s32 i = 0; i < 4; i++) {
        SpriteParams_801F5AE0 params;
        params.field_0x0[7] = i + 12;
        params.field_0x26 = 0;
        JGeometry::TVec3f pos;
        f32 size = mEntryScreen_0x8->search(lbl_80479238[i])->getWidth();
        pos.x = toEffectX(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.x);
        size = mEntryScreen_0x8->search(lbl_80479238[i])->getHeight();
        pos.y = toEffectY(size / 2 + mEntryScreen_0x8->search(lbl_80479238[i])->getGlobalBounds().i.y);
        pos.z = 0.0f;
        f32 scale = (f32)mEntryScreen_0x8->search(lbl_80478F30[i][0])->getAlpha() / (f32)field_0x2ee[i][0];
        if (!(gGameRoot_8053AAF8->mPlayerMask & (u8)(1 << (i + 4))) || field_0x210[i] == 0) {
            if (i > field_0x1ac + 1) {
                params.field_0x10.r = 128;
                params.field_0x10.g = 128;
                params.field_0x10.b = 128;
                params.field_0x10.a = 128.0f * scale;
            } else {
                params.field_0x10.a = 255.0f * scale;
            }
            void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
            gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, 0x10, &params, 1.0f, 1.0f);
        } else {
            s32 count = field_0x210[i];
            params.field_0x10.a = 255.0f * scale;
            if (count <= 10) {
                void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, 0xDB, &params, 1.0f, 1.0f);
            } else if (count <= 36) {
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(
                    &pos, gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin"), (count - 10) / 2 + 0xDB,
                    &params, 1.0f, 1.0f);
            } else if (count < 100) {
                void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, 0xE8, &params, 1.0f, 1.0f);
            } else {
                s32 frame = lbl_80478AA0[count - 100] + 0x10;
                void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, frame, &params, 1.0f, 1.0f);
            }
        }
    }
    gGameRoot2_8053AB10->setPort_8013B490();
    if (mState_0x1c4 == 6) {
        lbl_8053AEC0->fn_804316EC();
    }
    lbl_8053AED8->draw_80440EE8();
}

static inline void updateGameSelectPanes(ConnectScreen_804B0F10* self, f32 offset) {
    if (self->field_0x1a8 == 0) {
        f32 stabX = self->mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Pstab04')->move(stabX, self->field_0xfc[0] + offset);
        f32 hanbX = self->mEntryConScreen_0xc->search('Phanb04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Phanb04')->move(hanbX, self->field_0xfc[1]);
        f32 rubX = self->mEntryConScreen_0xc->search('Prub04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Prub04')->move(rubX, self->field_0xfc[2]);
        f32 curX = self->mEntryConScreen_0xc->search('Pscuro02')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Pscuro02')->move(curX, self->mConPscuro02Y_0xf8 + offset);
    } else if (self->field_0x1a8 == 1) {
        f32 stabX = self->mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Pstab04')->move(stabX, self->field_0xfc[0]);
        f32 hanbX = self->mEntryConScreen_0xc->search('Phanb04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Phanb04')->move(hanbX, self->field_0xfc[1] + offset);
        f32 rubX = self->mEntryConScreen_0xc->search('Prub04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Prub04')->move(rubX, self->field_0xfc[2]);
        f32 top = self->mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.y;
        f32 y = self->mConPscuro02Y_0xf8 + self->mEntryConScreen_0xc->search('Phanb04')->getBounds()->i.y - top;
        f32 curX = self->mEntryConScreen_0xc->search('Pscuro02')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Pscuro02')->move(curX, y);
    } else {
        f32 stabX = self->mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Pstab04')->move(stabX, self->field_0xfc[0]);
        f32 hanbX = self->mEntryConScreen_0xc->search('Phanb04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Phanb04')->move(hanbX, self->field_0xfc[1]);
        f32 rubX = self->mEntryConScreen_0xc->search('Prub04')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Prub04')->move(rubX, self->field_0xfc[2] + offset);
        f32 top = self->mEntryConScreen_0xc->search('Pstab04')->getBounds()->i.y;
        f32 y = self->mConPscuro02Y_0xf8 + self->mEntryConScreen_0xc->search('Prub04')->getBounds()->i.y - top;
        f32 curX = self->mEntryConScreen_0xc->search('Pscuro02')->getBounds()->i.x;
        self->mEntryConScreen_0xc->search('Pscuro02')->move(curX, y);
    }
}

// Draws states 7-9 (the game-select menu, mEntryConScreen_0xc): the cursor
// 'Pscuro01' / 'Pscuro02' fades in and out (field_0x1d0[0] over 60 frames;
// in state 9 it fades to 230 over 30, or is hidden while mNextState_0x1cc is 0)
// and the chosen entry ('Pstab04' / 'Phanb04' / 'Prub04', field_0x1a8)
// bounces with field_0x240[0]; then the screen, the player sprites
// (fn_803F0A54) and lbl_8053AED8's buttons.
void ConnectScreen_804B0F10::fn_803F38A4() {
    f32 alpha;
    if (mState_0x1c4 != 9) {
        f32 t;
        if (field_0x1d0[0] < 30) {
            t = (f32)(field_0x1d0[0] * field_0x1d0[0]) / 900.0f;
        } else {
            s32 rest = field_0x1d0[0] - 30;
            t = 1.0f - (f32)(rest * rest) / 900.0f;
        }
        alpha = t * field_0x259;
    } else if (mNextState_0x1cc == 0) {
        alpha = 0.0f;
    } else {
        f32 t;
        if (field_0x1d0[0] < 15) {
            t = (f32)(field_0x1d0[0] * field_0x1d0[0]) / 225.0f;
        } else {
            s32 rest = field_0x1d0[0] - 15;
            t = 1.0f - (f32)(rest * rest) / 225.0f;
        }
        alpha = 230.0f * t;
    }
    s32 bounce;
    if (mState_0x1c4 == 8 || (mState_0x1c4 == 9 && mNextState_0x1cc != 0 && field_0x240[0] <= 10)) {
        if (field_0x240[0] < 5) {
            bounce = field_0x240[0];
        } else {
            bounce = 10 - field_0x240[0];
        }
    } else {
        bounce = 0;
    }
    f32 offset = 5.0f * (f32)(bounce * bounce) / 25.0f;
    updateGameSelectPanes(this, offset);
    mEntryConScreen_0xc->search('Pscuro01')->setAlpha(alpha);
    mEntryConScreen_0xc->search('Pscuro02')->setAlpha(alpha);
    mEntryConScreen_0xc->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
    JGeometry::TBox2f box(0.0f, 0.0f, 280.0f, 210.0f);
    gGameRoot2_8053AB10->fn_8013B414(&box, true);
    fn_803F0A54();
    lbl_8053AED8->draw_80440EE8();
}

// (twin AdvEntryScreen_804B0B00::fn_803E4650)
// Draws states 10 and 11 (the results screen field_0x10): each taking
// player's cursor 'Pscur' fades with field_0x1d0[i] (60 frames), the
// joined ones' 'Paccur' panes with it; outside state 10 the 'Paccur02'
// pane and field_0x64[i] bounce with field_0x240[i]. Then lbl_8053AED8's
// buttons.
void ConnectScreen_804B0F10::fn_803F35B0() {
    for (s32 i = 0; i < 4; i++) {
        f32 t;
        if (field_0x1d0[i] < 30) {
            t = (f32)(field_0x1d0[i] * field_0x1d0[i]) / 900.0f;
        } else {
            s32 rest = field_0x1d0[i] - 30;
            t = 1.0f - (f32)(rest * rest) / 900.0f;
        }
        if (i <= field_0x1ac + 1) {
            if (field_0x1b0[i] < 4) {
                mHandicapScreen_0x10->search(lbl_804793D8[i])->setAlpha(160.0f * t);
            }
            if (field_0x1b0[i] == 3) {
                mHandicapScreen_0x10->search(lbl_804793F8[i])->setAlpha(t * field_0x25a);
                mHandicapScreen_0x10->search(lbl_80479418[i])->setAlpha(t * field_0x25a);
            }
        }
        if (mState_0x1c4 != 10) {
            f32 x;
            s32 bounce = field_0x240[i] < 5 ? field_0x240[i] : 10 - field_0x240[i];
            f32 offset = 5.0f * (f32)(bounce * bounce) / 25.0f;
            x = mHandicapScreen_0x10->search(lbl_804793F8[i])->getBounds()->i.x;
            mHandicapScreen_0x10->search(lbl_804793F8[i])->move(x, mPaccur02Y_0x1a0 + offset);
            if (field_0x1b0[i] >= 3) {
                mPstrbPanes_0x64[i]->moveFromCentre_80402E08(0.0f, offset);
            }
        }
    }
    mHandicapScreen_0x10->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
    lbl_8053AED8->draw_80440EE8();
}

void ConnectScreen_804B0F10::fn_803F358C() {
    field_0x58->fn_80436668();
}

void ConnectScreen_804B0F10::fn_803F3324() {
    field_0x110 = -150.0f;
    mScreen->search(0x506D626162623037ull /* "Pmbabb07" */)->move(mPmbabb07X_0x108, mPmbabb07Y_0x10c + field_0x110);
    field_0x114 = -100.0f;
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0x114);
    field_0x130[0] = -350.0f;
    mScreen->search(0x00506E6F70623038ull /* "Pnopb08" */)->move(mPnopbX_0x118[0] + field_0x130[0], mPnopbY_0x124[0]);
    field_0x130[1] = -350.0f;
    mScreen->search(0x00506E6F70623132ull /* "Pnopb12" */)->move(mPnopbX_0x118[1] + field_0x130[1], mPnopbY_0x124[1]);
    field_0x130[2] = -350.0f;
    mScreen->search(0x00506E6F70623136ull /* "Pnopb16" */)->move(mPnopbX_0x118[2] + field_0x130[2], mPnopbY_0x124[2]);
    field_0x144 = 400.0f;
    mScreen->search(0x004E646174613032ull /* "Ndata02" */)->move(mNdata02X_0x13c + field_0x144, mNdata02Y_0x140);
    field_0x158 = 400.0f;
    mScreen->search(0x004E646174613035ull /* "Ndata05" */)->move(mNdata05X_0x148 + field_0x158, mNdata05Y_0x14c);
    mScreen->search(0x004E646174613037ull /* "Ndata07" */)->move(mNdata07X_0x150 + field_0x158, mNdata07Y_0x154);
    field_0x210[0] = 0;
    field_0x1d0[0] = 0;
    field_0x240[0] = 0;
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 0;
}

void ConnectScreen_804B0F10::fn_803F3310() {
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 1;
}

void ConnectScreen_804B0F10::fn_803F32E8() {
    field_0x210[0] = 0;
    field_0x240[0] = 0;
    field_0x1d0[0] = 5;
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 2;
}

void ConnectScreen_804B0F10::fn_803F2B78() {
    if (field_0x1ac == 0) {
        const ResTIMG* tex = (const ResTIMG*)getEntryArchiveResource_804031C4('TIMG', "kk_nPlayerP2_01.bti");
        static_cast<J2DPicture*>(mEntryScreen_0x8->search('Ptn02'))->changeTexture(tex, 0);
        static_cast<J2DPicture*>(mEntryScreen_0x8->search('Ptn01'))->changeTexture(tex, 0);
    } else if (field_0x1ac == 1) {
        const ResTIMG* tex = (const ResTIMG*)getEntryArchiveResource_804031C4('TIMG', "kk_nPlayerP3_01.bti");
        static_cast<J2DPicture*>(mEntryScreen_0x8->search('Ptn02'))->changeTexture(tex, 0);
        static_cast<J2DPicture*>(mEntryScreen_0x8->search('Ptn01'))->changeTexture(tex, 0);
    } else {
        const ResTIMG* tex = (const ResTIMG*)getEntryArchiveResource_804031C4('TIMG', "kk_nPlayerP4_01.bti");
        static_cast<J2DPicture*>(mEntryScreen_0x8->search('Ptn02'))->changeTexture(tex, 0);
        static_cast<J2DPicture*>(mEntryScreen_0x8->search('Ptn01'))->changeTexture(tex, 0);
    }
    char* text1 = static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Ttkg01'))->getStringPtr();
    char* text2 = static_cast<J2DTextBox*>(mEntryScreen_0x8->search('Ttkg02'))->getStringPtr();
    getMessageText_803832BC(text1, 0x3F, 0, NULL, NULL);
    getMessageText_803832BC(text2, 0x3F, 0, NULL, NULL);
    field_0x9c = -300.0f;
    mEntryScreen_0x8->search('Ndata03')->move(mEntryNdata03X_0x94, mEntryNdata03Y_0x98 + field_0x9c);
    field_0xa8 = -100.0f;
    mEntryScreen_0x8->search('Ndata05')->move(mEntryNdata05X_0xa0, mEntryNdata05Y_0xa4 + field_0xa8);
    field_0xb4 = -200.0f;
    mEntryScreen_0x8->search('Ndata06')->move(mEntryNdata06X_0xac, mEntryNdata06Y_0xb0 + field_0xb4);
    field_0xb8 = -200.0f;
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0xb8);
    field_0xdc[0] = 200.0f;
    mEntryScreen_0x8->search('Ppllbk02')->move(mEntryPpllbkX_0xbc[0], mEntryPpllbkY_0xcc[0] + field_0xdc[0]);
    field_0xdc[1] = 200.0f;
    mEntryScreen_0x8->search('Ppllbk12')->move(mEntryPpllbkX_0xbc[1], mEntryPpllbkY_0xcc[1] + field_0xdc[1]);
    field_0xdc[2] = 200.0f;
    mEntryScreen_0x8->search('Ppllbk22')->move(mEntryPpllbkX_0xbc[2], mEntryPpllbkY_0xcc[2] + field_0xdc[2]);
    field_0xdc[3] = 200.0f;
    mEntryScreen_0x8->search('Ppllbk32')->move(mEntryPpllbkX_0xbc[3], mEntryPpllbkY_0xcc[3] + field_0xdc[3]);
    for (s32 i = 0; i < 4; i++) {
        if (i <= field_0x1ac + 1) {
            mEntryScreen_0x8->search(lbl_80479258[i])->show();
            mEntryScreen_0x8->search(lbl_80479278[i])->show();
            mEntryScreen_0x8->search(lbl_80479298[i])->show();
            mEntryScreen_0x8->search(lbl_804792B8[i])->show();
            for (s32 j = 2; j < 4; j++) {
                mEntryScreen_0x8->search(lbl_804792F8[i][j])->show();
            }
            mEntryScreen_0x8->search(lbl_804792D8[i])->setAlpha(255);
            field_0x220[i] = mArrowAnms_0x38[i]->getFrameMax();
            field_0x230[i] = mConnectAnms_0x48[i]->getFrameMax();
        } else {
            mEntryScreen_0x8->search(lbl_80479258[i])->hide();
            mEntryScreen_0x8->search(lbl_80479278[i])->hide();
            mEntryScreen_0x8->search(lbl_80479298[i])->hide();
            mEntryScreen_0x8->search(lbl_804792B8[i])->hide();
            for (s32 j = 2; j < 4; j++) {
                mEntryScreen_0x8->search(lbl_804792F8[i][j])->hide();
            }
            mEntryScreen_0x8->search(lbl_804792D8[i])->setAlpha(128);
            field_0x220[i] = 0;
            field_0x230[i] = 0;
        }
        mEntryScreen_0x8->search(lbl_80479378[i])->hide();
    }
    field_0x240[0] = 0;
    field_0x248 = 0;
    field_0x24a = 0;
    field_0x25b = 0;
    field_0x24e = -1;
    field_0x250 = -1;
    for (s32 i = 0; i < 4; i++) {
        field_0x210[i] = 0;
    }
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 3;
}

void ConnectScreen_804B0F10::fn_803F2B5C() {
    field_0x240[0] = 0;
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 4;
}

void ConnectScreen_804B0F10::fn_803F2B48() {
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 5;
}

void ConnectScreen_804B0F10::fn_803F2AEC() {
    lbl_8053AEC0->fn_80431A9C(0xC4, field_0x1ac + 2, NULL);
    field_0x25c = 0;
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 6;
}

void ConnectScreen_804B0F10::fn_803F267C() {
    char* han = static_cast<J2DTextBox*>(mEntryConScreen_0xc->search('Than01'))->getStringPtr();
    char* sta = static_cast<J2DTextBox*>(mEntryConScreen_0xc->search('Tsta01'))->getStringPtr();
    char* rule = static_cast<J2DTextBox*>(mEntryConScreen_0xc->search('Trule01'))->getStringPtr();
    getMessageText_803832BC(sta, 0x11B, 0, NULL, NULL);
    getMessageText_803832BC(han, 0xAC, 0, NULL, NULL);
    getMessageText_803832BC(rule, 0xF7, 0, NULL, NULL);
    if (field_0x1ac == 0) {
        const ResTIMG* tex = (const ResTIMG*)getEntryArchiveResource_804031C4('TIMG', "kk_nPlayerP2_01.bti");
        static_cast<J2DPicture*>(mEntryConScreen_0xc->search('Pnop02'))->changeTexture(tex, 0);
        static_cast<J2DPicture*>(mEntryConScreen_0xc->search('Pnop01'))->changeTexture(tex, 0);
    } else if (field_0x1ac == 1) {
        const ResTIMG* tex = (const ResTIMG*)getEntryArchiveResource_804031C4('TIMG', "kk_nPlayerP3_01.bti");
        static_cast<J2DPicture*>(mEntryConScreen_0xc->search('Pnop02'))->changeTexture(tex, 0);
        static_cast<J2DPicture*>(mEntryConScreen_0xc->search('Pnop01'))->changeTexture(tex, 0);
    } else {
        const ResTIMG* tex = (const ResTIMG*)getEntryArchiveResource_804031C4('TIMG', "kk_nPlayerP4_01.bti");
        static_cast<J2DPicture*>(mEntryConScreen_0xc->search('Pnop02'))->changeTexture(tex, 0);
        static_cast<J2DPicture*>(mEntryConScreen_0xc->search('Pnop01'))->changeTexture(tex, 0);
    }
    field_0x164 = -200.0f;
    field_0x168 = -200.0f;
    field_0x184[0] = 300.0f;
    field_0x184[1] = 300.0f;
    field_0x184[2] = 300.0f;
    field_0x198 = -450.0f;
    mEntryConScreen_0xc->search('Pmbabb07')->move(mConPmbabb07X_0x15c, mConPmbabb07Y_0x160 + field_0x164);
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, field_0x168);
    mEntryConScreen_0xc->search('Pstab04')->move(field_0x16c[0] + field_0x184[0], field_0x178[0]);
    mEntryConScreen_0xc->search('Phanb04')->move(field_0x16c[1] + field_0x184[1], field_0x178[1]);
    mEntryConScreen_0xc->search('Prub04')->move(field_0x16c[2] + field_0x184[2], field_0x178[2]);
    mEntryConScreen_0xc->search('Plibkk03')->move(mConPlibkk03X_0x190 + field_0x198, mConPlibkk03Y_0x194);
    field_0x1d0[0] = 0;
    field_0x240[0] = 0;
    field_0x210[0] = 0;
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 7;
}

void ConnectScreen_804B0F10::fn_803F2660() {
    field_0x240[0] = 0;
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 8;
}

void ConnectScreen_804B0F10::fn_803F2580() {
    field_0x240[0] = 0;
    field_0x1d0[0] = 5;
    if (field_0x1a8 == 0) {
        for (s32 i = 0; i < 4; i++) {
            if (i < field_0x1ac + 2) {
                gGameRoot_8053AAF8->mPlayerMask |= (u8)(1 << i);
                setPlayerKind(gGameRoot_8053AAF8, i, 1);
            } else {
                gGameRoot_8053AAF8->mPlayerMask &= ~(u8)(1 << i);
                setPlayerKind(gGameRoot_8053AAF8, i, 0);
            }
        }
    }
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 9;
}

// Enter state 10 (the results / entry screen field_0x10): per player, the
// 'Pblk' cover over the players beyond field_0x1ac + 2, the rupee count
// (fn_80403070) as three digit textures, the fn_8040305C - 1 markers of the
// four marker tables, the cursor panes by field_0x1b0[i] (3: joined,
// 4: not); then the panes start their slide-in (twin of
// AdvEntryScreen_804B0B00::fn_803E2A20).
void ConnectScreen_804B0F10::fn_803F1C70() {
    for (s32 i = 0; i < 4; i++) {
        if (i >= 1) {
            if (i > field_0x1ac + 1) {
                mHandicapScreen_0x10->search(lbl_80479908[i - 1])->show();
            } else {
                mHandicapScreen_0x10->search(lbl_80479908[i - 1])->hide();
            }
        }
        field_0x1e0[i] = fn_80403414(i);
        field_0x1f0[i] = fn_804033D4(i);
        field_0x200[i] = fn_8040336C(i);
        setRupeeDigits(i);
        setMarkers(i);
        mHandicapScreen_0x10->search(lbl_804793F8[i])->hide();
    }
    mPthabb07Pane_0x60->moveFromCentre_80402E08(0.0f, -200.0f);
    mPthabb07Pane_0x60->field_0x22 = 0;
    for (s32 i = 0; i < 4; i++) {
        if (i <= field_0x1ac + 1) {
            mPstrbPanes_0x64[i]->moveFromCentre_80402E08(0.0f, 150.0f);
            mPstrbPanes_0x64[i]->field_0x22 = 0;
        }
        if (i <= field_0x1ac + 1) {
            field_0x1b0[i] = 3;
        } else {
            field_0x1b0[i] = 4;
        }
        field_0x1d0[i] = 30;
        if (i <= field_0x1ac + 1) {
            if (field_0x1b0[i] < 3) {
                mHandicapScreen_0x10->search(lbl_804793B8[i])->hide();
                mHandicapScreen_0x10->search(lbl_804793D8[i])->show();
                mHandicapScreen_0x10->search(lbl_804793F8[i])->hide();
            } else if (field_0x1b0[i] == 3) {
                mHandicapScreen_0x10->search(lbl_804793B8[i])->hide();
                mHandicapScreen_0x10->search(lbl_804793D8[i])->show();
                mHandicapScreen_0x10->search(lbl_804793F8[i])->show();
            } else {
                mHandicapScreen_0x10->search(lbl_804793B8[i])->show();
                mHandicapScreen_0x10->search(lbl_804793D8[i])->hide();
                mHandicapScreen_0x10->search(lbl_804793F8[i])->hide();
            }
        } else {
            mHandicapScreen_0x10->search(lbl_804793B8[i])->hide();
            mHandicapScreen_0x10->search(lbl_804793D8[i])->hide();
            mHandicapScreen_0x10->search(lbl_804793F8[i])->hide();
        }
        s32 state = field_0x1b0[i];
        if (state <= 3) {
            f32 x = mHandicapScreen_0x10->search(lbl_804793D8[i])->getBounds()->i.x;
            mHandicapScreen_0x10->search(lbl_804793D8[i])->move(x, lbl_80543710[state]);
        }
        field_0x240[i] = 0;
        field_0x1d0[i] = 0;
    }
    mButtonGuidePane_0x74->moveFromCentre_80402E08(0.0f, -200.0f);
    mButtonGuidePane_0x74->field_0x22 = 0;
    field_0x24c = 0;
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 10;
}

// From here to fn_803F1C5C: plain functions that their callers inline and whose own copies the
// linker dropped. The original's .sdata2 has their literals (3.0f, then 800.0f and 640.0f) ahead
// of fn_803F1C70's, in the order of these functions from the bottom of the file up, so they were
// generated before it (tools/pool.py).
// fn_803FC46C's fade overlay: steps the alpha (mFadeAlpha_0x25d) up, runs the screen change at full
// black, steps it down again, and draws mFadePicture_0x5c over the screen.
// FAKEMATCH(crack-pass): pool helper failing R2 (1 call site, 26-line definition): split out only where the .sdata2 order needs it.
void ConnectScreen_804B0F10::drawFade() {
    if (mFadeState_0x25e != 0) {
        switch (mFadeState_0x25e) {
        case 1:
            if (mFadeAlpha_0x25d >= 245) {
                mFadeAlpha_0x25d = 255;
                mFadeState_0x25e = 2;
                (this->*lbl_804B0BDC[mNextState_0x1cc])();
            } else {
                mFadeAlpha_0x25d += 10;
            }
            break;
        case 2:
            if (mFadeAlpha_0x25d <= 10) {
                mFadeAlpha_0x25d = 0;
                mFadeState_0x25e = 0;
            } else {
                mFadeAlpha_0x25d -= 10;
            }
            break;
        }
        gGameRoot2_8053AB10->setPort_8013B490();
        mFadePicture_0x5c->setAlpha(mFadeAlpha_0x25d);
        mFadePicture_0x5c->draw(0.0f, 0.0f, 800.0f, 640.0f, false, false, false);
    }
}

// Enters state 13 like fn_803F1C5C and fn_803F1C18 below enter 11 and 12; when field_0x1ac is 1 it also
// draws lbl_80529DEC.field_0x64 (0 to 2) at random when it is unset.
// R2 pool helper (inlined at 4 call sites); was enterState13.
void ConnectScreen_804B0F10::pool_80543748() {
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 13;
    field_0x350 = 6;
    lbl_80529DEC.field_0x23e[0] = 0;
    if (field_0x1ac == 1 && lbl_80529DEC.field_0x64 == -1) {
        s32 r = 3.0f * randomFloat();
        if (r >= 3) {
            r = 2;
        }
        lbl_80529DEC.field_0x64 = r;
    }
}

void ConnectScreen_804B0F10::fn_803F1C5C() {
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 11;
}

void ConnectScreen_804B0F10::fn_803F1C18() {
    field_0x58->fn_8043670C(1);
    mPrevState_0x1c8 = mState_0x1c4;
    mState_0x1c4 = 12;
}

// FIXME: 98.83 %, scheduling+regalloc; behaviour clean.
// Same length. The rodata base offsets differ (.rodata not
// split yet: the tables above sit at other offsets from the file's base), and
// in the 112-212 and 212+ phases the i / 2 + (i % 2) * 2 index is scheduled
// differently (the original computes i % 2 first, then i / 2). The twin
// AdvEntryScreen_804B0B00::fn_803E1668 (rodata split) shows the same index scheduling.
void ConnectScreen_804B0F10::fn_803F0A54() {
    f32 ratio = (f32)mEntryConScreen_0xc->search(lbl_80479168[0])->getAlpha() / (f32)field_0x335[0];
    JGeometry::TVec3f pos;
    if (field_0x210[0] < 100) {
        for (s32 i = 0; i < 4; i++) {
            if (lbl_80479920[field_0x1ac][i] != 0) {
                SpriteParams_801F5AE0 params;
                params.field_0x26 = 0;
                params.field_0x10.a = 255.0f * ratio;
                f32 x;
                PANE_CENTRE_X(x, lbl_80479920[field_0x1ac][i]);
                pos.x = toSpriteX(x);
                f32 y;
                PANE_CENTRE_Y(y, lbl_80479920[field_0x1ac][i]);
                pos.y = toSpriteY(y);
                pos.z = 0.0f;
                params.field_0x0[7] = i + 12;
                s32 frame = lbl_80478AA0[field_0x210[0] % 30] + 0x10;
                void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
                gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, frame, &params, 1.0f, 1.0f);
            }
        }
    } else if (field_0x210[0] < 112) {
        // Slide from the 2/3-player panes to the 4-player ones.
        for (s32 i = 3; i >= 0; i--) {
            SpriteParams_801F5AE0 params;
            params.field_0x26 = 0;
            params.field_0x10.a = 255.0f * ratio;
            f32 from;
            f32 to;
            switch (field_0x1ac) {
            case 0:
                PANE_CENTRE_X(from, lbl_80479920[field_0x1ac][i % 2]);
                PANE_CENTRE_X(to, lbl_80479920[2][i / 2 + (i % 2) * 2]);
                break;
            case 1:
                if (i != 3) {
                    PANE_CENTRE_X(from, lbl_80479920[field_0x1ac][i]);
                    PANE_CENTRE_X(to, lbl_80479920[2][i]);
                } else {
                    PANE_CENTRE_X(from, lbl_80479920[field_0x1ac][2]);
                    PANE_CENTRE_X(to, lbl_80479920[2][i]);
                }
                break;
            }
            pos.x = toSpriteX((to - from) * ((f32)(field_0x210[0] - 100) / 12.0f) + from);
            f32 y;
            PANE_CENTRE_Y(y, lbl_80479920[2][i]);
                pos.y = toSpriteY(y);
            pos.z = 0.0f;
            params.field_0x0[7] = i + 12;
            void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
            gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, 0x10, &params, 1.0f, 1.0f);
        }
    } else if (field_0x210[0] < 212) {
        for (s32 i = 0; i < 4; i++) {
            SpriteParams_801F5AE0 params;
            params.field_0x26 = 0;
            params.field_0x10.a = 255.0f * ratio;
            f32 x;
            PANE_CENTRE_X(x, lbl_80479920[2][i]);
                pos.x = toSpriteX(x);
            f32 y;
            PANE_CENTRE_Y(y, lbl_80479920[2][i]);
                pos.y = toSpriteY(y);
            pos.z = 0.0f;
            if (field_0x1ac == 0) {
                params.field_0x0[7] = i / 2 + (i % 2) * 2 + 12;
            } else {
                params.field_0x0[7] = i + 12;
            }
            s32 frame = lbl_80478AA0[field_0x210[0] % 30] + 0x10;
            void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
            gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, frame, &params, 1.0f, 1.0f);
        }
    } else {
        // Slide back to the 2/3-player panes.
        for (s32 i = 3; i >= 0; i--) {
            SpriteParams_801F5AE0 params;
            params.field_0x26 = 0;
            params.field_0x10.a = 255.0f * ratio;
            f32 from;
            f32 to;
            switch (field_0x1ac) {
            case 0:
                PANE_CENTRE_X(from, lbl_80479920[2][i / 2 + (i % 2) * 2]);
                PANE_CENTRE_X(to, lbl_80479920[field_0x1ac][i % 2]);
                break;
            case 1:
                if (i != 3) {
                    PANE_CENTRE_X(from, lbl_80479920[2][i]);
                    PANE_CENTRE_X(to, lbl_80479920[field_0x1ac][i]);
                } else {
                    PANE_CENTRE_X(from, lbl_80479920[2][i]);
                    PANE_CENTRE_X(to, lbl_80479920[field_0x1ac][2]);
                }
                break;
            }
            pos.x = toSpriteX((to - from) * ((f32)(field_0x210[0] - 212) / 12.0f) + from);
            f32 y;
            PANE_CENTRE_Y(y, lbl_80479920[2][i]);
                pos.y = toSpriteY(y);
            pos.z = 0.0f;
            params.field_0x0[7] = i + 12;
            void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', "player_sob.bin");
            gGameRoot2_8053AB10->field_0x20->drawSobSprite_802F86CC(&pos, res, 0x10, &params, 1.0f, 1.0f);
        }
    }
}
