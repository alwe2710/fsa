#include "game/GameAudio.h"
#include "game/Effect.h"
#include "game/GameView.h"
#include "game/Player.h"
#include "JSystem/JMath/JMath.h"
#include "game/act/act_rainbow_bridge.h"
#include "game/VectorArg.h"

static const u16 lbl_80465098[5] = {0x0396, 0x0397, 0x0398, 0x0399, 0x039A};
static const u16 lbl_804650A4[5] = {0x0127, 0x0128, 0x0129, 0x012A, 0x012B};

static inline bool contains(const JGeometry::TBox2f& b, const JGeometry::TVec3f& p) {
    return p.x >= b.i.x && p.y >= b.i.y && p.x < b.f.x && p.y < b.f.y;
}

// The destructor and pool_8053CB48 inline these loops.
static inline void releaseEmitters(RainbowBridge_8049E610* bridge) {
    for (int i = 0; i < 5; i++) {
        releaseEmitter_801EE434(bridge->field_0x23c[i]);
        bridge->field_0x23c[i] = NULL;
    }
}

static inline void spawnEmitters(RainbowBridge_8049E610* bridge, const u16* ids) {
    for (int i = 0; i < 5; i++) {
        if (bridge->field_0x23c[i] == NULL) {
            bridge->field_0x23c[i] = spawnEmitter_8013CC50(bridge->mLayer_0x4, &bridge->mPos, ids[i], 0, -1, NULL, NULL, true, 1.0f);
        }
    }
}

RainbowBridge_8049E610::RainbowBridge_8049E610()
    : field_0x230(0), field_0x234(-1), field_0x238(0) {
    for (int i = 0; i < 5; i++) {
        field_0x23c[i] = NULL;
    }
}

// FIXME: 87.42 %, different; behaviour clean.
// (try.py class different, but instruction count and order are identical: only the register assignment differs. The original keeps the loop index in r30, the field pointer in r29 and the NULL in r31; ours has index r29, pointer r30).
RainbowBridge_8049E610::~RainbowBridge_8049E610() {
    releaseEmitters(this);
}

void RainbowBridge_8049E610::init() {
    ActorBase_804A5770::init();
    field_0x230 = (mSpawnParam_0x90 >> 22) & 0x1F;
    pool_8053CB48();
    mBox.i.x = -40.0f;
    mBox.i.y = -64.0f;
    mBox.f.x = 40.0f;
    mBox.f.y = 64.0f;
    mBox2.set(mBox);
    mMapBox_0x80.set(mBox);
}

// FIXME: 99.50 %, isPlayerOn converts the half-turn through s32 so +32768 is representable.
void RainbowBridge_8049E610::update() {
    ActorBase_804A5770::update();
    switch (field_0x238) {
    case 0:
        pool_8053CB48();
        break;
    case 1:
        for (s32 i = 0; i < 4; i++) {
            if (isPlayerOn(i)) {
                fn_8023DF68(i, vectorArg(mPos - mPrevPos));
            }
        }
        if (field_0x234 >= 0) {
            field_0x234++;
            if (field_0x234 >= 420) {
                startSound_801F0E34(0x5004e, 0);
                field_0x234 = -1;
            }
        }
        s32 bit = getField_0x230();
        if (bit >= 0) {
            getGameView_802D6A9C()->setSwitchBit_802D8050(bit, true, 0xFF);
        }
        break;
    }
}

// isPlayerOn and checkActivate: plain functions whose out-of-line copies the
// linker dropped (update inlines both, init inlines checkActivate). Compiled
// first (the bottom of the file), isPlayerOn then checkActivate, they give the
// .sdata2 pool its original order: 0, 32768/pi, 0.5, 3 (isPlayerOn), 1.0
// (checkActivate), then init's box literals.
// R2 pool helper (inlined at 2 call sites); was checkActivate.
void RainbowBridge_8049E610::pool_8053CB48() {
    if (isScreenFlagSet_0x34()) {
        field_0x238 = 1;
        // The original stores the state and then switches on it (a state setter inlined here, asm 0x8012A058).
        switch (field_0x238) {
        case 0:
            break;
        case 1:
            if (!getGameView_802D6A9C()->isScreenFlagSet_802D800C(field_0x230)) {
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x39f, 0, -1, NULL, NULL, true, 1.0f);
                spawnEmitters(this, lbl_80465098);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x3a0, 0, -1, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x39b, 0, -1, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x39c, 0, -1, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x39d, 0, -1, NULL, NULL, true, 1.0f);
                spawnEmitter_8013CC50(mLayer_0x4, &mPos, 0x39e, 0, -1, NULL, NULL, true, 1.0f);
            } else {
                spawnEmitters(this, lbl_804650A4);
            }
            if (!getGameView_802D6A9C()->isScreenFlagSet_802D800C(field_0x230)) {
                startSound_801F0E34(0x5004d, 0);
                field_0x234 = 0;
            }
            break;
        }
    }
}

// FAKEMATCH(crack-pass): pool helper failing R2 (1 call site, 26-line definition): split out only where the .sdata2 order needs it.
bool RainbowBridge_8049E610::isPlayerOn(s32 player) {
    if (player < 0) {
        return false;
    }
    if (mLayer_0x4 != getPlayerLayer_8023DE58(player)) {
        return false;
    }
    JGeometry::TBox2f box(mBox);
    for (s32 i = 0; i < 8; i++) {
        JGeometry::TVec3f v;
        fn_8022E088(player, i, &v);
        v -= mPos;
        v.z = 0.0f;
        // At +pi the scaled angle is 32768. Convert to a wide integer before wrapping.
        s16 angle = (s16)(s32)(JMath::atanTable_.atan2_(v.y, v.x) *
                               (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180()));
        f32 len = JGeometry::TUtil<f32>::sqrt(v.x * v.x + v.y * v.y);
        v.set(len * JMACosShort(angle), len * JMASinShort(angle), 0.0f);
        if (contains(box, v)) {
            fn_8022DF48(player);
            return true;
        }
    }
    return false;
}
