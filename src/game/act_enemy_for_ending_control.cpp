#include "game/GameAudio.h"
#include "game/ActorId.h"
#include "game/ActorManager.h"
#include "game/Camera.h"
#include "game/GameGlobals.h"
#include "game/Player.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "game/act/act_enemy_for_ending_control.h"
#include "game/act/act_princess_zelda_ending.h"
#include "game/act/act_maiden_ending.h"

// A step of a sequence table: the value (negative ends the sequence) and the
// time the sequencer waits before reading the next step.
struct EndingStep_804AD460 {
    s32 value;
    s32 time;
};

// The sequence tables (.rodata), each ended by {-1, -1}.
static const EndingStep_804AD460 lbl_804724F8[] = {{0, 8}, {1, 8}, {2, 40}, {-1, -1}};
static const EndingStep_804AD460 lbl_80472518[] = {{0, 9}, {1, 9}, {2, 9}, {-1, -1}};
static const EndingStep_804AD460 lbl_80472538[] = {{3, 9}, {4, 9}, {5, 9}, {-1, -1}};
static const EndingStep_804AD460 lbl_80472558[] = {{0, 8}, {3, 8}, {-1, -1}};
static const EndingStep_804AD460 lbl_80472570[] = {{0, 7}, {1, 7}, {2, 7}, {3, 7}, {4, 7},
                                                   {5, 7}, {6, 7}, {7, 7}, {-1, -1}};
static const EndingStep_804AD460 lbl_804725B8[] = {{8, 7},  {9, 7},  {10, 7}, {11, 7}, {12, 7},
                                                   {13, 7}, {14, 7}, {15, 7}, {-1, -1}};
static const EndingStep_804AD460 lbl_80472600[] = {{16, 7}, {17, 7}, {18, 7}, {19, 7}, {20, 7},
                                                   {21, 7}, {22, 7}, {23, 7}, {-1, -1}};
static const EndingStep_804AD460 lbl_80472648[] = {{0, 9}, {1, 9}, {2, 9}, {3, 9}, {4, 9}, {5, 9}, {-1, -1}};
static const EndingStep_804AD460 lbl_80472680[] = {{14, 9}, {15, 9}, {16, 9}, {17, 9}, {18, 9}, {19, 9}, {-1, -1}};
static const EndingStep_804AD460 lbl_804726B8[] = {{14, 16}, {-1, -1}};
static const EndingStep_804AD460 lbl_804726C8[] = {{0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {-1, -1}};

typedef void (EnemyForEndingControl_804AD48C::*EndingControlFunc)();
static EndingControlFunc lbl_804AD400[8] = {
    &EnemyForEndingControl_804AD48C::fn_8035BE24,
    &EnemyForEndingControl_804AD48C::fn_8035BE20,
    &EnemyForEndingControl_804AD48C::fn_8035BE00,
    &EnemyForEndingControl_804AD48C::fn_8035BB20,
    &EnemyForEndingControl_804AD48C::fn_8035B8C8,
    &EnemyForEndingControl_804AD48C::fn_8035B81C,
    &EnemyForEndingControl_804AD48C::fn_8035B7A8,
    &EnemyForEndingControl_804AD48C::fn_8035B650,
};

// The sequence tables by stepSequence_8035C15C's argument (.data).
const EndingStep_804AD460* lbl_804AD460[11] = {
    lbl_804724F8, lbl_80472518, lbl_80472538, lbl_80472558, lbl_80472570, lbl_804725B8,
    lbl_80472600, lbl_80472648, lbl_80472680, lbl_804726B8, lbl_804726C8,
};

void EnemyForEndingControl_804AD48C::init() {
    mPos.x = 1280.0f;
    mPos.y = 1781.0f;
    field_0x23c = mPos + JGeometry::TVec3f(0.0f, 0.0f, 0.0f);
    field_0x254 = 110.0f;
    field_0x248 = mPos + JGeometry::TVec3f(0.0f, -51.0f, 0.0f);
    field_0x230 = 0;
    field_0x234 = 0;
    field_0x260 = 0;
    field_0x264 = 0;
    field_0x268 = 0;
    field_0x26c = 0;
    field_0x238 = 0;
    // Original bug: loops to 20 despite mActors having 8 elements (overruns past 0x2A4 to 0x2C8).
    for (u32 i = 0; i < 20; i++) {
        mActors[i] = -1;
    }
    mEmitter298 = NULL;
    mEmitter29C = NULL;
    mEmitter2A0 = NULL;
    fn_80119DD0()->startFade_80119998(0x96, 0, 0, 0, 0, 0x14, 0);
    field_0x270 = -1;
    field_0x274 = 0;
}

void EnemyForEndingControl_804AD48C::vfunc_0x10() {}

static inline void setCameraBox(const JGeometry::TBox2f& box) {
    Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
    if (camera->mShowWholeArea_0x7f5 == 0) {
        camera->mFocusOverride_0x7f4 = 1;
        camera->mFocusMode_0x7f8 = 5;
        camera->mFocusBox_0x808.set(box);
        camera->mOverrideBlend_0x7f6 = 0;
    }
}

void EnemyForEndingControl_804AD48C::update() {
    JGeometry::TBox2f box(field_0x23c.x, field_0x23c.y - field_0x254, field_0x23c.x,
                          field_0x23c.y + field_0x254);
    gGameRoot2_8053AB10->field_0x24->field_0x179 = 1;
    setCameraBox(box);
    field_0x274++;
    if (field_0x260 != 0) {
        field_0x260--;
    }
    if (field_0x268 != 0) {
        field_0x268--;
    }
    if (field_0x270 > 0) {
        field_0x270--;
    } else if (field_0x270 == 0) {
        field_0x270 = -1;
        startSound_801F0E34(0x30086, 0);
    }
    (this->*lbl_804AD400[field_0x230])();
}

// Draws the sprite with mPos raised by 1 for this call only.
void EnemyForEndingControl_804AD48C::draw() {
    if (field_0x238 != 0) {
        JGeometry::TVec3f saved(mPos);
        mPos.y += 1.0f;
        SpriteParams_801F5AE0 params;
        params.field_0x1d = -1;
        drawSprite_801F06F0("enemy_gc_sob.bin", 0x179, &params, -1, 1.0f, 1.0f);
        mPos = saved;
    }
}

// Restarts the sequencer on table `seq`: stores `arg` (0x250), clears the
// timer and the step index, then runs the first step (stepSequence_8035C15C inlined).
void EndingActorBase_804A5958::startSequence_8035C1C4(s32 seq, s32 arg) {
    field_0x250 = arg;
    field_0x244 = 0;
    field_0x24c = 0;
    stepSequence_8035C15C(seq);
}

// Advances the sequencer; true once the sequence is over.
bool EndingActorBase_804A5958::stepSequence_8035C15C(s32 seq) {
    if (field_0x244 == 0) {
        const EndingStep_804AD460* steps = lbl_804AD460[seq];
        if (steps[field_0x24c].value < 0) {
            return true;
        }
        field_0x244 = steps[field_0x24c].time;
        field_0x248 = steps[field_0x24c].value;
        field_0x24c++;
    }
    return false;
}

static inline void setCameraRange(f32 x0, f32 y0, f32 x1, f32 y1) {
    Camera_804AA9E4* camera = gGameRoot2_8053AB10->field_0x24;
    if (camera->mBlendBoxOn_0x840 == 0) {
        camera->mBlendBoxOn_0x840 = 1;
        camera->mBlendBox_0x844.set(x0, y0, x1, y1);
        camera->mBlendWeight_0x854 = 1.0f;
        camera->mMargin_0x1d4 = -1.0f;
        camera->mMinHalfWidth_0x1d8 = -1.0f;
    }
}

static inline s32 getZelda(EnemyForEndingControl_804AD48C* self) {
    return self->mActors[0];
}

void EnemyForEndingControl_804AD48C::fn_8035BE24() {
    gGameRoot_8053AAF8->fn_801365C8(0);
    gGameRoot2_8053AB10->field_0x24->field_0x179 = 1;
    setCameraRange(field_0x23c.x, field_0x23c.y - field_0x254, field_0x23c.x,
                   field_0x23c.y + field_0x254);

    mActors[0] = getActorManager_801F856C()->spawnActor_801F9484(
        ACTOR_EZLD, mLayer_0x4, &(mPos + JGeometry::TVec3f(0.0f, -37.0f, 0.0f)), 0, -1, -1);
    s32 zelda = mActors[0];
    if (zelda >= 0) {
        EndingActorBase_804A5958* actor =
            static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(zelda));
        actor->field_0x23c = mSerial;
    }

    s32 serial;
    s32 link;
    for (s32 i = 0; i < 6; i++) {
        mActors[i + 1] = getActorManager_801F856C()->spawnActor_801F9484(
            ACTOR_EMIK, mLayer_0x4, &mPos, i, -1, -1);
        serial = mActors[i + 1];
        if (serial >= 0) {
            EndingActorBase_804A5958* maiden =
                static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(serial));
            maiden->field_0x23c = mSerial;
        }
    }

    s32 zeldaSerial = getZelda(this);
    mActors[7] = getActorManager_801F856C()->spawnActor_801F9484(
        ACTOR_ELNK, mLayer_0x4, &(mPos + JGeometry::TVec3f(-48.0f, 200.0f, 0.0f)), zeldaSerial, -1, -1);
    link = mActors[7];
    if (link >= 0) {
        EndingActorBase_804A5958* actor =
            static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(link));
        actor->field_0x23c = mSerial;
    }

    fn_80230498(0, &(mPos + JGeometry::TVec3f(0.0f, 200.0f, 0.0f)), 0, 0xFF, -0x80, -0x80, true);

    for (s32 i = 0; i < 3; i++) {
        fn_80230498(i + 1, &(mPos + JGeometry::TVec3f(0.0f, 200.0f, 0.0f)), 0, 0xFF, -0x80, -0x80, true);
    }

    field_0x230 = 1;
}

// Empty phase handler in the member-pointer table lbl_804AD3A0 (read by fn_8035C650).
void EnemyForEndingControl_804AD48C::fn_8035BE20() {}

void EnemyForEndingControl_804AD48C::fn_8035BE00() {
    if (field_0x254 > 110.0f) {
        field_0x254 -= 1.0f;
    }
}

void EnemyForEndingControl_804AD48C::fn_8035BB20() {
    if (field_0x254 < 110.0f) {
        field_0x254 += 1.0f;
        return;
    }

    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x405, 0, -1, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x406, 0, -1, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x407, 0, -1, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x408, 0, -1, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x409, 0, 0, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x40a, 0, 0, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x40b, 0, 0, NULL, NULL, true, 1.0f);
    spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x40c, 0, 0, NULL, NULL, true, 1.0f);

    mEmitter298 = spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x4a2, 0, 0, NULL, NULL, true, 1.0f);
    mEmitter29C = spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x4a3, 0, 0, NULL, NULL, true, 1.0f);
    mEmitter2A0 = spawnEmitter_8013CC50(mLayer_0x4, &field_0x248, 0x46d, 0, 0, NULL, NULL, true, 1.0f);

    field_0x270 = 0x258;
    setActorFlag(0, 1);
    for (s32 i = 1; i <= 6; i++) {
        setActorFlag(i, 1);
    }

    field_0x260 = 0x348;
    field_0x258 = (field_0x23c.y - 1730.0f) / 500.0f;
    field_0x25c = (165.0f - field_0x254) / 500.0f;
    field_0x230++;
}

inline void EnemyForEndingControl_804AD48C::setActorFlag(s32 index, s32 flag) {
    if (index == 0) {
        PrincessZeldaEnding_804AD6F0* zelda =
            static_cast<PrincessZeldaEnding_804AD6F0*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[index]));
        if (zelda != NULL) {
            zelda->field_0x238 = flag;
        }
    } else {
        MaidenEnding_804AD5B8* maiden =
            static_cast<MaidenEnding_804AD5B8*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[index]));
        if (maiden != NULL) {
            maiden->field_0x238 = flag;
        }
    }
}

void EnemyForEndingControl_804AD48C::fn_8035B8C8() {
    if (field_0x23c.y > 1730.0f) {
        field_0x23c.y -= field_0x258;
    } else {
        field_0x23c.y = 1730.0f;
    }
    if (field_0x254 < 165.0f) {
        field_0x254 += field_0x25c;
    } else {
        field_0x254 = 165.0f;
    }
    if (field_0x260 == 0xF0) {
        setActorFlag(0, 1);
        EndingActorBase_804A5958* ezld =
            static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[0]));
        if (ezld != NULL) {
            ezld->field_0x244 = 0;
            ezld->field_0x248 = 0;
            ezld->field_0x24c = 0;
        }
        for (s32 i = 1; i <= 6; i++) {
            setActorFlag(i, 1);
            MaidenEnding_804AD5B8* maiden =
                static_cast<MaidenEnding_804AD5B8*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[i]));
            if (maiden != NULL) {
                maiden->field_0x244 = 0;
                maiden->field_0x248 = 8;
                maiden->field_0x24c = 0;
            }
        }
    } else if (field_0x260 == 1) {
        setActorFlag(0, 3);
        for (int i = 1; i <= 6; i++) {
            setActorFlag(i, 3);
        }
    } else {
        EndingActorBase_804A5958* maiden4 =
            static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[5]));
        if (maiden4 != NULL && maiden4->mState == 2 && maiden4->field_0x234 == 0) {
            for (int i = 1; i <= 6; i++) {
                setActorFlag(i, 1);
            }
        }
    }
}

// Moves field_0x23c.y toward 1765 and field_0x254 toward 125, each by its step;
// once both have arrived, flags EZLD and counts the step in 0x230.
void EnemyForEndingControl_804AD48C::fn_8035B81C() {
    s32 arrived = 0;
    if (field_0x23c.y < 1765.0f) {
        field_0x23c.y = field_0x23c.y + field_0x258;
    } else {
        field_0x23c.y = 1765.0f;
        arrived = 1;
    }
    if (field_0x254 > 125.0f) {
        field_0x254 = field_0x254 - field_0x25c;
    } else {
        field_0x254 = 125.0f;
        arrived++;
    }
    if (arrived >= 2) {
        EndingActorBase_804A5958* ezld =
            static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[0]));
        if (ezld != NULL) {
            ezld->field_0x238 = 1;
        }
        field_0x230++;
    }
}

// Once the setup has run, flags the EZLD and ELNK actors and clears the
// setup flag.
void EnemyForEndingControl_804AD48C::fn_8035B7A8() {
    if (field_0x234 != 0) {
        EndingActorBase_804A5958* ezld =
            static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[0]));
        if (ezld != NULL) {
            ezld->field_0x238 = 1;
        }
        EndingActorBase_804A5958* elnk =
            static_cast<EndingActorBase_804A5958*>(getActorManager_801F856C()->findActorBySerial_801F666C(mActors[7]));
        if (elnk != NULL) {
            elnk->field_0x238 = 1;
        }
        field_0x234 = 0;
    }
}

// Phase handler in lbl_804AD3A0 (read by fn_8035C650).
void EnemyForEndingControl_804AD48C::fn_8035B650() {
    if (field_0x234 == 0) {
        fn_80119DD0()->startFade_80119998(0x96, 0, 1, 0, 0, 0xFA, 0);
        field_0x234++;
        field_0x260 = 0x11C;
    } else if (field_0x260 == 0) {
        if (mEmitter298 != NULL) {
            mEmitter298->setStatus(JPAEMIT_ForceDelete);
            mEmitter298 = NULL;
        }
        if (mEmitter29C != NULL) {
            mEmitter29C->setStatus(JPAEMIT_ForceDelete);
            mEmitter29C = NULL;
        }
        if (mEmitter2A0 != NULL) {
            mEmitter2A0->setStatus(JPAEMIT_ForceDelete);
            mEmitter2A0 = NULL;
        }
        mAlive = false;
    } else if (field_0x260 == 1) {
        getActorManager_801F856C()->spawnActor_801F9484(ACTOR_ENDM, mLayer_0x4, &mPos, 0, -1, -1);
        JGeometry::TVec3f pos(-100.0f, -100.0f, 0.0f);
        for (s32 i = 0; i < 4; i++) {
            fn_80230498(i, &pos, 0, 0xFF, -0x80, -0x80, true);
        }
    }
}

EnemyForEndingControl_804AD48C::~EnemyForEndingControl_804AD48C() {}
