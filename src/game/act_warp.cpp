#include "game/GameAudio.h"
#include "game/act/act_warp.h"
#include "game/ActorManager.h"
#include "game/BgRewrite.h"
#include "game/Effect.h"
#include "game/Player.h"
#include "game/GameGlobals.h"
#include "game/Map.h"
#include "game/ViewLayer.h"
#include "game/GameRootSub20.h"
#include "game/act/act_unknown_bome_801688AC.h"
#include "game/VecEpsilon.h"
#include <float.h>
#include "game/VectorArg.h"

// The layer the warp's spawn parameter selects (0 stays 0, else 7 + n).
static inline s32 warpLayer(u32 param) {
    s32 layer = (param >> 24) & 7;
    return layer == 0 ? layer : layer + 7;
}

// The warp's kind: the low 7 bits of its spawn parameter.
static inline s32 warpKind(u32 param) {
    return param & 0x7F;
}

// Whether two boxes (each relative to a 3D position) overlap in top-down screen space:
// the top edge shifts by z, the bottom edge by z / 2.
static inline bool boxesOverlap(JGeometry::TBox2f box1, JGeometry::TVec3f pos1, JGeometry::TBox2f box2, JGeometry::TVec3f pos2) {
    box1.addPos(pos1.x, pos1.y);
    box1.i.y -= pos1.z;
    pos1.z *= 0.5f;
    box1.f.y -= pos1.z;
    box2.addPos(pos2.x, pos2.y);
    box2.i.y -= pos2.z;
    pos2.z *= 0.5f;
    box2.f.y -= pos2.z;
    JGeometry::TBox2f overlap(box1);
    return overlap.intersect(box2);
}

// The spawn parameter of the WARP that init() creates for the paired kinds 0x19-0x1C: this warp's
// tile position (in 8-unit cells, from the layer box origin) and layer in the bits the pair reads
// back, the kind in the low bits.
// A layer as the spawn parameter stores it: 0 for the lower layers, layer - 7 from 8 up.
static inline s32 layerCode(s32 layer) {
    return layer >= 8 ? layer - 7 : 0;
}

static inline u32 pairParam(u32 param, s32 enc, s32 dx, s32 dy, u32 kind) {
    return ((enc << 24) & 0x07000000) | (param & 0xF8000000) | (((dx / 8) << 16) & 0x00FF0000) |
           (((dy / 8) << 8) & 0x0000FF00) | (param & 0x80) | kind;
}

// 0x80228B60. Decodes the spawn parameter (mSpawnParam_0x90: kind in the low 7 bits, layer, a 6-bit cell
// offset to the destination), sets the destination (field_0x238) and the trigger box, and for the
// paired kinds 0x19-0x1C spawns the other warp and turns this one into the matching kind.
void Warp_804A6DC8::init() {
    field_0x256 = 0;
    field_0x278 = 0;
    field_0x255 = 0;
    for (s32 i = 0; i < 4; i++) {
        field_0x27c[i] = NULL;
    }
    s32 kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 0x20) {
        field_0x254 = 1;
    } else {
        field_0x254 = 0;
    }
    s32 destLayer = warpLayer(mSpawnParam_0x90);
    JGeometry::TBox2f* destBox = layerBox(destLayer);
    f32 destX = destBox->i.x;
    f32 destY = destBox->i.y;
    s32 myLayer = mLayer_0x4;
    JGeometry::TBox2f* myBox = layerBox(myLayer);
    f32 myX = myBox->i.x;
    f32 myY = myBox->i.y;
    kind = mSpawnParam_0x90 & 0x7F;
    if ((kind == 6 || kind == 4 || kind == 0x20 || kind == 0x24) && ((mSpawnParam_0x90 >> 13) & 0x1F8) == 0 &&
        ((mSpawnParam_0x90 >> 5) & 0x1F8) == 0)
    {
        field_0x238.x = destX + (mPos.x - myX);
        field_0x238.y = destY + (mPos.y - myY);
        field_0x238.z = 0.0f;
    } else {
        field_0x238.set((f32)((mSpawnParam_0x90 >> 13) & 0x1F8) + destX, (f32)((mSpawnParam_0x90 >> 5) & 0x1F8) + destY, 0.0f);
    }
    s32 enc = layerCode(mLayer_0x4);
    kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 0x19) {
        u32 param = pairParam(mSpawnParam_0x90, enc, (s32)(mPos.x - myX), (s32)(mPos.y - myY), 1);
        getActorManager_801F856C()->spawnActor_801F9484('WARP', warpLayer(mSpawnParam_0x90), &field_0x238, param, -1, -1);
        mSpawnParam_0x90 = mSpawnParam_0x90 & ~0xFF;
    } else if (kind == 0x1A) {
        u32 param = pairParam(mSpawnParam_0x90, enc, (s32)(mPos.x - myX), (s32)(mPos.y - myY), 3);
        getActorManager_801F856C()->spawnActor_801F9484('WARP', warpLayer(mSpawnParam_0x90), &field_0x238, param, -1, -1);
        mSpawnParam_0x90 = (mSpawnParam_0x90 & ~0xFF) | 2;
    } else if (kind == 0x1B) {
        u32 param = pairParam(mSpawnParam_0x90, enc, (s32)(mPos.x - myX), (s32)(mPos.y - myY), 0x18);
        getActorManager_801F856C()->spawnActor_801F9484('WARP', warpLayer(mSpawnParam_0x90), &field_0x238, param, -1, -1);
        mSpawnParam_0x90 = (mSpawnParam_0x90 & ~0xFF) | 0x17;
    } else if (kind == 0x1C) {
        u32 param = pairParam(mSpawnParam_0x90, enc, (s32)(mPos.x - myX), (s32)(mPos.y - myY), 0x17);
        getActorManager_801F856C()->spawnActor_801F9484('WARP', warpLayer(mSpawnParam_0x90), &field_0x238, param, -1, -1);
        mSpawnParam_0x90 = (mSpawnParam_0x90 & ~0xFF) | 0x18;
    }
    if (((mSpawnParam_0x90 >> 7) & 1) == 0 && warpKind(mSpawnParam_0x90) != 0x20) {
        field_0x238.x += 8.0f;
        field_0x238.y += 8.0f;
    }
    if (((mSpawnParam_0x90 >> 7) & 1) == 0 && warpKind(mSpawnParam_0x90) != 0xB && warpKind(mSpawnParam_0x90) != 0x1E &&
        warpKind(mSpawnParam_0x90) != 0x1F && warpKind(mSpawnParam_0x90) != 0x20)
    {
        mPos.x += (f32)(s32)(8.0f - (f32)((s32)mPos.x % 8));
        mPos.y += (f32)(s32)(8.0f - (f32)((s32)mPos.y % 8));
    }
    kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 6) {
        mBox.set(-0.01f, -0.01f, 0.01f, 0.01f);
    } else if (kind == 0xB) {
        mBox.set(-8.0f, -8.0f, 8.0f, 8.0f);
    } else if (kind == 0x20) {
        mBox.set(-10.0f, -10.0f, 10.0f, 10.0f);
    } else if (kind == 0) {
        mBox.set(-4.0f, -20.0f, 4.0f, 4.0f);
    } else if (kind == 1) {
        mBox.set(-4.0f, -4.0f, 4.0f, 20.0f);
    } else if (kind == 2) {
        mBox.set(-4.0f, -4.0f, 4.0f, 4.0f);
    } else if (kind == 3) {
        mBox.set(-4.0f, -20.0f, 4.0f, 4.0f);
    } else if (kind == 0xF) {
        mBox.set(-24.0f, -8.0f, 24.0f, 8.0f);
    } else if (kind == 0x13) {
        mBox.set(-256.0f, -8.0f, 256.0f, 8.0f);
    } else if (kind == 0x16) {
        mBox.set(-24.0f, -8.0f, 24.0f, 8.0f);
    } else if (kind == 0x15) {
        if (viewLayerFlag(getField_0x4())) {
            mBox.set(-4.0f, -4.0f, 4.0f, 4.0f);
        } else if (mLayer_0x4 >= 8) {
            mBox.set(-4.0f, -4.0f, 4.0f, 20.0f);
        } else {
            mBox.set(-4.0f, -20.0f, 4.0f, 4.0f);
        }
    } else if (kind == 0x23) {
        if (viewLayerFlag(getField_0x4())) {
            mBox.set(-4.0f, -4.0f, 4.0f, 4.0f);
        } else if (mLayer_0x4 >= 8) {
            mBox.set(-4.0f, -20.0f, 4.0f, 4.0f);
        } else {
            mBox.set(-4.0f, -4.0f, 4.0f, 20.0f);
        }
    } else if (kind == 0x17) {
        mBox.set(-4.0f, -4.0f, 4.0f, 4.0f);
    } else if (kind == 0x18) {
        mBox.set(-4.0f, -4.0f, 4.0f, 4.0f);
    } else if (kind == 4) {
        mBox.set(-1.0f, -1.0f, 1.0f, 1.0f);
    } else if (kind == 0x28) {
        mBox.set(-7.0f, -7.0f, 7.0f, 7.0f);
    } else {
        mBox.set(-4.0f, -4.0f, 4.0f, 4.0f);
    }
    if (warpKind(mSpawnParam_0x90) == 0x28) {
        mSpawnParam_0x90 = (mSpawnParam_0x90 & ~0x7F) | 4;
    }
    mLife = 0;
    field_0xb0 = 3;
    for (s32 i = 0; i < 4; i++) {
        field_0x234[i] = 0;
    }
    mEmitter24c = NULL;
    mEmitter250 = NULL;
    kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 0xE) {
        mEmitter24c = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x553, 0, -1, NULL, NULL, true, 1.0f);
        mEmitter250 = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4EE, 0, 0, NULL, NULL, true, 1.0f);
    }
    kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 0x25) {
        mEmitter24c = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x553, -1, -1, NULL, NULL, true, 1.0f);
        mEmitter250 = spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x4EE, 0, 0, NULL, NULL, true, 1.0f);
    }
    field_0x244 = getGameView_802D6A9C()->mScreenX_0x14;
    field_0x248 = getGameView_802D6A9C()->mScreenY_0x18;
    for (s32 i = 0; i < 4; i++) {
        field_0x258[i] = 0.0f;
        field_0x268[i] = 0.0f;
    }
}

Warp_804A6DC8::~Warp_804A6DC8() {
    releaseEmitter_801EE434(mEmitter24c);
    releaseEmitter_801EE434(mEmitter250);
}

// Whether the bomb-flower rests: flagged, or its velocity is within 32 * FLT_EPSILON of field_0x364.
static inline bool bomeAtRest(UnknownBOME_804A0738* b) {
    if (b->field_0x230 == 1 || epsilonEquals(b->mVel_0x3c, b->field_0x364, 32.0f * FLT_EPSILON)) {
        return true;
    }
    return false;
}

static void updateSandHole(Warp_804A6DC8* self);

// Reads each player's vertical stick input with fn_8022C76C.
static inline void readPlayerSticks(Warp_804A6DC8* self) {
    for (s32 i = 0; i < 4; i++) {
        self->field_0x258[i] = fn_8022C76C(i);
        self->field_0x268[i] = self->field_0x258[i];
    }
}

// Sets field_0x256 while a player is within 32 units on both axes.
static inline void checkPlayerNear(Warp_804A6DC8* self) {
    self->field_0x256 = 0;
    for (s32 i = 0; i < 4; i++) {
        JGeometry::TVec3f pos = *getPlayerPos_8023E724(i);
        if (__fabsf(self->mPos.x - pos.x) < 32.0f && __fabsf(self->mPos.y - pos.y) < 32.0f) {
            self->field_0x256 = 1;
            break;
        }
    }
}

// Kind 0x24: sends eligible players who touch the box through the warp; the box follows a player below the warp.
static inline void warpPlayers(Warp_804A6DC8* self, const JGeometry::TBox2f& box) {
    for (s32 i = 0; i < 4; i++) {
        if (gGameRoot_8053AAF8->field_0x7e && !fn_8022C8EC(i)) {
            if (getPlayerLayer_8023DE58(i) != warpLayer(self->mSpawnParam_0x90)) {
                continue;
            }
        }
        JGeometry::TBox2f playerBox = box;
        if (getPlayerPos_8023E724(i)->y > self->mPos.y) {
            f32 dy = getPlayerPos_8023E724(i)->y - self->mPos.y;
            playerBox.addPos(JGeometry::TVec2f(0.0f, dy));
        }
        if (fn_8023B0F4(i, &playerBox, self->mLayer_0x4, false, 8.0f)) {
            startPlayerTransition_802317F0(i, warpLayer(self->mSpawnParam_0x90), &self->mPos, &self->field_0x238, warpKind(self->mSpawnParam_0x90));
        }
    }
}

// 0x80227F50. Every frame: tracks whether a player is near (the sand shake), lets the kind-0x20 warp
// swallow a player with a drawn box, then pushes the actors lying on the pad (per kind) to the
// warp's destination (field_0x238) or nudges their velocity.
void Warp_804A6DC8::update() {
    // 'NULL'-ended actor id lists, addressed off one base (0x8046ABE8, +0x38, +0x44): the pushed
    // actors, then two lists chosen by kind.
    static const u32 lbl_8046ABE8[] = { 'ARRW', 'FIRE', 'HBMB', 'BOME', 'STON', 'GRAS', 'TUBO',
                                        'YASI', 'HNRY', 'ESRY', 'PCDM', 'SWBM', 'SBAL', 'NULL' };
    static const u32 lbl_8046AC20[] = { 'HNRY', 'ESRY', 'NULL' };
    static const u32 lbl_8046AC2C[] = { 'HBMB', 'BOME', 'STON', 'GRAS', 'TUBO', 'YASI',
                                        'RUPY', 'HNRY', 'ESRY', 'SBAL', 'NULL' };
    JGeometry::TVec3f offset;
    JGeometry::TVec3f dest;
    readPlayerSticks(this);
    checkPlayerNear(this);
    if (field_0x256 == 1) {
        if (field_0x278 < 0) {
            if (field_0x278 == -1) {
                field_0x278 = 0;
            } else {
                field_0x278 = field_0x278 + 1;
            }
        }
    } else {
        field_0x278 = -1;
    }
    s32 kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 0x20) {
        updateSandHole(this);
    }
    if ((mSpawnParam_0x90 >> 27) != 0 && !isScreenFlagSet_0x34()) {
        return;
    }
    JGeometry::TBox2f box(mBox.i, mBox.f);
    JGeometry::TVec2f at(mPos.x, mPos.y);
    u16 tile = getTileCollisionCodeAlt_802265FC((const JGeometry::TVec3f*)&at, mLayer_0x4);
    if (tile == 1 || tile == 0x21) {
        return;
    }
    if (field_0x255 == 1) {
        GameRootSub20_801902C0* sand = fn_801902C0();
        if (sand->field_0x79c < 16) {
            GameRootSub20_801902C0::SandFall& fall = sand->mSandFalls[sand->field_0x79c];
            fall.mPos.x = mPos.x;
            fall.mPos.y = mPos.y;
            fall.mPos.z = mPos.z;
            sand->mSandFalls[sand->field_0x79c].field_0xc[0] = 1;
            sand->field_0x79c++;
        }
    }
    box.addPos(at);
    kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 0x20) {
        JGeometry::TBox2f arg = box;
        fn_80227530(&arg);
    } else if (kind == 0x24) {
        warpPlayers(this, box);
    } else {
        JGeometry::TBox2f arg = box;
        fn_802278A8(&arg);
    }
    s32 destTile = getRawTile_80226850(&field_0x238, warpLayer(mSpawnParam_0x90));
    if (destTile == 0x19C || destTile == 0x19D) {
        return;
    }
    kind = mSpawnParam_0x90 & 0x7F;
    s32 serial;
    if (kind == 4 || kind == 0x20 || kind == 0x24) {
        serial = findOverlappingActorOf_801F26CC(lbl_8046AC2C);
    } else if (kind == 6 || kind == 0xB || kind == 0x14) {
        serial = findOverlappingActorOf_801F26CC(lbl_8046AC20);
    } else {
        serial = fn_80227290(32.0f, lbl_8046ABE8, -1);
    }
    if (serial < 0) {
        return;
    }
    ActorBase_804A5770* actor = getActorManager_801F856C()->findActorBySerial_801F666C(serial);
    if (actor == NULL) {
        return;
    }
    kind = mSpawnParam_0x90 & 0x7F;
    if (((kind == 0 || kind == 3 || kind == 0x15 || kind == 0x23) && actor->mVel_0x3c.y >= 0.0f) ||
        ((kind == 1 || kind == 2) && actor->mVel_0x3c.y <= 0.0f) || (kind == 0x17 && actor->mVel_0x3c.x <= 0.0f) ||
        (kind == 0x18 && actor->mVel_0x3c.x >= 0.0f))
    {
        return;
    }
    if (actor->mActorId == 'BOME') {
        UnknownBOME_804A0738* bome = static_cast<UnknownBOME_804A0738*>(actor);
        getPlayerLayer_8023DE58(bome->mSpawnParam_0x90 & 0xF);
        // The original compares this result with 1 (cmplwi), the second one below with 0.
        if (bomeAtRest(bome) == true) {
            return;
        }
        kind = mSpawnParam_0x90 & 0x7F;
        if (kind == 4 || kind == 0x20 || kind == 0x24) {
            if (!bomeAtRest(bome)) {
                return;
            }
        }
    }
    u32 id = actor->mActorId;
    if (id == 'HBMB' || id == 'STON' || id == 'GRAS' || id == 'TUBO' || id == 'YASI') {
        if (PSVECMag(&actor->mVel_0x3c) <= 1.0f) {
            return;
        }
        kind = mSpawnParam_0x90 & 0x7F;
        if (kind == 4 || (u32)(kind - 7) <= 2 || kind == 0x12 || kind == 0x20 || kind == 0x24) {
            if (actor->mPos.z > 4.0f) {
                return;
            }
        }
    }
    id = actor->mActorId;
    if (id == 'HNRY' || id == 'BOME' || id == 'PCDM' || id == 'SWBM' ||
        (id == 'FIRE' && ((actor->mSpawnParam_0x90 >> 6) & 7) != 1))
    {
        kind = mSpawnParam_0x90 & 0x7F;
        if (kind == 4 || kind == 0x20 || kind == 0x24) {
            if (actor->mPos.z > 0.0f) {
                return;
            }
        }
        offset = actor->mPos;
        dest = field_0x238;
        offset.x -= mPos.x;
        offset.y -= mPos.y;
        dest += offset;
        actor->fn_801F349C(warpLayer(mSpawnParam_0x90), &dest);
        return;
    }
    if (actor->mActorId == 'ESRY') {
        kind = mSpawnParam_0x90 & 0x7F;
        if (kind == 0 || kind == 3 || kind == 0x15 || kind == 0x23) {
            actor->mVel_0x3c = JGeometry::TVec3f(0.0f, -1.8f, 0.0f);
        } else if (kind == 1 || kind == 2) {
            actor->mVel_0x3c = JGeometry::TVec3f(0.0f, 1.8f, 0.0f);
        } else if (kind == 0x17) {
            actor->mVel_0x3c = JGeometry::TVec3f(1.8f, 0.0f, 0.0f);
        } else if (kind == 0x18) {
            actor->mVel_0x3c = JGeometry::TVec3f(-1.8f, 0.0f, 0.0f);
        }
    }
    if (actor->mActorId == 'FIRE') {
        if (((actor->mSpawnParam_0x90 >> 6) & 3) == 1) {
            return;
        }
    }
    if (actor->field_0xc4) {
        return;
    }
    actor->fn_801F349C(warpLayer(mSpawnParam_0x90), &field_0x238);
}

// 0x80227CE8.
void Warp_804A6DC8::draw() {
    static const f32 lbl_8046AC58[24] = {
        0.0f, 1.0f,  2.0f,  1.0f,  0.0f, -0.9f, -1.8f, -0.9f,
        0.0f, 0.7f,  1.4f,  0.7f,  0.0f, -0.6f, -1.2f, -0.6f,
        0.0f, 0.4f,  0.8f,  0.4f,  0.0f, -0.3f, -0.6f, -0.3f,
    };
    s32 kind = mSpawnParam_0x90 & 0x7F;
    if (kind == 0x20 && field_0x255 == 0) {
        SpriteParams_801F5AE0 params;
        JGeometry::TVec3f saved = mPos;
        mPos += JGeometry::TVec3f(-16.0f, -16.0f, 0.0f);
        if (field_0x256 == 1 && field_0x278 >= 0) {
            mPos.x += lbl_8046AC58[field_0x278];
            field_0x278++;
            if (field_0x278 >= 0x18) {
                field_0x278 = randInt_801CD664(10) - 0x69;
            }
        }
        params.field_0x24 = 1;
        params.field_0x1d = -2;
        params.field_0x10.a = 0xA0;
        params.field_0x2c = 0;
        if (mLayer_0x4 < 8) {
            void* res = gGameRoot_8053AAF8->field_0xa4->getResource('SMP ', "sand2_smp.bin");
            gGameRoot2_8053AB10->field_0x20->drawBlockMap_802F6CF4(&mPos, res, &params);
        }
        mPos = saved;
    } else {
        mPos.y += 0.1f;
        mPos.y -= 0.1f;
    }
}

// FAKEMATCH(crack-pass): pool helper failing R2 (1 call site, 18-line definition): split out only where the .sdata2 order needs it.
static void updateSandHole(Warp_804A6DC8* self) {
    for (s32 i = 0; i < 4; i++) {
        if (fn_802373EC(i) == 1 && fn_8023A51C(i)) {
            JGeometry::TVec3f pos = *fn_8023A478(i);
            if (__fabsf(self->mPos.x - pos.x) < 64.0f && __fabsf(self->mPos.y - pos.y) < 64.0f) {
                gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(self->mPos.x - 8.0f, self->mPos.y - 8.0f, 0.0f)), i, self->getField_0x4(), 0xC);
                gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(self->mPos.x + 8.0f, self->mPos.y - 8.0f, 0.0f)), i, self->getField_0x4(), 0xC);
                gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(self->mPos.x - 8.0f, self->mPos.y + 8.0f, 0.0f)), i, self->getField_0x4(), 0xC);
                gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(self->mPos.x + 8.0f, self->mPos.y + 8.0f, 0.0f)), i, self->getField_0x4(), 0xC);
                if (self->field_0x255 == 0) {
                    spawnEmitter_8013CC50(self->getField_0x4(), &self->mPos, 0x3E3, 0, -2, NULL, NULL, true, 1.0f);
                    self->field_0x255 = 1;
                }
                break;
            }
        }
    }
}

// 0x802278A8. Per player: the player's reaction to standing in the warp's box (by warp kind, the
// low 7 bits of the spawn parameter): marks it, hurts it, or sends it through (startPlayerTransition_802317F0).
// FIXME: 96.50 %, missing/extra; behaviour near.
// The box copy and offset keep their values in registers in the original (ours reloads them), and
// the final grow's operand order differs.
void Warp_804A6DC8::fn_802278A8(JGeometry::TBox2f* box) {
    for (s32 player = 0; player < 4; player++) {
        box->set(mBox);
        box->set(box->i.x + mPos.x, box->i.y + mPos.y, box->f.x + mPos.x, box->f.y + mPos.y);
        if (!fn_8022D75C(player) && fn_8022D534(player)) {
            field_0x234[player] = 1;
            continue;
        }
        s32 kind = mSpawnParam_0x90 & 0x7F;
        if (kind == 0x10) {
            return;
        }
        if (hasPlayerLeader_8022F514(player)) {
            kind = mSpawnParam_0x90 & 0x7F;
            if (kind == 0 || (u32)(kind - 1) <= 2 || kind == 0x17 || kind == 0x18) {
                if (fn_8023B0F4(player, box, mLayer_0x4, false, 8.0f)) {
                    fn_802381B8(player);
                }
            }
        }
        kind = mSpawnParam_0x90 & 0x7F;
        if (kind == 0x13) {
            if (!fn_80234E30(player)) {
                continue;
            }
        }
        if (gGameRoot_8053AAF8->field_0x7e && !fn_8022C8EC(player)) {
            if (getPlayerLayer_8023DE58(player) != warpLayer(mSpawnParam_0x90)) {
                continue;
            }
        }
        if (fn_8023B0F4(player, box, mLayer_0x4, false, 8.0f)) {
            kind = mSpawnParam_0x90 & 0x7F;
            if ((kind == 0x15 || kind == 0x23) && viewLayerFlag(mLayer_0x4)) {
                if (!fn_8022C5EC(player, 8) && !fn_8022C5EC(player, 4) && !fn_8022C46C(player, 8) &&
                    !fn_8022C46C(player, 4))
                {
                    continue;
                }
                if (fn_8022DBA0(player)) {
                    continue;
                }
            } else {
                if (field_0x234[player] == 1) {
                    continue;
                }
                if (fn_8022D75C(player)) {
                    field_0x234[player] = 1;
                    continue;
                }
            }
            if (fn_8022F478(player) && warpKind(mSpawnParam_0x90) != 4) {
                continue;
            }
            kind = mSpawnParam_0x90 & 0x7F;
            if (kind == 4 || kind == 0x20 || kind == 0x24) {
                if (fn_802373EC(player) == 1 && fn_8023725C(player) >= 2 && fn_8023513C(player)) {
                    continue;
                }
            }
            if (!startPlayerTransition_802317F0(player, warpLayer(mSpawnParam_0x90), &mPos, &field_0x238, warpKind(mSpawnParam_0x90))) {
                continue;
            }
            if (warpKind(mSpawnParam_0x90) != 4 || !hasPlayerLeader_8022F514(player)) {
                continue;
            }
            s32 layer = getPlayerLayer_8023DE58(player);
            if (viewLayerFlag(layer)) {
                continue;
            }
            if (fn_8022CAF8(player) == 4 || fn_8022CAF8(player) == 5) {
                continue;
            }
            if (!fn_8022BC38(getPlayerLeader_8022F3DC(player), getPlayerLayer_8023DE58(player), getPlayerPos_8023E724(player))) {
                continue;
            }
            fn_802381B8(getPlayerLeader_8022F3DC(player));
            fn_802348C4(getPlayerLeader_8022F3DC(player), getPlayerLayer_8023DE58(player), getPlayerPos_8023E724(player));
        } else {
            box->set(box->i.x - 1.0f, box->i.y - 1.0f, box->f.x + 1.0f, box->f.y + 1.0f);
            if (!fn_8023B0F4(player, box, mLayer_0x4, false, 0.0f)) {
                field_0x234[player] = 0;
            }
        }
    }
}

// 0x80227530. Per player: runs fn_80226FC8, then marks the player on the warp and, for a player
// that just stepped on and passes the checks, rewrites the four tiles around it and spawns the effect.
// FIXME: 87.51 %, missing/extra; behaviour near.
// The original keeps the four box coordinates in registers for the offset. Ours reloads them from the copy.
void Warp_804A6DC8::fn_80227530(JGeometry::TBox2f* box) {
    for (s32 player = 0; player < 4; player++) {
        fn_80226FC8(player);
        box->set(mBox);
        box->addPos(mPos.x, mPos.y);
        if (gGameRoot_8053AAF8->field_0x7e && !fn_8022C8EC(player)) {
            if (getPlayerLayer_8023DE58(player) != warpLayer(mSpawnParam_0x90)) {
                continue;
            }
        }
        if (fn_8023B0F4(player, box, mLayer_0x4, false, 8.0f)) {
            if (field_0x234[player] == 1) {
                continue;
            }
            field_0x234[player] = 1;
            if (fn_802373EC(player) == 1 && fn_8023725C(player) >= 2 && fn_8023513C(player)) {
                continue;
            }
            if (hasPlayerLeader_8022F514(player) && fn_8022CAF8(player) != 4) {
                s32 leader = getPlayerLeader_8022F3DC(player);
                if (fn_802373EC(leader) == 1 && fn_8023725C(leader) >= 2 && fn_8023513C(leader)) {
                    continue;
                }
            }
            if (!startPlayerTransition_802317F0(player, warpLayer(mSpawnParam_0x90), &mPos, &field_0x238, warpKind(mSpawnParam_0x90))) {
                continue;
            }
            if (field_0x254 != 1) {
                continue;
            }
            JGeometry::TVec3f p0(mPos.x - 8.0f, mPos.y - 8.0f, 0.0f);
            gBgRewrite_8053AC98->fn_802A3948(&p0, player, mLayer_0x4, 0xC);
            JGeometry::TVec3f p1(mPos.x + 8.0f, mPos.y - 8.0f, 0.0f);
            gBgRewrite_8053AC98->fn_802A3948(&p1, player, mLayer_0x4, 0xC);
            JGeometry::TVec3f p2(mPos.x - 8.0f, mPos.y + 8.0f, 0.0f);
            gBgRewrite_8053AC98->fn_802A3948(&p2, player, mLayer_0x4, 0xC);
            JGeometry::TVec3f p3(mPos.x + 8.0f, mPos.y + 8.0f, 0.0f);
            gBgRewrite_8053AC98->fn_802A3948(&p3, player, mLayer_0x4, 0xC);
            if (field_0x255 == 0) {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x3E3, 0, -2, NULL, NULL, true, 1.0f);
                field_0x255 = 1;
            }
        } else {
            box->set(box->i.x - 1.0f, box->i.y - 1.0f, box->f.x + 1.0f, box->f.y + 1.0f);
            if (!fn_8023B0F4(player, box, mLayer_0x4, false, 0.0f)) {
                field_0x234[player] = 0;
            }
        }
    }
}

// 0x80227290. The serial of a live actor on the warp's layer (not excludeSerial, one of `ids`, within
// maxDz in z unless the layer ignores z) whose box overlaps the warp's, or -1.
// FIXME(shotgun): 88.60 %, different; behaviour clean.
s32 Warp_804A6DC8::fn_80227290(f32 maxDz, const u32* ids, s32 excludeSerial) {
    s32 found = -1;
    u8 anyZ = viewLayerFlag(mLayer_0x4);
    s32 end = getActorManager_801F856C()->getActorEnd();
    for (s32 i = 0; i < end; i++) {
        ActorBase_804A5770* other = getActorManager_801F856C()->mActors[i];
        if (other == NULL || !other->mAlive || other->mLayer_0x4 != mLayer_0x4 || excludeSerial == other->mSerial) {
            continue;
        }
        if (!anyZ && __fabsf(mPos.z - other->mPos.z) > maxDz) {
            continue;
        }
        for (const u32* id = ids; *id != 'NULL'; id++) {
            if (*id == other->mActorId) {
                if (boxesOverlap(mBox, mPos, other->mBox, other->mPos)) {
                    found = other->mSerial;
                    break;
                }
            }
        }
        if (found >= 0) {
            break;
        }
    }
    return found;
}

// 0x80226FC8. Per player: finds the 'YASI' actor the player carries and, once it is moving and
// inside the warp's box, drops it onto the pad (four tiles around the warp are rewritten).
void Warp_804A6DC8::fn_80226FC8(s32 player) {
    if (field_0x255 == 1) {
        return;
    }
    if (field_0x27c[player] == NULL) {
        if (fn_8023EFEC(player) && getPlayerHeldActorId_8023EEB4(player) == 'YASI') {
            field_0x27c[player] = getActorManager_801F856C()->findActorBySerial_801F666C(fn_8023EF50(player));
        }
        return;
    }
    if (!field_0x27c[player]->mAlive) {
        field_0x27c[player] = NULL;
        return;
    }
    if (field_0x27c[player]->mVel_0x3c.squared() <= 32.0f * FLT_EPSILON) {
        return;
    }
    if (!(field_0x27c[player]->getPos().z < 4.0f)) {
        return;
    }
    JGeometry::TVec3f rel = field_0x27c[player]->getPos() - mPos;
    bool inside = false;
    if (rel.x >= -20.0f && rel.y >= -20.0f && rel.x < 20.0f && rel.y < 20.0f) {
        inside = true;
    }
    if (inside) {
        field_0x27c[player]->vfunc_0x48();
        field_0x27c[player] = NULL;
        gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(mPos.x - 8.0f, mPos.y - 8.0f, 0.0f)), player, getField_0x4(), 0xC);
        gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(mPos.x + 8.0f, mPos.y - 8.0f, 0.0f)), player, getField_0x4(), 0xC);
        gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(mPos.x - 8.0f, mPos.y + 8.0f, 0.0f)), player, getField_0x4(), 0xC);
        gBgRewrite_8053AC98->fn_802A3948(vectorArg(JGeometry::TVec3f(mPos.x + 8.0f, mPos.y + 8.0f, 0.0f)), player, getField_0x4(), 0xC);
        if (field_0x255 == 0) {
            spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x3E3, 0, -2, NULL, NULL, true, 1.0f);
            field_0x255 = 1;
        }
    }
}
