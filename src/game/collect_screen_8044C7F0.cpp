#include "game/GameAudio.h"
#include "game/cls_804B1D58.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/EmitterDelete.h"
#include "game/Unk_8045A080.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "game/Message.h"
#include "game/save_data_803B8C74.h"
#include "game/tu_80379F84.h"
#include "game/act/act_wizzrobe.h"
#include "JSystem/J2D/J2DScreen.h"
#include "JSystem/J2D/J2DGrafContext.h"
#include "JSystem/J2D/J2DPicture.h"
#include "JSystem/J2D/J2DAnmLoader.h"
#include "dolphin/os/OSFastCast.h"

void* getGame2DArchiveResource_80403084(u32 type, const char* name);

// The pane tag tables of the unit (.rodata 0x80490FC8..0x804912E8, back to back).
static const u64 lbl_80490FC8[3] = {'Pcntn01', 'Psc01', 'Psg01'};
static const u64 lbl_80490FE0[3] = {'Wcntn01', 'Wsc01', 'Wsg01'};
static const u64 lbl_80490FF8[3] = {'Pcntnk01', 'Psck01', 'Psgk01'};
static const u64 lbl_80491010[6] = {'Ps01', 'Ps02', 'Ps03', 'Ps04', 'Ps05', 'Ps06'};
static const u64 lbl_80491040[6] = {'Psk01', 'Psk02', 'Psk03', 'Psk04', 'Psk05', 'Psk06'};
static const u64 lbl_80491070[6] = {'Prs01', 'Prs02', 'Prs03', 'Prs04', 'Prs05', 'Prs06'};
static const u64 lbl_804910A0[6] = {'Prsk01', 'Prsk02', 'Prsk03', 'Prsk04', 'Prsk05', 'Prsk06'};
static const u64 lbl_804910D0[6] = {'Pts01', 'Pts02', 'Pts03', 'Pts04', 'Pts05', 'Pts06'};
static const u64 lbl_80491100[6] = {'Ptsk01', 'Ptsk02', 'Ptsk03', 'Ptsk04', 'Ptsk05', 'Ptsk06'};
static const u64 lbl_80491130[7] = {'Padhu12', 'Padhu22', 'Padhu32', 'Padhu42', 'Padhu52', 'Padhu62', 'Padhu72'};
static const u64 lbl_80491168[7] = {'Padvw11', 'Padvw21', 'Padvw31', 'Padvw41', 'Padvw51', 'Padvw61', 'Padvw71'};
static const u64 lbl_804911A0[7] = {'Padvw12', 'Padvw22', 'Padvw32', 'Padvw42', 'Padvw52', 'Padvw62', 'Padvw72'};
static const u64 lbl_804911D8[7] = {'Phu01', 'Phu02', 'Phu03', 'Phu04', 'Phu05', 'Phu06', 'Phu07'};
static const u64 lbl_80491210[4] = {'Pjb02', 'Pjg02', 'Pjr02', 'Pjp02'};
static const u64 lbl_80491230[4] = {'Pjb01', 'Pjg01', 'Pjr01', 'Pjp01'};
static const u64 lbl_80491250[4] = {'Pjb03', 'Pjg03', 'Pjr03', 'Pjp03'};
static const u64 lbl_80491270[15] = {'Ndata01', 'Pswb01', 'Ndata09', 'Ndata07', 'Ndata04', 'Ndata06', 'Ndatal01', 'Psw02', 'Pfab01', 'Ndata08', 'Ndata03', 'Ndataj02', 'Ndataj01', 'Ndatat01', 'Ndata02'};

// The rupee digit textures (.data; the strings sit in .rodata after the tag tables).
static const char* lbl_804B1D30[10] = {
    "kk_rupyNum_00.bti", "kk_rupyNum_01.bti", "kk_rupyNum_02.bti", "kk_rupyNum_03.bti", "kk_rupyNum_04.bti",
    "kk_rupyNum_05.bti", "kk_rupyNum_06.bti", "kk_rupyNum_07.bti", "kk_rupyNum_08.bti", "kk_rupyNum_09.bti",
};

// Effect ids of the first list's emitters (.rodata 0x804913B0..0x80491400).
static const u16 lbl_804913B0[8] = {0xDC, 0xE6, 0xE0, 0xDE, 0xE4, 0xE2, 0xE8, 0};
static const u16 lbl_804913C0[8] = {0xDD, 0xE7, 0xE1, 0xDF, 0xE5, 0xE3, 0xE9, 0};
static const u16 lbl_804913D0[8] = {0x1E8, 0x1F7, 0x1EE, 0x1EB, 0x1F4, 0x1F1, 0x1FA, 0};
static const u16 lbl_804913E0[8] = {0x1E9, 0x1F8, 0x1EF, 0x1EC, 0x1F5, 0x1F2, 0x1FB, 0};
static const u16 lbl_804913F0[8] = {0x1EA, 0x1F9, 0x1F0, 0x1ED, 0x1F6, 0x1F3, 0x1FC, 0};

// Effect ids of the second list's emitters (.sdata2, before the unit's float literals).
static const u16 lbl_80543DD8[4] = {0xD8, 0xD9, 0xDB, 0xDA};
static const u16 lbl_80543DE0[4] = {0x1DC, 0x1DF, 0x1E5, 0x1E2};
static const u16 lbl_80543DE8[4] = {0x1DD, 0x1E0, 0x1E6, 0x1E3};
static const u16 lbl_80543DF0[4] = {0x1DE, 0x1E1, 0x1E7, 0x1E4};

void setWindowContentsColor_80453884(J2DWindow* window, WindowCornerColors_80453830 colors) {
    window->setContentsColor(colors.field_0x0, colors.field_0x4, colors.field_0x8, colors.field_0xc);
}

// Not auto-inlined: fn_8044F680, its only caller, calls it out of line in the original
// (docs/INLINING.md, pragma rule 1).
#pragma auto_inline off
JGeometry::TVec3f* fn_80453874(JGeometry::TVec3f* vec, f32 x, f32 y, f32 z) {
    vec->x = x;
    vec->y = y;
    vec->z = z;
    return vec;
}
#pragma auto_inline reset

// Out-of-line copy of JPABaseEmitter::isEnableDeleteEmitter().
bool fn_80453848(JPABaseEmitter* emitter) {
    return emitter->isEnableDeleteEmitter();
}

WindowCornerColors_80453830::WindowCornerColors_80453830() {}

// FIXME: 97.63 %, missing/extra; behaviour near.
CollectScreen_804B1D58::CollectScreen_804B1D58() {
    lbl_8053AF40 = this;
    mScreen = new J2DScreen;
    mScreen->setPriority("collect.blo", 0x1100000, lbl_80529DEC.mGame2DArchive_0x4c);
    OSInitFastCast();
    for (s32 i = 0; i < 4; i++) {
        field_0xd4 = getGame2DArchiveResource_80403084('SCRN', "collect.btk");
        field_0xd8[i] = static_cast<J2DAnmTextureSRTKey*>(J2DAnmLoaderDataBase::load(field_0xd4));
        field_0xd8[i]->searchUpdateMaterialID(mScreen);
        mScreen->search(lbl_80491250[i])->setAnimation(field_0xd8[i]);
    }
    field_0x124 = 0;
    field_0xe8 = getGame2DArchiveResource_80403084('SCRN', "collect_02.btk");
    field_0xec = static_cast<J2DAnmTextureSRTKey*>(J2DAnmLoaderDataBase::load(field_0xe8));
    field_0xec->searchUpdateMaterialID(mScreen);
    mScreen->search('Ppo01')->setAnimation(field_0xec);
    field_0x128 = 0;
    field_0xf0 = getGame2DArchiveResource_80403084('SCRN', "collect_03.btk");
    mAnm_0xf4 = static_cast<J2DAnmTextureSRTKey*>(J2DAnmLoaderDataBase::load(field_0xf0));
    mAnm_0xf4->searchUpdateMaterialID(mScreen);
    mScreen->search('Ppo02')->setAnimation(mAnm_0xf4);
    field_0x12c = 0;
    field_0x13e = 0;
    field_0xcc = getGame2DArchiveResource_80403084('SCRN', "collect.brk");
    mAnm_0xd0 = static_cast<J2DAnmTevRegKey*>(J2DAnmLoaderDataBase::load(field_0xcc));
    mScreen->setAnimation(mAnm_0xd0);
    field_0x130 = 0;
    field_0x132 = 0;
    field_0x114 = mScreen->search('Pcul01')->getBounds()->i.x;
    field_0x118 = mScreen->search('Pcul01')->getBounds()->i.y;
    for (s32 i = 0; i < 3; i++) {
        field_0x108[i] = mScreen->search(lbl_80490FC8[i])->getBounds()->i.y -
                         mScreen->search(lbl_80490FC8[0])->getBounds()->i.y;
    }
    field_0x13b = mScreen->search(lbl_80491210[0])->getAlpha();
    field_0x13c = mScreen->search(lbl_80491230[0])->getAlpha();
    field_0x13d = mScreen->search(lbl_80491250[0])->getAlpha();
    field_0x139 = mScreen->search(lbl_80491168[0])->getAlpha();
    field_0x13a = mScreen->search(lbl_804911A0[0])->getAlpha();
    for (s32 i = 0; i < 7; i++) {
        mScreen->search(lbl_80491168[i])->hide();
        mScreen->search(lbl_804911A0[i])->hide();
    }
    for (s32 i = 0; i < 2; i++) {
        field_0x154[i] = static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->getBlack();
        field_0x15c[i] = static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->getWhite();
        field_0x144[i] = static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->getBlack();
        field_0x14c[i] = static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->getWhite();
        J2DWindow* window = static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]));
        field_0x164[i].field_0x0 = window->mContentsColorA;
        field_0x164[i].field_0x4 = window->mContentsColorB;
        field_0x164[i].field_0x8 = window->mContentsColorC;
        field_0x164[i].field_0xc = window->mContentsColorD;
        field_0x15c[i].a = 255;
        field_0x154[i].a = 0;
        field_0x14c[i].a = 255;
        field_0x144[i].a = 255;
    }
    field_0x164[0].field_0xc.a = 255;
    field_0x164[0].field_0x8.a = 255;
    field_0x164[0].field_0x4.a = 255;
    field_0x164[0].field_0x0.a = 255;
    field_0x164[1].field_0xc.a = 200;
    field_0x164[1].field_0x8.a = 200;
    field_0x164[1].field_0x4.a = 200;
    field_0x164[1].field_0x0.a = 200;
    field_0x15c[0].r = 0xA7;
    field_0x15c[0].g = 0x4C;
    field_0x15c[0].b = 0x2A;
    field_0x154[0].r = 0x27;
    field_0x154[0].g = 0x10;
    field_0x154[0].b = 0;
    field_0x15c[1].r = 0xFF;
    field_0x15c[1].g = 0xED;
    field_0x15c[1].b = 0xA0;
    field_0x154[1].r = 0;
    field_0x154[1].g = 0;
    field_0x154[1].b = 0;
    field_0x14c[0].r = 0x7F;
    field_0x14c[0].g = 0x51;
    field_0x14c[0].b = 0x18;
    field_0x144[0].r = 0x7F;
    field_0x144[0].g = 0x51;
    field_0x144[0].b = 0x18;
    field_0x14c[1].r = 0x7F;
    field_0x14c[1].g = 0x51;
    field_0x14c[1].b = 0x18;
    field_0x144[1].r = 0x7F;
    field_0x144[1].g = 0x51;
    field_0x144[1].b = 0x18;
    field_0x164[0].field_0x0.r = 0xC0;
    field_0x164[0].field_0x0.g = 0x91;
    field_0x164[0].field_0x0.b = 0x4C;
    field_0x164[0].field_0x4.r = 0xC0;
    field_0x164[0].field_0x4.g = 0x91;
    field_0x164[0].field_0x4.b = 0x4C;
    field_0x164[0].field_0x8.r = 0xE6;
    field_0x164[0].field_0x8.g = 0xE1;
    field_0x164[0].field_0x8.b = 0x87;
    field_0x164[0].field_0xc.r = 0xE6;
    field_0x164[0].field_0xc.g = 0xE1;
    field_0x164[0].field_0xc.b = 0x87;
    field_0x164[1].field_0x0.r = 0xA9;
    field_0x164[1].field_0x0.g = 0x80;
    field_0x164[1].field_0x0.b = 0x46;
    field_0x164[1].field_0x4.r = 0xA9;
    field_0x164[1].field_0x4.g = 0x80;
    field_0x164[1].field_0x4.b = 0x46;
    field_0x164[1].field_0x8.r = 0xA9;
    field_0x164[1].field_0x8.g = 0x80;
    field_0x164[1].field_0x8.b = 0x46;
    field_0x164[1].field_0xc.r = 0xA9;
    field_0x164[1].field_0xc.g = 0x80;
    field_0x164[1].field_0xc.b = 0x46;
    mScreen->search(lbl_80490FE0[1])->setAlpha(255);
    field_0x8 = new PaneCtrl_804AF86C;
    field_0x8->setPane_80402F04(mScreen->search('Pblack'));
    for (s32 i = 0; i < 15; i++) {
        field_0xc[i] = new PaneCtrl_804AF86C;
        field_0xc[i]->setPane_80402F04(mScreen->search(lbl_80491270[i]));
    }
    for (s32 i = 0; i < 3; i++) {
        field_0x48[i] = new PaneCtrl_804AF86C;
        field_0x48[i]->setPane_80402F04(mScreen->search(lbl_80490FC8[i]));
        field_0x54[i] = new PaneCtrl_804AF86C;
        field_0x54[i]->setPane_80402F04(mScreen->search(lbl_80490FE0[i]));
        field_0x60[i] = new PaneCtrl_804AF86C;
        field_0x60[i]->setPane_80402F04(mScreen->search(lbl_80490FF8[i]));
    }
    field_0xf8 = 0;
    field_0xfe = 0;
    field_0xfa = 2;
    field_0xfc = 0;
    field_0x8->mPane->setAlpha(0);
    field_0x8->field_0x26 = 0;
    for (s32 i = 0; i < 15; i++) {
        field_0xc[i]->moveFromCentre_80402E08(0.0f, -480.0f);
        field_0xc[i]->field_0x22 = 0;
    }
    for (s32 i = 0; i < 3; i++) {
        if (i == field_0xf8) {
            static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[0], field_0x15c[0]);
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[0], field_0x14c[0]);
            setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[0]);
            mScreen->search(lbl_80490FE0[i])->setAlpha(255);
        } else {
            static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[1], field_0x15c[1]);
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[1], field_0x14c[1]);
            setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[1]);
            mScreen->search(lbl_80490FE0[i])->setAlpha(200);
        }
    }
    field_0x136 = 0;
    field_0x13f = 1;
    field_0x140 = 0;
    field_0x120 = 0;
    field_0x137 = 0;
    field_0x134 = 0;
    field_0x138 = 0;
    for (s32 i = 0; i < 7; i++) {
        field_0x6c[i] = NULL;
        field_0x88[i] = NULL;
    }
    for (s32 i = 0; i < 4; i++) {
        field_0xb0[i] = NULL;
    }
    for (s32 i = 0; i < 3; i++) {
        field_0xa4[i] = NULL;
        field_0xc0[i] = NULL;
    }
}

CollectScreen_804B1D58::~CollectScreen_804B1D58() {
    gAudioMgr_8053AF80->resumeSe_80459274();
    fn_8044C7F0();
    delete mScreen;
    mScreen = NULL;
    for (s32 i = 0; i < 4; i++) {
        delete field_0xd8[i];
        field_0xd8[i] = NULL;
    }
    delete field_0xec;
    field_0xec = NULL;
    delete mAnm_0xf4;
    mAnm_0xf4 = NULL;
    delete mAnm_0xd0;
    mAnm_0xd0 = NULL;
    delete field_0x8;
    field_0x8 = NULL;
    for (s32 i = 0; i < 15; i++) {
        delete field_0xc[i];
        field_0xc[i] = NULL;
    }
    for (s32 i = 0; i < 3; i++) {
        delete field_0x48[i];
        field_0x48[i] = NULL;
        delete field_0x54[i];
        field_0x54[i] = NULL;
        delete field_0x60[i];
        field_0x60[i] = NULL;
    }
    lbl_8053AF40 = NULL;
}

// FIXME: 99.18 %, missing/extra; behaviour clean.
// register choice in the first loop differs (the original keeps the zero shared with the counter).
void CollectScreen_804B1D58::fn_80452350() {
    lbl_8053AEC0->fn_804310CC();
    field_0xf8 = 0;
    field_0xfe = 0;
    for (s32 i = 0; i < 3; i++) {
        field_0x48[i]->moveFromCentre_80402E08(300.0f, 0.0f);
        field_0x60[i]->moveFromCentre_80402E08(300.0f, 0.0f);
        field_0x48[i]->field_0x20 = 0;
        field_0x60[i]->field_0x20 = 0;
        field_0x48[i]->mPane->setAlpha(0);
        field_0x48[i]->field_0x26 = 0;
        field_0x54[i]->mPane->setAlpha(0);
        field_0x54[i]->field_0x26 = 0;
        field_0x60[i]->mPane->setAlpha(0);
        field_0x60[i]->field_0x26 = 0;
    }
    mScreen->search('Pcul01')->move(300.0f + field_0x114, field_0x118 + field_0x108[field_0xf8]);
    mScreen->search('Pcul01')->setAlpha(0);
    field_0x132 = 0;
    field_0xfe = 0;
    field_0xfa = 2;
    field_0xfc = 0;
    field_0x8->mPane->setAlpha(0);
    field_0x8->field_0x26 = 0;
    for (s32 i = 0; i < 15; i++) {
        field_0xc[i]->moveFromCentre_80402E08(0.0f, -480.0f);
        field_0xc[i]->field_0x22 = 0;
    }
    if (gGameRoot_8053AAF8->field_0x7f != 0 &&
        ((lbl_80529DEC.mStage_0x118 == 0 && lbl_80529DEC.mLevel_0x11c == 2) ||
         (lbl_80529DEC.mStage_0x118 == 1 && lbl_80529DEC.mLevel_0x11c == 2) ||
         (lbl_80529DEC.mStage_0x118 == 2 && lbl_80529DEC.mLevel_0x11c == 2) ||
         (lbl_80529DEC.mStage_0x118 == 3 && lbl_80529DEC.mLevel_0x11c == 2) ||
         (lbl_80529DEC.mStage_0x118 == 4 && lbl_80529DEC.mLevel_0x11c == 2) ||
         (lbl_80529DEC.mStage_0x118 == 5 && lbl_80529DEC.mLevel_0x11c == 2) ||
         (lbl_80529DEC.mStage_0x118 == 6 && lbl_80529DEC.mLevel_0x11c == 2) ||
         (lbl_80529DEC.mStage_0x118 == 7 && lbl_80529DEC.mLevel_0x11c == 1))) {
        const ResTIMG* image = static_cast<const ResTIMG*>(getMain2DResource_804030C4('TIMG', "kk_pYback_01.bti"));
        static_cast<J2DPicture*>(mScreen->search('Psc01'))->changeTexture(image, 0);
    } else {
        const ResTIMG* image = static_cast<const ResTIMG*>(getGame2DArchiveResource_80403084('TIMG', "kk_pCselect_01.bti"));
        static_cast<J2DPicture*>(mScreen->search('Psc01'))->changeTexture(image, 0);
    }
    fn_8044D894();
    field_0x184 = 9;
}

void CollectScreen_804B1D58::fn_80452308() {
    gGameRoot2_8053AB10->setPort_8013B490();
    mScreen->draw(0.0f, 0.0f, gGameRoot2_8053AB10->field_0x10);
}

void CollectScreen_804B1D58::fn_804522C8() {
    if (field_0xfa == 7 || field_0xfa == 8 || field_0xfa == 9) {
        lbl_8053AEC0->fn_804316EC();
    }
}

// Steps the screen's states (field_0xfa): slides the tabs and data panes in and out, moves the
// cursor between the three tabs, runs the yes/no window, plays the two row-clear sequences;
// then blinks 'Pswbli' / 'Pcul01', runs the animations and keeps the emitters on their panes.
// FIXME: 99.03 %, missing/extra; behaviour drift.
s32 CollectScreen_804B1D58::fn_8044F680() {
    s32 i;
    field_0x184 = 9;
    s16 start = lbl_8050DB0C.field_0x4c[(0x238 - 0x4C) / 2];
    u8 done = 0;
    s16 frames = lbl_8050DB0C.field_0x4c[(0x23C - 0x4C) / 2];
    s16 step = lbl_8050DB0C.field_0x4c[(0x23A - 0x4C) / 2];
    if (field_0xfa == 2 || field_0xfa == 3) {
        if (field_0x137 == 0) {
            if (field_0xfe == 0) {
                field_0xc[14]->moveFromCentre_80402E08(0.0f, 0.0f);
            }
            field_0xfe++;
            if (field_0xfe >= start) {
                for (s32 i = 0; i < 3; i++) {
                    if (field_0xfe >= start + i * step) {
                        if (i == 2) {
                            done = field_0x48[i]->slideX_80402B10(frames, 0, 300.0f, 0.0f);
                        } else {
                            field_0x48[i]->slideX_80402B10(frames, 0, 300.0f, 0.0f);
                        }
                        field_0x60[i]->slideX_80402B10(frames, 0, 300.0f, 0.0f);
                        field_0x48[i]->animateAlpha_80402628(frames, 0, field_0x48[i]->getAlpha());
                        field_0x54[i]->animateAlpha_80402628(frames, 0, field_0x54[i]->getAlpha());
                        field_0x60[i]->animateAlpha_80402628(frames, 0, field_0x60[i]->getAlpha());
                        if (i == field_0xf8) {
                            f32 x = field_0x48[i]->mPane->getBounds()->i.x;
                            mScreen->search('Pcul01')->move(field_0x114 + (x - field_0x48[i]->field_0x8),
                                                            field_0x118 + field_0x108[field_0xf8]);
                        }
                    }
                }
            }
        } else {
            for (s32 i = 0; i < 3; i++) {
                field_0x48[i]->moveFromCentre_80402E08(0.0f, 0.0f);
                field_0x60[i]->moveFromCentre_80402E08(0.0f, 0.0f);
                field_0x48[i]->mPane->setAlpha(field_0x48[i]->getAlpha());
                field_0x54[i]->mPane->setAlpha(field_0x54[i]->getAlpha());
                field_0x60[i]->mPane->setAlpha(field_0x60[i]->getAlpha());
            }
            mScreen->search('Pcul01')->move(field_0x114, field_0x118 + field_0x108[field_0xf8]);
            done = 1;
        }
    }

    switch (field_0xfa) {
    case 2:
        if (field_0x137 == 0) {
            field_0x8->animateAlpha_80402628(16, 0, field_0x8->getAlpha());
            u8 arrived = field_0xc[0]->animateMoveY_80402940(16, 0, -480.0f, lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2]);
            for (s32 i = 1; i < 15; i++) {
                if (i != 14) {
                    field_0xc[i]->animateMoveY_80402940(16, 0, -480.0f, lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2]);
                }
            }
            if (arrived) {
                field_0xc[0]->field_0x22 = 0;
                field_0xc[1]->field_0x22 = 0;
                field_0xc[2]->field_0x22 = 0;
                field_0xc[3]->field_0x22 = 0;
                field_0xc[4]->field_0x22 = 0;
                field_0xc[5]->field_0x22 = 0;
                field_0xc[6]->field_0x22 = 0;
                field_0xc[7]->field_0x22 = 0;
                field_0xc[8]->field_0x22 = 0;
                field_0xc[9]->field_0x22 = 0;
                field_0xc[10]->field_0x22 = 0;
                field_0xc[11]->field_0x22 = 0;
                field_0xc[12]->field_0x22 = 0;
                field_0xc[13]->field_0x22 = 0;
                field_0xc[14]->field_0x22 = 0;
                field_0xfa = 3;
            }
        } else {
            field_0x8->animateAlpha_80402628(lbl_8050DB0C.field_0x4c[(0x8C - 0x4C) / 2], 0, field_0x8->getAlpha());
            u8 arrived = field_0xc[0]->animateMoveY_80402940(lbl_8050DB0C.field_0x4c[(0x8C - 0x4C) / 2], 0, -480.0f, 0.0f);
            for (s32 i = 1; i < 15; i++) {
                field_0xc[i]->animateMoveY_80402940(lbl_8050DB0C.field_0x4c[(0x8C - 0x4C) / 2], 0, -480.0f, 0.0f);
            }
            if (arrived) {
                field_0xc[0]->field_0x22 = 0;
                field_0xc[1]->field_0x22 = 0;
                field_0xc[2]->field_0x22 = 0;
                field_0xc[3]->field_0x22 = 0;
                field_0xc[4]->field_0x22 = 0;
                field_0xc[5]->field_0x22 = 0;
                field_0xc[6]->field_0x22 = 0;
                field_0xc[7]->field_0x22 = 0;
                field_0xc[8]->field_0x22 = 0;
                field_0xc[9]->field_0x22 = 0;
                field_0xc[10]->field_0x22 = 0;
                field_0xc[11]->field_0x22 = 0;
                field_0xc[12]->field_0x22 = 0;
                field_0xc[13]->field_0x22 = 0;
                field_0xc[14]->field_0x22 = 0;
                if (field_0x137 == 1) {
                    field_0xfa = 14;
                } else {
                    field_0xfa = 15;
                }
            }
        }
        break;
    case 3: {
        u8 arrived = field_0xc[0]->animateMoveY_80402940(lbl_8050DB0C.field_0x4c[(0x8E - 0x4C) / 2], 2,
                                               lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2], 0.0f);
        for (s32 i = 1; i < 15; i++) {
            if (i != 14 || field_0x137 != 0) {
                field_0xc[i]->animateMoveY_80402940(lbl_8050DB0C.field_0x4c[(0x8E - 0x4C) / 2], 2,
                                          lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2], 0.0f);
            }
        }
        if (arrived) {
            switch (field_0x137) {
            case 1:
                field_0xfa = 14;
                break;
            case 2:
                field_0xfa = 15;
                break;
            default:
                if (done) {
                    field_0xfa = 5;
                }
                break;
            }
        }
        break;
    }
    case 5: {
        if (field_0xfc != 0) {
            field_0xfc++;
            if (field_0xfc > 10) {
                field_0xfc = 0;
            }
        }
        if (field_0xf8 > 0 && lbl_8053AD30->fn_80309A9C(8, -1)) {
            field_0xf8--;
            field_0xfc = 1;
            field_0x132 = 30;
            for (s32 i = 0; i < 3; i++) {
                if (i == field_0xf8) {
                    static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[0], field_0x15c[0]);
                    static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[0], field_0x14c[0]);
                    setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[0]);
                    mScreen->search(lbl_80490FE0[i])->setAlpha(255);
                } else {
                    static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[1], field_0x15c[1]);
                    static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[1], field_0x14c[1]);
                    setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[1]);
                    mScreen->search(lbl_80490FE0[i])->setAlpha(200);
                }
            }
            gAudioMgr_8053AF80->playSystemSound_80458880(0, -1);
        } else if (field_0xf8 < 2 && lbl_8053AD30->fn_80309A9C(4, -1)) {
            field_0xf8++;
            field_0xfc = 1;
            field_0x132 = 30;
            for (s32 i = 0; i < 3; i++) {
                if (i == field_0xf8) {
                    static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[0], field_0x15c[0]);
                    static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[0], field_0x14c[0]);
                    setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[0]);
                    mScreen->search(lbl_80490FE0[i])->setAlpha(255);
                } else {
                    static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[1], field_0x15c[1]);
                    static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[1], field_0x14c[1]);
                    setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[1]);
                    mScreen->search(lbl_80490FE0[i])->setAlpha(200);
                }
            }
            gAudioMgr_8053AF80->playSystemSound_80458880(0, -1);
        } else if (lbl_8053AD30->fn_80309C4C(0x1100, -1)) {
            if (field_0xf8 == 0) {
                field_0xfa = 10;
            } else {
                field_0xfa = 10;
            }
            field_0xfc = 1;
            field_0x132 = 30;
            gAudioMgr_8053AF80->playSystemSound_80458880(0xB, -1);
        } else if (lbl_8053AD30->fn_80309C4C(0x200, -1)) {
            field_0xf8 = 0;
            for (s32 i = 0; i < 3; i++) {
                if (i == field_0xf8) {
                    static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[0], field_0x15c[0]);
                    static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[0], field_0x14c[0]);
                    setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[0]);
                    mScreen->search(lbl_80490FE0[i])->setAlpha(255);
                } else {
                    static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[1], field_0x15c[1]);
                    static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[1], field_0x14c[1]);
                    setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[1]);
                    mScreen->search(lbl_80490FE0[i])->setAlpha(200);
                }
            }
            field_0xfa = 10;
            field_0xfc = 1;
            field_0x132 = 30;
            gAudioMgr_8053AF80->playSystemSound_80458880(0xB, -1);
        }
        s32 bounce = field_0xfc < 5 ? field_0xfc : 10 - field_0xfc;
        f32 offset = 5.0f * (bounce * bounce) / 25.0f;
        mScreen->search('Pcul01')->move(field_0x114, offset + (field_0x118 + field_0x108[field_0xf8]));
        for (s32 i = 0; i < 3; i++) {
            if (i == field_0xf8) {
                field_0x48[i]->moveFromCentre_80402E08(0.0f, offset);
                field_0x54[i]->moveFromCentre_80402E08(0.0f, offset);
            } else {
                field_0x48[i]->moveFromCentre_80402E08(0.0f, 0.0f);
                field_0x54[i]->moveFromCentre_80402E08(0.0f, 0.0f);
            }
        }
        break;
    }
    case 15:
        field_0x134++;
        if (field_0x134 < 172) {
            if (field_0x134 == 1) {
                mScreen->search(lbl_80491168[field_0x138])->setAlpha(0);
                mScreen->search(lbl_804911A0[field_0x138])->setAlpha(0);
            } else if (field_0x134 == 10) {
                for (s32 i = 0; i < 3; i++) {
                    field_0xa4[i]->clearStatus(1);
                    field_0xa4[i]->clearStatus(2);
                    field_0xa4[i]->clearStatus(4);
                }
                gAudioMgr_8053AF80->playSystemSound_80458880(0x5E, -1);
                if (!fn_8019CE40(6, 3) && field_0x138 == 6) {
                    gAudioMgr_8053AF80->playSystemSound_80458880(0x60, -1);
                }
            }
        } else if (field_0x134 == 172) {
            field_0x6c[field_0x138]->clearStatus(1);
            field_0x6c[field_0x138]->clearStatus(2);
            field_0x6c[field_0x138]->clearStatus(4);
            field_0x88[field_0x138]->clearStatus(1);
            field_0x88[field_0x138]->clearStatus(2);
            field_0x88[field_0x138]->clearStatus(4);
            mScreen->search(lbl_80491168[field_0x138])->setAlpha(field_0x139);
            mScreen->search(lbl_804911A0[field_0x138])->setAlpha(field_0x13a);
        } else if (field_0x134 == lbl_8050DB0C.field_0x4c[(0x2E8 - 0x4C) / 2] + 172) {
            getGameView_802D6A9C()->field_0x131f8 |= (u8)(1 << field_0x138);
            field_0xfa = 12;
            field_0x8->field_0x26 = 0;
        }
        break;
    case 14:
        field_0x134++;
        if (field_0x134 < 20) {
            if (field_0x134 == 10) {
                for (s32 i = 0; i < 3; i++) {
                    field_0xc0[i]->clearStatus(1);
                    field_0xc0[i]->clearStatus(2);
                    field_0xc0[i]->clearStatus(4);
                }
                gAudioMgr_8053AF80->playSystemSound_80458880(0x5D, -1);
                if (!fn_8019CE40(6, 0) && field_0x138 == 3) {
                    gAudioMgr_8053AF80->playSystemSound_80458880(0x5F, -1);
                }
            }
            mScreen->search(lbl_80491210[field_0x138])->setAlpha(0);
            mScreen->search(lbl_80491230[field_0x138])->setAlpha(0);
            mScreen->search(lbl_80491250[field_0x138])->setAlpha(0);
        } else {
            if (field_0x134 == 20) {
                mScreen->search(lbl_80491210[field_0x138])->setAlpha(field_0x13b);
                mScreen->search(lbl_80491230[field_0x138])->setAlpha(field_0x13c);
                mScreen->search(lbl_80491250[field_0x138])->setAlpha(field_0x13d);
            }
            if (field_0x134 > 80) {
                if (field_0x124 < field_0xd8[field_0x138]->getFrameMax() * 2 - 1) {
                    field_0x124++;
                    for (s32 i = 0; i < 4; i++) {
                        if (i == field_0x138) {
                            field_0xd8[i]->setFrame(field_0x124 % field_0xd8[i]->getFrameMax());
                        } else {
                            field_0xd8[i]->setFrame(0.0f);
                        }
                    }
                }
                u8 row = field_0x138;
                s32 length = field_0xd8[row]->getFrameMax() * 2;
                if (field_0x134 == length + lbl_8050DB0C.field_0x4c[(0x2EA - 0x4C) / 2] + 80) {
                    getGameView_802D6A9C()->field_0x131f7 |= (u8)(1 << row);
                    field_0xfa = 12;
                    field_0x8->field_0x26 = 0;
                } else if (field_0x134 == length + 80) {
                    field_0xb0[field_0x138]->clearStatus(1);
                    field_0xb0[field_0x138]->clearStatus(2);
                    field_0xb0[field_0x138]->clearStatus(4);
                }
            }
        }
        break;
    case 10: {
        field_0xfc++;
        s32 bounce;
        if (field_0xfc < 5) {
            bounce = field_0xfc;
        } else if (field_0xfc < 10) {
            bounce = 10 - field_0xfc;
        } else {
            bounce = 0;
        }
        f32 offset = 5.0f * (bounce * bounce) / 25.0f;
        mScreen->search('Pcul01')->move(field_0x114, offset + (field_0x118 + field_0x108[field_0xf8]));
        for (s32 i = 0; i < 3; i++) {
            if (i == field_0xf8) {
                field_0x48[i]->moveFromCentre_80402E08(0.0f, offset);
                field_0x54[i]->moveFromCentre_80402E08(0.0f, offset);
            } else {
                field_0x48[i]->moveFromCentre_80402E08(0.0f, 0.0f);
                field_0x54[i]->moveFromCentre_80402E08(0.0f, 0.0f);
            }
        }
        if (field_0xfc >= 15) {
            if (field_0xf8 == 0) {
                field_0xfa = 11;
                field_0x8->field_0x26 = 0;
            } else {
                field_0xfa = 7;
                lbl_8053AEC0->fn_80431900(0x10A, 0, &field_0x136);
            }
            field_0xfc = 0;
            field_0xc[0]->field_0x22 = 0;
            field_0xc[1]->field_0x22 = 0;
            field_0xc[2]->field_0x22 = 0;
            field_0xc[3]->field_0x22 = 0;
            field_0xc[4]->field_0x22 = 0;
            field_0xc[5]->field_0x22 = 0;
            field_0xc[6]->field_0x22 = 0;
            field_0xc[7]->field_0x22 = 0;
            field_0xc[8]->field_0x22 = 0;
            field_0xc[9]->field_0x22 = 0;
            field_0xc[10]->field_0x22 = 0;
            field_0xc[11]->field_0x22 = 0;
            field_0xc[12]->field_0x22 = 0;
            field_0xc[13]->field_0x22 = 0;
            field_0xc[14]->field_0x22 = 0;
        }
        break;
    }
    case 11: {
        u8 arrived = field_0xc[0]->animateMoveY_80402940(5, 2, 0.0f, lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2]);
        for (s32 i = 1; i < 15; i++) {
            field_0xc[i]->animateMoveY_80402940(5, 2, 0.0f, lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2]);
        }
        if (arrived) {
            field_0xc[0]->field_0x22 = 0;
            field_0xc[1]->field_0x22 = 0;
            field_0xc[2]->field_0x22 = 0;
            field_0xc[3]->field_0x22 = 0;
            field_0xc[4]->field_0x22 = 0;
            field_0xc[5]->field_0x22 = 0;
            field_0xc[6]->field_0x22 = 0;
            field_0xc[7]->field_0x22 = 0;
            field_0xc[8]->field_0x22 = 0;
            field_0xc[9]->field_0x22 = 0;
            field_0xc[10]->field_0x22 = 0;
            field_0xc[11]->field_0x22 = 0;
            field_0xc[12]->field_0x22 = 0;
            field_0xc[13]->field_0x22 = 0;
            field_0xc[14]->field_0x22 = 0;
            field_0xfa = 12;
        }
        break;
    }
    case 12: {
        u8 arrived;
        if (field_0x137 == 0) {
            field_0x8->animateAlpha_80402628(10, field_0x8->getAlpha(), 0);
            arrived = field_0xc[0]->animateMoveY_80402940(10, 0, lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2], -480.0f);
            for (s32 i = 1; i < 15; i++) {
                field_0xc[i]->animateMoveY_80402940(10, 0, lbl_8050DB0C.field_0x4c[(0x90 - 0x4C) / 2], -480.0f);
            }
        } else {
            field_0x8->animateAlpha_80402628(lbl_8050DB0C.field_0x4c[(0x94 - 0x4C) / 2], field_0x8->getAlpha(), 0);
            arrived = field_0xc[0]->animateMoveY_80402940(lbl_8050DB0C.field_0x4c[(0x94 - 0x4C) / 2], 0, 0.0f, -480.0f);
            for (s32 i = 1; i < 15; i++) {
                field_0xc[i]->animateMoveY_80402940(lbl_8050DB0C.field_0x4c[(0x94 - 0x4C) / 2], 0, 0.0f, -480.0f);
            }
        }
        if (arrived) {
            fn_8044C7F0();
            fn_8044C968();
            for (s32 i = 0; i < 15; i++) {
                field_0xc[i]->moveFromCentre_80402E08(0.0f, -480.0f);
                field_0xc[i]->field_0x22 = 0;
            }
            field_0x184 = 7;
            field_0x140 = 0;
            if (field_0x137 == 0) {
                gAudioMgr_8053AF80->playSystemSound_80458880(2, -1);
                gAudioMgr_8053AF80->resumeSe_80459274();
            }
            field_0x137 = 0;
        }
        break;
    }
    case 13: {
        u8 arrived = field_0xc[0]->animateMoveY_80402940(10, 0, 0.0f, 480.0f);
        for (s32 i = 1; i < 15; i++) {
            field_0xc[i]->animateMoveY_80402940(10, 0, 0.0f, 480.0f);
        }
        if (arrived) {
            field_0xfa = 7;
            lbl_8053AEC0->fn_80431900(0x10A, 0, &field_0x136);
        }
        break;
    }
    case 7:
        if (lbl_8053AEC0->fn_804317AC()) {
            field_0xfa = 8;
        }
        break;
    case 8:
        if (lbl_8053AD30->fn_80309A9C(2, -1)) {
            if (field_0x136 == 0) {
                field_0x136 = 1;
                gAudioMgr_8053AF80->playSystemSound_80458880(0, -1);
            }
        } else if (lbl_8053AD30->fn_80309A9C(1, -1)) {
            if (field_0x136 == 1) {
                field_0x136 = 0;
                gAudioMgr_8053AF80->playSystemSound_80458880(0, -1);
            }
        } else if (lbl_8053AD30->fn_80309C4C(0x1100, -1)) {
            field_0xfa = 9;
            if (field_0x136 == 1) {
                gAudioMgr_8053AF80->playSystemSound_80458880(0xB, -1);
            }
        } else if (lbl_8053AD30->fn_80309C4C(0x200, -1)) {
            field_0x136 = 1;
            field_0xfa = 9;
            if (field_0x136 == 1) {
                gAudioMgr_8053AF80->playSystemSound_80458880(0xB, -1);
            }
        }
        lbl_8053AEC0->fn_80431174(field_0x136);
        break;
    case 9: {
        u8 arrived;
        if (field_0x136 == 0) {
            arrived = field_0xc[0]->animateMoveY_80402940(10, 0, 0.0f, 480.0f);
            for (s32 i = 1; i < 15; i++) {
                field_0xc[i]->animateMoveY_80402940(10, 0, 0.0f, 480.0f);
            }
        } else {
            arrived = 1;
        }
        if (arrived && lbl_8053AEC0->fn_80431740()) {
            if (field_0x136 == 0) {
                if (field_0xf8 == 1) {
                    gAudioMgr_8053AF80->playSystemSound_80458880(0xC, -1);
                    gAudioMgr_8053AF80->stopBgm_80458F9C(0);
                    gAudioMgr_8053AF80->resumeSe_80459274();
                    s32 mode;
                    if (gGameRoot_8053AAF8->field_0x7f != 0 &&
                        (((mode = lbl_80529DEC.mStage_0x118) == 0 && lbl_80529DEC.mLevel_0x11c == 2) ||
                         (mode == 1 && lbl_80529DEC.mLevel_0x11c == 2) || (mode == 2 && lbl_80529DEC.mLevel_0x11c == 2) ||
                         (mode == 3 && lbl_80529DEC.mLevel_0x11c == 2) || (mode == 4 && lbl_80529DEC.mLevel_0x11c == 2) ||
                         (mode == 5 && lbl_80529DEC.mLevel_0x11c == 2) || (mode == 6 && lbl_80529DEC.mLevel_0x11c == 2) ||
                         (mode == 7 && lbl_80529DEC.mLevel_0x11c == 1))) {
                        fn_8044C7F0();
                        field_0x184 = 7;
                        field_0x137 = 0;
                        field_0x140 = 0;
                        gGameRoot_8053AAF8->fn_8013665C(10, 2);
                    } else {
                        field_0x184 = 6;
                        if (gGameRoot_8053AAF8->field_0x7f != 0) {
                            if (lbl_80529DEC.mStage_0x118 == 10 && lbl_80529DEC.mLevel_0x11c == 2) {
                                lbl_80529DEC.mStage_0x118 = lbl_80529DEC.field_0x120;
                                lbl_80529DEC.mLevel_0x11c = lbl_80529DEC.field_0x124;
                            }
                            lbl_80529DEC.field_0x237 = 7;
                        }
                    }
                } else {
                    field_0x184 = 2;
                    gAudioMgr_8053AF80->playSystemSound_80458880(0xC, -1);
                    gAudioMgr_8053AF80->stopBgm_80458F9C(0);
                    gAudioMgr_8053AF80->resumeSe_80459274();
                }
            } else {
                field_0xfc = 0;
                field_0xfa = 5;
                field_0xf8 = 0;
                for (s32 i = 0; i < 3; i++) {
                    if (i == field_0xf8) {
                        static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[0], field_0x15c[0]);
                        static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[0], field_0x14c[0]);
                        setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[0]);
                        mScreen->search(lbl_80490FE0[i])->setAlpha(255);
                    } else {
                        static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[1], field_0x15c[1]);
                        static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[1], field_0x14c[1]);
                        setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[1]);
                        mScreen->search(lbl_80490FE0[i])->setAlpha(200);
                    }
                }
            }
            lbl_8053AEC0->fn_804310BC();
        }
        break;
    }
    }

    if (fn_80237060(0) == 2) {
        field_0x130++;
        if (field_0x130 >= 100) {
            field_0x130 = 0;
        }
        f32 blink;
        if (field_0x130 < 50) {
            blink = field_0x130 / 50.0f;
        } else {
            blink = (100.0f - field_0x130) / 50.0f;
        }
        mScreen->search('Pswbli')->setAlpha(30.0f + 110.0f * blink);
    }

    if (field_0xfa != 2 && field_0xfa != 3) {
        field_0x132++;
        if (field_0x132 >= 60) {
            field_0x132 = 0;
        }
        f32 blink;
        if (field_0x132 < 30) {
            blink = (field_0x132 * field_0x132) / 900.0f;
        } else {
            blink = 1.0f - ((field_0x132 - 30.0f) * (field_0x132 - 30.0f)) / 900.0f;
        }
        mScreen->search('Pcul01')->setAlpha(156.0f * blink);
    }

    field_0x128++;
    if (field_0x128 >= field_0xec->getFrameMax()) {
        field_0x128 = 0;
    }
    field_0xec->setFrame(field_0x128);
    mScreen->animation();
    if (field_0x13e == 1) {
        field_0x13e = 0;
    }

    for (s32 i = 0; i < 3; i++) {
        if (field_0xa4[i] != NULL) {
            f32 h = mScreen->search(lbl_804911D8[field_0x138])->getHeight();
            f32 w = mScreen->search(lbl_804911D8[field_0x138])->getWidth();
            JGeometry::TVec3f pos;
            fn_80178EB8(field_0xa4[i], fn_80453874(&pos,
                            w / 2.0f + (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[field_0x138])->getBounds()->i.x),
                            h / 2.0f + (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[field_0x138])->getBounds()->i.y),
                            0.0f));
        }
        if (field_0xc0[i] != NULL) {
            f32 h = mScreen->search(lbl_80491230[field_0x138])->getHeight();
            f32 w = mScreen->search(lbl_80491230[field_0x138])->getWidth();
            JGeometry::TVec3f pos;
            fn_80178EB8(field_0xc0[i], fn_80453874(&pos,
                            w / 2.0f + (mScreen->search(lbl_80491230[field_0x138])->getBounds()->i.x +
                                        (mScreen->search('Ndataj01')->getBounds()->i.x + mScreen->search(lbl_80491210[field_0x138])->getBounds()->i.x)),
                            h / 2.0f + (mScreen->search(lbl_80491230[field_0x138])->getBounds()->i.y +
                                        (mScreen->search('Ndataj01')->getBounds()->i.y + mScreen->search(lbl_80491210[field_0x138])->getBounds()->i.y)),
                            0.0f));
        }
    }

    for (i = 0; i < 7; i++) {
        if (field_0x88[i] != NULL) {
            f32 h = mScreen->search(lbl_804911D8[i])->getHeight();
            f32 w = mScreen->search(lbl_804911D8[i])->getWidth();
            JGeometry::TVec3f pos;
            fn_80178EB8(field_0x88[i], fn_80453874(&pos,
                            w / 2.0f + (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[i])->getBounds()->i.x),
                            h / 2.0f + (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[i])->getBounds()->i.y),
                            0.0f));
            field_0x88[i]->setGlobalAlpha(mScreen->search(lbl_80491168[i])->getAlpha());
        }
        if (field_0x6c[i] != NULL) {
            f32 h = mScreen->search(lbl_804911D8[i])->getHeight();
            f32 w = mScreen->search(lbl_804911D8[i])->getWidth();
            JGeometry::TVec3f pos;
            fn_80178EB8(field_0x6c[i], fn_80453874(&pos,
                            w / 2.0f + (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[i])->getBounds()->i.x),
                            h / 2.0f + (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[i])->getBounds()->i.y),
                            0.0f));
            field_0x6c[i]->setGlobalAlpha(mScreen->search(lbl_80491168[i])->getAlpha());
        }
    }

    for (s32 i = 0; i < 4; i++) {
        if (field_0xb0[i] != NULL) {
            f32 h = mScreen->search(lbl_80491230[i])->getHeight();
            f32 w = mScreen->search(lbl_80491230[i])->getWidth();
            JGeometry::TVec3f pos;
            fn_80178EB8(field_0xb0[i], fn_80453874(&pos,
                            w / 2.0f + (mScreen->search(lbl_80491230[i])->getBounds()->i.x +
                                        (mScreen->search('Ndataj01')->getBounds()->i.x + mScreen->search(lbl_80491210[i])->getBounds()->i.x)),
                            h / 2.0f + (mScreen->search(lbl_80491230[i])->getBounds()->i.y +
                                        (mScreen->search('Ndataj01')->getBounds()->i.y + mScreen->search(lbl_80491210[i])->getBounds()->i.y)),
                            0.0f));
            field_0xb0[i]->setGlobalAlpha(mScreen->search(lbl_80491230[i])->getAlpha());
        }
    }

    for (s32 i = 0; i < 3; i++) {
        if (field_0xa4[i] != NULL && fn_80453848(field_0xa4[i])) {
            JPAEmitterManager* manager = getEffectSystem_8013C824()->getEmitterManager();
            manager->forceDeleteEmitter(field_0xa4[i]);
            field_0xa4[i] = NULL;
        }
        if (field_0xc0[i] != NULL && fn_80453848(field_0xc0[i])) {
            JPAEmitterManager* manager = getEffectSystem_8013C824()->getEmitterManager();
            manager->forceDeleteEmitter(field_0xc0[i]);
            field_0xc0[i] = NULL;
        }
    }
    return 0;
}

s32 fn_8044F664() {
    if (lbl_8053AF40 != NULL) {
        return lbl_8053AF40->field_0x184;
    }
    return 9;
}

// Hides the six digit panes of both rows, then shows the digits of value without leading zeros
// (inlined twice by fn_8044D894).
inline void CollectScreen_804B1D58::setDigits(s32 value) {
    s32 div = 10000;
    bool leading = true;
    for (s32 i = 0; i < 6; i++) {
        mScreen->search(lbl_80491070[i])->hide();
        mScreen->search(lbl_804910A0[i])->hide();
    }
    for (s32 i = 0; i < 5; i++) {
        s32 digit = value / div;
        value %= div;
        div /= 10;
        if (!leading || digit != 0 || i >= 4) {
            if (leading) {
                leading = false;
            }
            const ResTIMG* image = static_cast<const ResTIMG*>(getMain2DResource_804030C4('TIMG', lbl_804B1D30[digit]));
            static_cast<J2DPicture*>(mScreen->search(lbl_80491070[i]))->changeTexture(image, 0);
            static_cast<J2DPicture*>(mScreen->search(lbl_804910A0[i]))->changeTexture(image, 0);
            mScreen->search(lbl_80491070[i])->show();
            mScreen->search(lbl_804910A0[i])->show();
        }
    }
}

inline s32 CollectScreen_804B1D58::getMissingScore() {
    s32 value = 2000 - field_0x11c;
    if (value < 0) {
        value = 0;
    }
    return value;
}

// Refreshes the screen: recolours the three tabs, shows the rupee count, the players' rows and
// emitters, the second list's rows, and the total (field_0x11c) or the digits of what is left.
// FIXME: 99.70 %, missing/extra; behaviour clean.
void CollectScreen_804B1D58::fn_8044D894() {
    for (s32 i = 0; i < 3; i++) {
        if (i == field_0xf8) {
            static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[0], field_0x15c[0]);
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[0], field_0x14c[0]);
            setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[0]);
            mScreen->search(lbl_80490FE0[i])->setAlpha(255);
        } else {
            static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(field_0x154[1], field_0x15c[1]);
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(field_0x144[1], field_0x14c[1]);
            setWindowContentsColor_80453884(static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i])), field_0x164[1]);
            mScreen->search(lbl_80490FE0[i])->setAlpha(200);
        }
    }

    s32 count = 0;
    for (s32 i = 0; i < 8; i++) {
        bool set = getGameView_802D6A9C()->field_0x131f8 & (u8)(1 << i);
        if (set) {
            count++;
        }
    }

    if (lbl_8050EC80.getCurrentFile().field_0x67 & 1) {
        field_0xc[8]->mPane->show();
        field_0xc[9]->mPane->show();
        s32 rupees = lbl_80529DEC.getField_0x24f();
        s32 tens = rupees / 10;
        rupees %= 10;
        const ResTIMG* image = static_cast<const ResTIMG*>(getMain2DResource_804030C4('TIMG', lbl_804B1D30[tens]));
        static_cast<J2DPicture*>(mScreen->search('Pfsk01'))->changeTexture(image, 0);
        static_cast<J2DPicture*>(mScreen->search('Pfs01'))->changeTexture(image, 0);
        image = static_cast<const ResTIMG*>(getMain2DResource_804030C4('TIMG', lbl_804B1D30[rupees]));
        static_cast<J2DPicture*>(mScreen->search('Pfsk02'))->changeTexture(image, 0);
        static_cast<J2DPicture*>(mScreen->search('Pfs02'))->changeTexture(image, 0);
    } else {
        field_0xc[8]->mPane->hide();
        field_0xc[9]->mPane->hide();
    }

    fn_8044C7F0();

    s32 row = -1;
    if (lbl_80529DEC.mStage_0x118 < 7 && lbl_80529DEC.mLevel_0x11c == 3) {
        row = lbl_80529DEC.mStage_0x118;
    } else {
        s16 stage = lbl_8050DB0C.field_0x4c[(0x2EC - 0x4C) / 2];
        if (stage > 0 && stage <= 7) {
            row = stage - 1;
        }
    }
    if (row >= 0) {
        if (field_0xa4[0] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search(lbl_804911D8[row])->getWidth() / 2.0f +
                    (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[row])->getBounds()->i.x),
                mScreen->search(lbl_804911D8[row])->getHeight() / 2.0f +
                    (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[row])->getBounds()->i.y),
                0.0f);
            field_0xa4[0] = spawnEmitter_8013CC50(0, &pos, lbl_804913D0[row], 0, 0, NULL, NULL, true, 1.0f);
            field_0xa4[0]->setStatus(0x40);
            field_0xa4[0]->setStatus(1);
            field_0xa4[0]->setStatus(2);
            field_0xa4[0]->setStatus(4);
        }
        if (field_0xa4[1] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search(lbl_804911D8[row])->getWidth() / 2.0f +
                    (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[row])->getBounds()->i.x),
                mScreen->search(lbl_804911D8[row])->getHeight() / 2.0f +
                    (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[row])->getBounds()->i.y),
                0.0f);
            field_0xa4[1] = spawnEmitter_8013CC50(0, &pos, lbl_804913E0[row], 0, 0, NULL, NULL, true, 1.0f);
            field_0xa4[1]->setStatus(0x40);
            field_0xa4[1]->setStatus(1);
            field_0xa4[1]->setStatus(2);
            field_0xa4[1]->setStatus(4);
        }
        if (field_0xa4[2] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search(lbl_804911D8[row])->getWidth() / 2.0f +
                    (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[row])->getBounds()->i.x),
                mScreen->search(lbl_804911D8[row])->getHeight() / 2.0f +
                    (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[row])->getBounds()->i.y),
                0.0f);
            field_0xa4[2] = spawnEmitter_8013CC50(0, &pos, lbl_804913F0[row], 0, 0, NULL, NULL, true, 1.0f);
            field_0xa4[2]->setStatus(0x40);
            field_0xa4[2]->setStatus(1);
            field_0xa4[2]->setStatus(2);
            field_0xa4[2]->setStatus(4);
        }
    }

    row = -1;
    s32 mode = lbl_80529DEC.mStage_0x118;
    if (mode == 3 && lbl_80529DEC.mLevel_0x11c == 0) {
        row = 0;
    } else if (mode == 4 && lbl_80529DEC.mLevel_0x11c == 1) {
        row = 1;
    } else if (mode == 5 && lbl_80529DEC.mLevel_0x11c == 0) {
        row = 2;
    } else if (mode == 6 && lbl_80529DEC.mLevel_0x11c == 0) {
        row = 3;
    } else if (lbl_8050DB0C.field_0x4c[(0x2EC - 0x4C) / 2] >= 8) {
        row = lbl_8050DB0C.field_0x4c[(0x2EC - 0x4C) / 2] - 8;
    }
    if (row >= 0) {
        if (field_0xc0[0] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search(lbl_80491230[row])->getWidth() / 2.0f +
                    (mScreen->search(lbl_80491230[row])->getBounds()->i.x +
                     (mScreen->search('Ndataj01')->getBounds()->i.x + mScreen->search(lbl_80491210[row])->getBounds()->i.x)),
                mScreen->search(lbl_80491230[row])->getHeight() / 2.0f +
                    (mScreen->search(lbl_80491230[row])->getBounds()->i.y +
                     (mScreen->search('Ndataj01')->getBounds()->i.y + mScreen->search(lbl_80491210[row])->getBounds()->i.y)),
                0.0f);
            field_0xc0[0] = spawnEmitter_8013CC50(0, &pos, lbl_80543DE0[row], 0, 0, NULL, NULL, true, 1.0f);
            field_0xc0[0]->setStatus(0x40);
            field_0xc0[0]->setStatus(1);
            field_0xc0[0]->setStatus(2);
            field_0xc0[0]->setStatus(4);
        }
        if (field_0xc0[1] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search(lbl_80491230[row])->getWidth() / 2.0f +
                    (mScreen->search(lbl_80491230[row])->getBounds()->i.x +
                     (mScreen->search('Ndataj01')->getBounds()->i.x + mScreen->search(lbl_80491210[row])->getBounds()->i.x)),
                mScreen->search(lbl_80491230[row])->getHeight() / 2.0f +
                    (mScreen->search(lbl_80491230[row])->getBounds()->i.y +
                     (mScreen->search('Ndataj01')->getBounds()->i.y + mScreen->search(lbl_80491210[row])->getBounds()->i.y)),
                0.0f);
            field_0xc0[1] = spawnEmitter_8013CC50(0, &pos, lbl_80543DE8[row], 0, 0, NULL, NULL, true, 1.0f);
            field_0xc0[1]->setStatus(0x40);
            field_0xc0[1]->setStatus(1);
            field_0xc0[1]->setStatus(2);
            field_0xc0[1]->setStatus(4);
        }
        if (field_0xc0[2] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search(lbl_80491230[row])->getWidth() / 2.0f +
                    (mScreen->search(lbl_80491230[row])->getBounds()->i.x +
                     (mScreen->search('Ndataj01')->getBounds()->i.x + mScreen->search(lbl_80491210[row])->getBounds()->i.x)),
                mScreen->search(lbl_80491230[row])->getHeight() / 2.0f +
                    (mScreen->search(lbl_80491230[row])->getBounds()->i.y +
                     (mScreen->search('Ndataj01')->getBounds()->i.y + mScreen->search(lbl_80491210[row])->getBounds()->i.y)),
                0.0f);
            field_0xc0[2] = spawnEmitter_8013CC50(0, &pos, lbl_80543DF0[row], 0, 0, NULL, NULL, true, 1.0f);
            field_0xc0[2]->setStatus(0x40);
            field_0xc0[2]->setStatus(1);
            field_0xc0[2]->setStatus(2);
            field_0xc0[2]->setStatus(4);
        }
    }

    for (s32 i = 0; i < 7; i++) {
        if (i < count) {
            mScreen->search(lbl_80491130[i])->hide();
            mScreen->search(lbl_804911D8[i])->hide();
            if (field_0x6c[i] == NULL) {
                JGeometry::TVec3f pos(
                    mScreen->search(lbl_804911D8[i])->getWidth() / 2.0f +
                        (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[i])->getBounds()->i.x),
                    mScreen->search(lbl_804911D8[i])->getHeight() / 2.0f +
                        (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[i])->getBounds()->i.y),
                    0.0f);
                field_0x6c[i] = spawnEmitter_8013CC50(0, &pos, lbl_804913B0[i], 0, 0, NULL, NULL, true, 1.0f);
            }
            if (field_0x88[i] == NULL) {
                JGeometry::TVec3f pos(
                    mScreen->search(lbl_804911D8[i])->getWidth() / 2.0f +
                        (mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[i])->getBounds()->i.x),
                    mScreen->search(lbl_804911D8[i])->getHeight() / 2.0f +
                        (mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[i])->getBounds()->i.y),
                    0.0f);
                field_0x88[i] = spawnEmitter_8013CC50(0, &pos, lbl_804913C0[i], 0, 0, NULL, NULL, true, 1.0f);
            }
        } else {
            mScreen->search(lbl_80491130[i])->show();
            mScreen->search(lbl_804911D8[i])->show();
        }
    }

    for (s32 i = 0; i < 4; i++) {
        bool set = getGameView_802D6A9C()->field_0x131f7 & (u8)(1 << i);
        if (set) {
            mScreen->search(lbl_80491210[i])->show();
            if (field_0xb0[i] == NULL) {
                JGeometry::TVec3f pos(
                    mScreen->search(lbl_80491230[i])->getWidth() / 2.0f +
                        (mScreen->search(lbl_80491230[i])->getBounds()->i.x +
                         (mScreen->search('Ndataj01')->getBounds()->i.x + mScreen->search(lbl_80491210[i])->getBounds()->i.x)),
                    mScreen->search(lbl_80491230[i])->getHeight() / 2.0f +
                        (mScreen->search(lbl_80491230[i])->getBounds()->i.y +
                         (mScreen->search('Ndataj01')->getBounds()->i.y + mScreen->search(lbl_80491210[i])->getBounds()->i.y)),
                    0.0f);
                field_0xb0[i] = spawnEmitter_8013CC50(0, &pos, lbl_80543DD8[i], 0, 0, NULL, NULL, true, 1.0f);
            }
        } else {
            mScreen->search(lbl_80491210[i])->hide();
        }
    }

    field_0x11c = 0;
    for (s32 i = 0; i < gGameRoot_8053AAF8->getPlayerCount_80138A30(); i++) {
        field_0x11c += fn_80236100(i);
    }
    if (fn_80237060(0) == 2) {
        setDigits(0);
        field_0xc[6]->mPane->show();
        field_0xc[10]->mPane->hide();
        field_0x12c = mAnm_0xf4->getFrameMax();
        mAnm_0xf4->setFrame(field_0x12c);
        field_0x13e = 1;
        mAnm_0xd0->setFrame(1.0f);
        mScreen->search('Pswbli')->setAlpha(30);
    } else {
        setDigits(getMissingScore());
        field_0xc[6]->mPane->hide();
        if (fn_802DE814()) {
            field_0xc[10]->mPane->hide();
            field_0x12c = 0;
        } else {
            field_0xc[10]->mPane->show();
            field_0x12c = (f32)field_0x11c * mAnm_0xf4->getFrameMax() / 2000.0f;
        }
        mAnm_0xf4->setFrame(field_0x12c);
        field_0x13e = 1;
        mAnm_0xd0->setFrame(0.0f);
        mScreen->search('Pswbli')->setAlpha(0);
    }

    field_0x124 = 0;
    for (s32 i = 0; i < 4; i++) {
        field_0xd8[i]->setFrame(field_0x124);
    }
    mScreen->search('Pcul01')->show();
}

// Selects row `arg` (0-3) of the second list; like fn_8044CB08, with one emitter (field_0xb0).
void CollectScreen_804B1D58::fn_8044D298(int arg) {
    if (arg >= 0 && arg <= 3) {
        gGameRoot_8053AAF8->fn_80134D20(false);
        field_0x140 = 1;
        field_0x137 = 1;
        field_0x134 = 0;
        field_0x138 = arg;
        for (s32 i = 0; i < 3; i++) {
            static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(
                JUtility::TColor(0, 0, 0, field_0x154[0].a),
                JUtility::TColor(100, 100, 100, field_0x15c[0].a));
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(
                JUtility::TColor(80, 80, 80, field_0x144[0].a),
                JUtility::TColor(80, 80, 80, field_0x14c[0].a));
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setContentsColor(
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0x0.a),
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0x4.a),
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0x8.a),
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0xc.a));
            mScreen->search(lbl_80490FE0[i])->setAlpha(200);
        }
        mScreen->search(lbl_80491210[field_0x138])->show();
        mScreen->search(lbl_80491210[field_0x138])->setAlpha(0);
        mScreen->search(lbl_80491230[field_0x138])->setAlpha(0);
        mScreen->search(lbl_80491250[field_0x138])->setAlpha(0);
        if (field_0xb0[field_0x138] == NULL) {
            J2DPane* box = mScreen->search(lbl_80491230[field_0x138]);
            f32 h = box->mBounds.f.y - box->mBounds.i.y;
            f32 y = h / 2.0f + (mScreen->search('Ndataj01')->getBounds()->i.y
                + mScreen->search(lbl_80491210[field_0x138])->getBounds()->i.y
                + mScreen->search(lbl_80491230[field_0x138])->getBounds()->i.y);
            box = mScreen->search(lbl_80491230[field_0x138]);
            f32 w = box->mBounds.f.x - box->mBounds.i.x;
            f32 x = w / 2.0f + (mScreen->search('Ndataj01')->getBounds()->i.x
                + mScreen->search(lbl_80491210[field_0x138])->getBounds()->i.x
                + mScreen->search(lbl_80491230[field_0x138])->getBounds()->i.x);
            JGeometry::TVec3f pos(x, y, 0.0f);
            field_0xb0[field_0x138] = spawnEmitter_8013CC50(0, &pos, lbl_80543DD8[field_0x138], 0, 0, NULL, NULL, true, 1.0f);
        }
        field_0xb0[field_0x138]->setStatus(1);
        field_0xb0[field_0x138]->setStatus(2);
        field_0xb0[field_0x138]->setStatus(4);
        mScreen->search('Pcul01')->hide();
    }
}

u8 CollectScreen_804B1D58::fn_8044D290() {
    return field_0x140;
}

// Selects row `arg` (0-6): recolours the cursor panes, hides the row's panes and starts its two
// emitters (stopped at once: the status bits 1, 2 and 4).
void CollectScreen_804B1D58::fn_8044CB08(int arg) {
    if (arg >= 0 && arg <= 6) {
        gGameRoot_8053AAF8->fn_80134D20(false);
        field_0x140 = 1;
        field_0x137 = 2;
        field_0x134 = 0;
        field_0x138 = arg;
        for (s32 i = 0; i < 3; i++) {
            static_cast<J2DPicture*>(mScreen->search(lbl_80490FC8[i]))->setBlackWhite(
                JUtility::TColor(0, 0, 0, field_0x154[0].a),
                JUtility::TColor(100, 100, 100, field_0x15c[0].a));
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setBlackWhite(
                JUtility::TColor(80, 80, 80, field_0x144[0].a),
                JUtility::TColor(80, 80, 80, field_0x14c[0].a));
            static_cast<J2DWindow*>(mScreen->search(lbl_80490FE0[i]))->setContentsColor(
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0x0.a),
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0x4.a),
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0x8.a),
                JUtility::TColor(150, 150, 150, field_0x164[0].field_0xc.a));
            mScreen->search(lbl_80490FE0[i])->setAlpha(200);
        }
        mScreen->search(lbl_80491130[field_0x138])->hide();
        mScreen->search(lbl_804911D8[field_0x138])->hide();
        mScreen->search(lbl_80491168[field_0x138])->setAlpha(0);
        mScreen->search(lbl_804911A0[field_0x138])->setAlpha(0);
        if (field_0x6c[field_0x138] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[field_0x138])->getBounds()->i.x + mScreen->search(lbl_804911D8[field_0x138])->getWidth() / 2.0f,
                mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[field_0x138])->getBounds()->i.y + mScreen->search(lbl_804911D8[field_0x138])->getHeight() / 2.0f,
                0.0f);
            field_0x6c[field_0x138] = spawnEmitter_8013CC50(0, &pos, lbl_804913B0[field_0x138], 0, 0, NULL, NULL, true, 1.0f);
        }
        if (field_0x88[field_0x138] == NULL) {
            JGeometry::TVec3f pos(
                mScreen->search('Ndata06')->getBounds()->i.x + mScreen->search(lbl_804911D8[field_0x138])->getBounds()->i.x + mScreen->search(lbl_804911D8[field_0x138])->getWidth() / 2.0f,
                mScreen->search('Ndata06')->getBounds()->i.y + mScreen->search(lbl_804911D8[field_0x138])->getBounds()->i.y + mScreen->search(lbl_804911D8[field_0x138])->getHeight() / 2.0f,
                0.0f);
            field_0x88[field_0x138] = spawnEmitter_8013CC50(0, &pos, lbl_804913C0[field_0x138], 0, 0, NULL, NULL, true, 1.0f);
        }
        field_0x6c[field_0x138]->setStatus(1);
        field_0x6c[field_0x138]->setStatus(2);
        field_0x6c[field_0x138]->setStatus(4);
        field_0x88[field_0x138]->setStatus(1);
        field_0x88[field_0x138]->setStatus(2);
        field_0x88[field_0x138]->setStatus(4);
        mScreen->search('Pcul01')->hide();
    }
}

u8 CollectScreen_804B1D58::fn_8044CB00() {
    return field_0x140;
}

void CollectScreen_804B1D58::fn_8044C968() {
    for (s32 i = 0; i < 3; i++) {
        field_0x48[i]->moveFromCentre_80402E08(300.0f, 0.0f);
        field_0x60[i]->moveFromCentre_80402E08(300.0f, 0.0f);
        field_0x48[i]->field_0x20 = 0;
        field_0x60[i]->field_0x20 = 0;
        field_0x48[i]->mPane->setAlpha(0);
        field_0x48[i]->field_0x26 = 0;
        field_0x54[i]->mPane->setAlpha(0);
        field_0x54[i]->field_0x26 = 0;
        field_0x60[i]->mPane->setAlpha(0);
        field_0x60[i]->field_0x26 = 0;
    }
    mScreen->search('Pcul01')->move(300.0f + field_0x114, field_0x118 + field_0x108[field_0xf8]);
    mScreen->search('Pcul01')->setAlpha(0);
    field_0x132 = 0;
    field_0xfe = 0;
    field_0xfa = 2;
}

// Stops the emitters of the three arrays and deletes the two others (the destructor inlines it).
void CollectScreen_804B1D58::fn_8044C7F0() {
    for (s32 i = 0; i < 7; i++) {
        if (field_0x6c[i] != NULL) {
            field_0x6c[i]->becomeInvalidEmitter();
            field_0x6c[i] = NULL;
        }
        if (field_0x88[i] != NULL) {
            field_0x88[i]->becomeInvalidEmitter();
            field_0x88[i] = NULL;
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (field_0xb0[i] != NULL) {
            field_0xb0[i]->becomeInvalidEmitter();
            field_0xb0[i] = NULL;
        }
    }
    for (s32 i = 0; i < 3; i++) {
        deleteEmitter(&field_0xa4[i]);
        deleteEmitter(&field_0xc0[i]);
    }
}
