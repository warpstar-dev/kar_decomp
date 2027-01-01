#ifndef _GAME_A2D_EFFECT_H_
#define _GAME_A2D_EFFECT_H_

/*
 * EffectHandle (RTTI "EffectHandle" : ObjCollect<EffectHandle>, vtable 804BDF70; the base's vtable is
 * 804BDF2C): the a2d handle of one particle effect, 0x4C bytes (__destroy_arr(.., 0x4c, ..) of the
 * handle arrays). Every owner embeds it by value; its dtor stores the EffectHandle vtable, stops the
 * effect (EffectHandle_Stop(h, 0)), then stores the ObjCollect<EffectHandle> vtable and unlinks (slot +0x1C).
 *
 * Methods (from their bodies):
 *   EffectHandle_Clear  clear             (the resets below, without stopping)
 *   EffectHandle_Stop  stop(h, keep)     kill the generator (psKillFamily / psKillGeneratorByID on gen_id), then clear
 *   EffectHandle_Set  set(h, id, mode, attach, Vec3* pos, Quaternion* rot)
 *                  id -1: no effect; mode 1: generator attached to `attach` (x30); mode 2: follows the
 *                  pos/rot pointers (x24/x28); mode 3: fixed position copied into pos (x39 = 1)
 *   EffectHandle(const EffectHandle&)  copy ctor (EffectHandle::EffectHandle; clear, then set() again from the source's id / mode)
 * id 0x7531 is the "none" value every reset stores.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/objcollect.h"

struct EffectRearHide;

struct EffectHandle;

extern "C" {
/* set(): 1 when the effect runs (or id -1, the null effect), 0 when no generator could be made */
s32 EffectHandle_Set(struct EffectHandle* handle, s32 id, s32 mode, void* jobj, Vec3* pos, Quaternion* rot);
/* stop(): kill the generator, then clear (keep: a2d_effecthandle.cpp, its definer, spells it u8) */
void EffectHandle_Stop(struct EffectHandle* handle, u8 keep);
/* kill(): the generator half of stop() (gen 0x3C, gen_id 0x48), no reset */
void EffectHandle_Kill(struct EffectHandle* handle, u8 keep);
/* clear(): the resets of stop() without killing (id 0x7531) */
void EffectHandle_Clear(struct EffectHandle* h);
/* in mode 2 only: an offset that the effect update adds to the followed position (nonzero when it was taken) */
BOOL EffectHandle_SetOffset(struct EffectHandle* handle, Vec3* pos);
}


/* C++: the class as RTTI has it, EffectHandle : ObjCollect<EffectHandle>, with the inline ctor every
 * owner ctor expands (base ctor, own vtable, set(-1, 0, ...): the null effect). The dtor is out of line. */
struct EffectHandle : ObjCollect<EffectHandle> {
    EffectHandle() { EffectHandle_Set(this, -1, 0, 0, 0, 0); }
    EffectHandle(const EffectHandle& o);
    ~EffectHandle();
    s32 id;                 /* 0x0C effect id; 0x7531 = none, -1 = null effect */
    s32 mode;               /* 0x10 set() mode */
    s32 frame;                          /* 0x14: ++ each frame while the effect has an id (GameEffect::UpdateAllEffects) */
    Vec3 pos;               /* 0x18 mode 3: the fixed position; mode 2: offset from the followed one (EffectHandle_SetOffset) */
    Vec3* posp;             /* 0x24 mode 2: followed position */
    Quaternion* rotp;       /* 0x28 mode 2: followed rotation */
    Vec3* velp;             /* 0x2C a followed velocity (EffectHandle_SetVelPtr; its callers pass their work's vel):
                             * GameEffect_PtclFollowHandle steers the generator's particles by its x / z */
    s32 attach;             /* 0x30 mode 1: what the generator is attached to */
    u32 var_stopDelay;                /* 0x34 counted down each frame by the effect update (GameEffect::UpdateAllEffects, unsigned compare) */
    u8 var_autoStop;
    u8 var_posSet;                /* 0x39 1 once pos has a value; in mode 2 GameEffect::UpdateAllEffects then adds pos to *posp */
    u8 x3A[2];
    struct HSD_Generator* gen; /* 0x3C the particle generator (psCreateGeneratorOnJObj / psCreateGenerator) */
    void* hook;              /* 0x40 a hook the generator calls with this handle (EffectOptionRun: EffectOptionRun_Update) */
    void* hook_arg;              /* 0x44 the hook's argument (EffectOptionRun: the run itself; EffectOptionRun_Update reads it back) */
    u16 gen_id;             /* 0x48 the generator's id (gen + 0x1C); what stop() kills */
    u8 x4A[2];
};                          /* 0x4C */
/* the out-of-line ctor and dtor in C linkage, as a2d_kirbyoperate.cpp / a2d_gamemodeoperate.cpp define them: the element ctor / dtor that
 * __construct_array / __destroy_arr get for EffectHandle arrays */

/* SpraySubMgr (no vtable; structural name; see a2d_effectrun.h): a ring of ten EffectHandles fired at a rate.
 * Embedded in EffectRun (x208) and EffectOptionRun (x4). */
typedef struct SpraySubMgr {
    s32 last;               /* 0x00 ctor -1: the direction index fired last (the next one is drawn among the others) */
    s32 cur;                /* 0x04 ctor 0: the handle fired next (wraps at 10) */
    f32 accum;              /* 0x08 ctor 0.0f: one handle fired per whole unit */
    f32 rate;               /* 0x0C ctor 1.0f */
    f32 scale;              /* 0x10 ctor 1.0f: the fired effect's offset and size */
    EffectHandle items[10]; /* 0x14 */
    SpraySubMgr();
    SpraySubMgr(int);       /* the same; its argument carries the store of the owner's vtable pointer */
    ~SpraySubMgr();
} SpraySubMgr;              /* 0x30C */

/* EffectOptionRun (RTTI "EffectOptionRun", no bases; vtable __vt__15EffectOptionRun 804DBC54, slot 0 the dtor
 * __dt__15EffectOptionRunFv): the particle trail a KirbySpeedDown state runs (KirbySpeedDown.run). Layout
 * from the ctor __ct__14KirbySpeedDownFP9KirbyWorkPC3VecPC3Vec (KirbySpeedDown::KirbySpeedDown) expands, the dtor and EffectOptionRun_Reset / EffectOptionRun_Enable / EffectOptionRun_Update. The
 * vtable pointer follows the members (CW places it where the first virtual is declared). x4..x30F is the SpraySubMgr
 * (SpraySubMgr_Accumulate / SpraySubMgr_TakeUnit / SpraySubMgr_Fire take &spray; the dtor tests &spray before destroying the handle array in it). */
typedef struct EffectOptionRun {
    s32 kind;               /* 0x000 EffectOptionRun_Reset: 0x7531 (none); EffectOptionRun_Update sprays unless 0x7531 / 0x2A30 */
    SpraySubMgr spray;      /* 0x004 EffectOptionRun_Reset resets it (last -1, cur 0, accum 0.0f, rate / scale 1.0f); items
                             * __construct_array(.., 0x4C, 10) */
    EffectHandle updateHandle;          /* 0x310: its hook runs this effect's update every frame; no effect of its own (id -1) */
    class KirbyHandle* kirby; /* 0x35C the owner's Kirby (__ct__14KirbySpeedDownFP9KirbyWorkPC3VecPC3Vec: work->owner); EffectOptionRun_Update / EffectOptionRun_UpdateKind call its slots */
    struct HSD_JObj* joint;             /* 0x360: FL_JObj_FindJoint(work->ob0300, ..): the sprays start at its world position */
    EffectOptionRun(class KirbyHandle* k, struct HSD_JObj* j);  /* inline in KirbySpeedDown's ctor (tu_802FE890) */
    virtual ~EffectOptionRun() {}
} EffectOptionRun;          /* 0x368 */

/* ~EffectHandle expanded as one member level of an owner's inlined dtor (the owner's `&m != NULL` tests): own
 * vtable, stop(0), then the ObjCollect<EffectHandle> level, which unlinks through its +0x1C slot. */
#define A2D_DT_EFFECTHANDLE(m) (m).~EffectHandle();

extern "C" {
/* functions defined in the a2d files of this header's classes */
void EffectRearHide_SetTime(struct EffectRearHide* p, s32 time);
struct HSD_ImageDesc* GameEffect_GetMaskImage(void);   /* GameEffect's image sections 0, 2, 4, 3, 5 (GameEffect::images) */
struct HSD_ImageDesc* GameEffect_GetLoupeIndImage(void);
struct HSD_ImageDesc* GameEffect_GetRearHideIndImage(void);
struct HSD_ImageDesc* GameEffect_GetRearHideMaskImage(void);
struct HSD_ImageDesc* GameEffect_GetVoiceIndImage(void);
}

extern "C" {
/* functions on this header's classes */
void EffectOptionRun_Reset(EffectOptionRun* p);
void EffectOptionRun_Enable(EffectOptionRun* s);
void EffectOptionRun_UpdateKind(EffectOptionRun* s);
struct EffectHandle;
/* the generator's app SRT (psAddGeneratorAppSRT_begin when it has none yet): rotation, rotation from a basis, scale;
 * 0 when no app SRT could be made */
s32 EffectHandle_SetRotation(struct EffectHandle* s, const Quaternion* rot);
s32 EffectHandle_SetOrientation(struct EffectHandle* s, Vec3* back, Vec3* left, Vec3* up); /* the generator's rotation from that basis */
s32 EffectHandle_SetScale(struct EffectHandle* s, Vec3* scale);
char* GameEffect_GetImageName(u32 i);
struct HSD_ImageDesc* GameEffect_GetSlideBlurImage(void);   /* image section 6 */
void EffectOptionRun_UpdateKind(EffectOptionRun* s);
struct HSD_ImageDesc* GameEffect_GetIndImage(void);   /* image section 1 */
void EffectOptionRun_Update(EffectHandle* h);

}

/* a position as the plain 3-float struct (passed by value, copied word-wise) */
struct EffectPos {
    f32 x, y, z;
};

/* set(id, mode) at a position passed by value */
static inline void EffectSetAt(EffectHandle* h, s32 id, s32 mode, EffectPos pos)
{
    EffectHandle_Set(h, id, mode, 0, (Vec3*)&pos, 0);
}

extern "C" {
void EffectHandle_SetVelPtr(EffectHandle* p, Vec3* vel);
bool EffectHandle_IsActive(struct EffectHandle* handle);
}

#endif
