// FIXME(shotgun): 99.6 %, operands -- __sinit_shadow_circle_80158624_cpp (0x80159594) is compiler-generated: it constructs the JAudio
// memory pools that game/GameAudio.h instantiates; the .bss still differs (50 %).
#include "game/GameAudio.h"
#include "game/GameGlobals.h"
#include "game/GameMode.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "JSystem/JUtility/JUTVideo.h"


// One light object: the destructor-chain objects follow at +0x40 in the original .bss.
GXLightObj lbl_804BFB60[1];

ShadowCircle_804A0160::ShadowCircle_804A0160(JKRHeap* heap) : field_0x4() {
    field_0x8 = new (heap, 0) JUTTexture(
        static_cast<const ResTIMG*>(gGameRoot_8053AAF8->field_0xa4->getResource('?\?\?\?', "circle.bti")), 0);
}

ShadowCircle_804A0160::~ShadowCircle_804A0160() {
    delete field_0x8;
}

void ShadowCircle_804A0160::fn_8015945C() {
    field_0x4.set(0xFF, 0xFF, 0xFF, 0);
    field_0xc = 0xFF;
    field_0xd[0] = 0;
    field_0xd[1] = 0xFF;
}

// The mode tests are isGameMode / isGameModeSet (game/GameMode.h).
void ShadowCircle_804A0160::fn_80159330() {
    if (isGameMode(GAME_MODE_C)) {
        return;
    }
    if (!isGameModeSet() || !getGameView_802D6A9C()->isInTransition_802DCD0C()) {
        if (gGameRoot_8053AAF8->field_0x94 == 0 && gGameRoot_8053AAF8->field_0x96 == 0) {
            field_0xd[0] = 0;
        }
    }
    field_0xd[1] = 0xFF;
}

// `color` with its alpha replaced. Inferred from the stack layout of
// fn_80158F70: the modified copy lies below the GXSetTevColor argument, as an
// inlined call's by-value parameter does; a named local lies above it.
static inline JUtility::TColor colorWithAlpha(JUtility::TColor color, u8 alpha) {
    color.a = alpha;
    return color;
}

// The u16 sizes are converted with the signed (xoris 0x8000) form: an explicit
// (s32).
void ShadowCircle_804A0160::fn_80158F70() {
    if (field_0x4.toUInt32() == 0xFFFFFF00 && field_0xc >= 0xFF) {
        return;
    }
    GXRenderModeObj* renderMode = JUTVideo::sManager->getRenderMode();
    f32 fbWidth = (s32)renderMode->fbWidth;
    f32 efbHeight = (s32)renderMode->efbHeight;
    gGameRoot2_8053AB10->fn_8013B460();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetNumTevStages(1);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    if (field_0xc < 0xFF) {
        GXSetTevColor(GX_TEVREG0, colorWithAlpha(lbl_80543F28, field_0xc));
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_SET);
        GXSetColorUpdate(GX_FALSE);
        GXSetAlphaUpdate(GX_TRUE);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(0.0f, 0.0f, 0.0f);
        GXPosition3f32(fbWidth, 0.0f, 0.0f);
        GXPosition3f32(fbWidth, efbHeight, 0.0f);
        GXPosition3f32(0.0f, efbHeight, 0.0f);
    }
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    if (field_0x4.toUInt32() != 0xFFFFFF00) {
        GXSetTevColor(GX_TEVREG0, field_0x4);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        if (field_0xd[0] != 0) {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCCLR, GX_BL_DSTALPHA, GX_LO_SET);
        } else {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_DSTCLR, GX_LO_SET);
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(0.0f, 0.0f, 0.0f);
        GXPosition3f32(fbWidth, 0.0f, 0.0f);
        GXPosition3f32(fbWidth, efbHeight, 0.0f);
        GXPosition3f32(0.0f, efbHeight, 0.0f);
    }
    if (field_0xc < 0xFF) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_DSTALPHA, GX_LO_SET);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(0.0f, 0.0f, 0.0f);
        GXPosition3f32(fbWidth, 0.0f, 0.0f);
        GXPosition3f32(fbWidth, efbHeight, 0.0f);
        GXPosition3f32(0.0f, efbHeight, 0.0f);
    }
}

void ShadowCircle_804A0160::fn_80158E88() {
    GXInitLightPos(&lbl_804BFB60[0], -100000.0f, -100000.0f, 100000.0f);
    GXInitLightAttn(&lbl_804BFB60[0], 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    GXColor white = {0xFF, 0xFF, 0xFF, 0xFF};
    GXInitLightColor(&lbl_804BFB60[0], white);
    GXLoadLightObjImm(&lbl_804BFB60[0], GX_LIGHT0);
    GXInitLightPos(&lbl_804BFB60[0], 100000.0f, -100000.0f, 100000.0f);
    GXColor grey = {0x7F, 0x7F, 0x7F, 0x7F};
    GXInitLightColor(&lbl_804BFB60[0], grey);
    GXLoadLightObjImm(&lbl_804BFB60[0], GX_LIGHT1);
    GXColor amb = {0x67, 0x67, 0x67, 0x67};
    GXSetChanAmbColor(GX_COLOR0A0, amb);
    GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};
    GXSetChanMatColor(GX_COLOR0A0, mat);
}

void ShadowCircle_804A0160::drawShadow_80158B5C(s32 layer, const JGeometry::TVec3f* pos, JUtility::TColor color, f32 scale) {
    if (layer >= 8) {
        return;
    }
    if (field_0xc >= 0xFF && field_0x4.toUInt32() == 0xFFFFFF00) {
        return;
    }
    gGameRoot2_8053AB10->fn_8013B438();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    if (field_0xd[1] < 0xFF) {
        s32 alpha = (color.a * field_0xd[1]) / 255;
        GXSetTevColor(GX_TEVREG0, JUtility::TColor(color.r, color.g, color.b, alpha));
    } else {
        GXSetTevColor(GX_TEVREG0, color);
    }
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP1);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    GXSetNumTevStages(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_SET);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetColorUpdate(GX_FALSE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetCullMode(GX_CULL_NONE);
    field_0x8->load(GX_TEXMAP0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(pos->x - scale, pos->y, pos->z + scale);
    GXTexCoord2f32(-1.0f, -1.0f);
    GXPosition3f32(pos->x + scale, pos->y, pos->z + scale);
    GXTexCoord2f32(1.0f, -1.0f);
    GXPosition3f32(pos->x + scale, pos->y, pos->z - scale);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(pos->x - scale, pos->y, pos->z - scale);
    GXTexCoord2f32(-1.0f, 1.0f);
}

void ShadowCircle_804A0160::fn_80158B3C() {
    field_0x4.set(0xFF, 0xFF, 0xFF, 0);
    field_0xc = 0xFF;
}

// The 33 rim vertices of a beam fan: (0, radius, 0) turned about z in 32
// steps, its y halved, around `base`; vertex colour = the colour's alpha.
static inline void drawRing(const JGeometry::TVec3f* base, f32 radius, const JUtility::TColor& color) {
    for (int i = 0; i < 33; i++) {
        f32 angle = 2.0f * (i * 3.1415927f) / 32.0f;
        f32 s = sin(angle);
        f32 c = cos(angle);
        Mtx m;
        m[0][0] = c;
        m[0][1] = -s;
        m[1][0] = s;
        m[1][1] = c;
        m[2][2] = 1.0f;
        m[0][2] = 0.0f;
        m[0][3] = 0.0f;
        m[1][2] = 0.0f;
        m[1][3] = 0.0f;
        m[2][0] = 0.0f;
        m[2][1] = 0.0f;
        m[2][3] = 0.0f;
        JGeometry::TVec3f v(0.0f, radius, 0.0f);
        JGeometry::TVec3f p;
        PSMTXMultVec(m, &v, &p);
        p.y *= 0.5f;
        p += *base;
        GXPosition3f32(p.x, p.y, p.z);
        GXColor4u8(color.a, color.a, color.a, color.a);
    }
}

// FIXME: 96.86 %. Missing/extra: the original zeroes the loop counter (r29)
// and the first vertex's colour bytes (r0) with two `li`, ours shares one; the
// rest is register choice, the order of a few loads (the int->float constant
// and pi, base->y/z) and stack slots (the original puts both rings' outputs
// above both rotated vectors) and the order of the matrix's zero stores.
// The searchlight beam (act_searchlight, act_big_poe_2_8018A8D8): a fan from `top`
// (alpha 0) to a 32-segment ring of `radius` around `base` (the colour's
// alpha), then the disc at `base` itself. The ring's y is halved.
void ShadowCircle_804A0160::fn_80158624(const JGeometry::TVec3f* top, const JGeometry::TVec3f* base,
                                       JUtility::TColor color, f32 radius) {
    if (field_0xc >= 0xFF) {
        return;
    }
    gGameRoot2_8053AB10->fn_8013B438();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevColor(GX_TEVREG0, color);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_C0, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    GXSetNumTevStages(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_SET);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetCullMode(GX_CULL_BACK);
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 34);
    GXPosition3f32(top->x, top->y, top->z);
    GXColor4u8(0, 0, 0, 0);
    drawRing(base, radius, color);
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 34);
    GXPosition3f32(base->x, base->y, base->z);
    GXColor4u8(color.a, color.a, color.a, color.a);
    drawRing(base, radius, color);
}
