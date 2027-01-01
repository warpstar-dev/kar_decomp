#ifndef GAME_EFGLOBAL_H
#define GAME_EFGLOBAL_H

/*
 * The effect system's global block efGlobal (efGlobal, .bss). Names from HAL's assert strings:
 * effect.c:658 `efGlobal.effect_top[key]==ep` (0xC0, the per-hash effect lists) and
 * eflib.c:320 `(efGlobal.ps_link_used & flag)` (0x240); the rest keep the names the views
 * used (counter, cur, group_count, tbl) or xNNN offset names. Scalar and pointer types are the ones
 * the matching loads/stores need: rebuild and compare every includer before changing one.
 * The head is three HSD_ObjAllocData pools (efInitObjAllocs inits them: 0x98 x 0x100, 0x68 x 0x200, 0x68 x 0x40). EfObj
 * (the effect instance, `ep`, 0x68 bytes).
 */

#include "types.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "dolphin/mtxtypes.h"

typedef struct EfObj EfObj;
struct HSD_JObj;
struct HSD_Generator;
struct HSD_GObj;
struct HSD_GObjProc;
struct HSD_CObj;
struct HSD_Joint;
struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;

/*
 * One effect instance (effect.c `ep`), allocated from efGlobal.obj_alloc (alt_alloc = 0) or alt_obj_alloc (alt_alloc =
 * 1) and kept in the hash list efGlobal.effect_top[id % 32] (`before->next==ep`, effect.c:653).
 * group: eflib.c:235 `group!=EfGroup_None` (efDestroyGroup(group) kills every ep of that group) and
 * effect.c:970 (efGlobal.tbl[group]); jobj/jobj_no: the particle JObj and its slot, handed to the
 * particle library's JObj table (psSetPointJObj(slot, jobj)) by efcallback.c's generator callback;
 * ref_count: children whose parent is this ep (efSetParent ++, efUnrefObj --; refs/kar_wj
 * EffectEntry.reference_count). The rest keep offset names.
 */
struct EfObj {
    /* 0x00 */ EfObj* next;
    /* 0x04 */ EfObj* parent;
    /* 0x08 */ struct HSD_GObj* owner; /* the GObj that requested the effect (efRequest's owner argument, stored on every ep it spawned) */
    /* 0x0C */ s32 xC;
    /* 0x10 */ u64 id;
    /* 0x18 */ s32 kind; /* the effect kind (efrequest.c "(kind=%d)"; -1 until efCreatePtclObj / efCreateModelObj set it) */
    /* 0x1C */ s32 group;
    /* 0x20 */ struct HSD_JObj* jobj;
    /* 0x24 */ u8 jobj_no;
    /* 0x25 */ u8 alt_alloc : 1;        /* from efGlobal.alt_obj_alloc */
    u8 no_fog : 1;                      /* drawn by efDrawModelsNoFog, skipped by efDrawModels */
    u8 is_model : 1;                    /* a model GObj (u.gobj), not a particle generator (u.gen) */
    u8 var_anim_held : 1;               /* efHoldAnimByKey: the anim proc does not step it */
    u8 b0F : 4;
    /* 0x26 */ u16 ref_count;
    /* 0x28 */ s16 ply; /* the owner's player index (efRequest -> efSetPly; 5 = none) */
    u8 pad2A[2];
    /* 0x2C */ u8 c80 : 1; /* vel set (efSetVel) */
    u8 c40 : 1;            /* fric set */
    u8 c20 : 1;            /* vel2 / fric2 set (efSetSecondVel) */
    u8 c1F : 5;
    u8 pad2D[3];
    /* 0x30 */ Vec3 vel;  /* copied into every particle's vel by efPtclOnCreate (efcallback.c) */
    /* 0x3C */ Vec3 vel2; /* the particles' vel2 (efPtclOnCreate, while c20; efSetSecondVel sets it) */
    /* 0x48 */ f32 fric;  /* -> the particle's fric */
    /* 0x4C */ f32 fric2; /* the particles' fric2 (efPtclOnCreate, while c20) */
    /* 0x50 */ void* x50;
    /* 0x54 */ void (*on_child)(EfObj*, s32);    /* called with the new child ep and its kind when this ep's generator
                                                  * spawns a sub-generator (efOnChildGenerator, the particle
                                                  * library's child hook) */
    /* 0x58 */ void (*on_destroy)(EfObj*, EfObj*); /* called first by effect_DestroyEntry(ep, prev) */
    /* 0x5C: HAL's `u` (efcontrol.c asserts "ep->u.gen.gp") */
    union {
        struct {
            struct HSD_Generator* gp; /* is_model clear: the particle generator (efFindObjByGenerator finds the ep by it; idnum at +0x1C) */
        } gen;
        struct HSD_GObj* gobj;     /* is_model set: a model GObj (effect_DestroyEntry frees it with HSD_GObjFree) */
    } u;
    union {                       /* 0x60 */
        u32 quake_src;            /* is_model set: the model's joint quake source (efRequest: lbQuakeCreateJointSrc; efSetQuakeScale /
                                   * efSetQuakePos scale / move it, effect_DestroyEntry frees it with lbQuakeFreeSrc) */
        struct HSD_GObj* user_gobj; /* is_model clear: the efcontrol GObj of a particle effect (efControlSetup creates it with
                                   * efCreateUserGObj, efOnGeneratorEnd frees it when the generator dies) */
    };
};

/*
 * The user data of a model effect's GObj (HAL `eup`: efrequest2.c:0x24C asserts "eup"; 0x98 bytes from
 * efGlobal.gobj_data_alloc), set up by efInitUser(eup, kind, gobj) when efCreateUserGObj creates the GObj;
 * efModelCreateGObj stores the ep. proc: the anim GObjProc efModelSetEndMode installs (HSD_GObj_SetupProc) and removes;
 * flags (EffectModel_AttachToJObj): 1/2/4 follow jobj's translate/rotate/scale (efUpdateFollowJObj), 0x10/0x20 follow cobj's
 * eye position / eye and up vectors (efUpdateFollowCObj), 0x100 add ofs (efSetOffset); scale: the request scale
 * (efSetScale; "effect request scale is zero. (kind=%d)" in efUpdateFollowJObj); var_fog: drawn by the effect render
 * passes efDrawModels / efDrawModelsNoFog (with only / except). 0x50..0x8F is per-kind work.
 */
typedef struct EfUser {
    /* 0x00 */ struct HSD_GObj* gobj;
    /* 0x04 */ s32 kind;
    /* 0x08 */ EfObj* ep;
    /* 0x0C */ s32 anim_index; /* the model's current animation (animjoint[anim_index] .., efModelReqAnimByFlags /
                                * efReqAnim; -1 from effect.c); the per-kind procs (efcontrol.c) switch on it */
    /* 0x10 */ struct HSD_GObjProc* anim_proc; /* the anim proc efModelReqAnimByFlags installs (efModelAnimProc) */
    /* 0x14 */ struct HSD_GObjProc* proc;
    /* 0x18 */ u8 b80 : 1;
    u8 var_fog : 1;
    u8 kill_at_end : 1;     /* the anim's end calls efKillByKey instead of efDestroyByKey */
    u8 b1F : 5;
    u8 pad19;
    /* 0x1A */ u16 end_timer;  /* frames since efModelSetEndMode(mode 1) started the end timer (0 there);
                              * efModelEndTimerProc counts it up and removes the effect once it reaches end_frames */
    /* 0x1C */ u16 end_frames; /* efModelSetEndMode's frame count for mode 1 */
    /* 0x1E */ u16 flags;
    /* 0x20 */ struct HSD_JObj* jobj;
    /* 0x24 */ struct HSD_CObj* cobj;
    /* 0x28 */ Vec3 ofs;
    /* 0x34 */ f32 scale;
    u8 pad38[0x48 - 0x38];
    /* 0x48 */ struct HSD_CObj* only;   /* drawn only through this CObj (efDrawModels / efDrawModelsNoFog vs HSD_CObjGetCurrent) */
    /* 0x4C */ struct HSD_CObj* except; /* never drawn through this CObj */
    /* 0x50 */ union {
        u8 work[0x90 - 0x50];
        struct {
            s16 x50;                   /* efSuikomi_Init sets it to 6; no reader found */
        } suikomi;
        struct {                       /* the Plasma ability's spark model (rdkirbyplasmaeffect.c) */
            s32 anim;                  /* 0x50: the playing anim (efReqAnim idx 0..5; -1 from rdKirbyCopyPlasma_InitEffect) */
            s32 var_idle_played;                   /* 0x54: set once anim 0 has played while charging (rdKirbyCopyPlasma_EffectProc) */
        } plasma;
        struct {                       /* efPlasmaCharge_Think: requests effect 0x2714 on jobj every `interval` frames */
            s16 level;                 /* 0x50: +1 per frame up to 100 */
            s16 timer;                 /* 0x52: interval = 12 - 12 * level / 100 */
        } spawn;
        struct {                       /* model fade (efcontrol.c) */
            f32 alpha;                 /* 0x50: 1.0 at start (efChargeFade_Init / fn_efCopybombCam_Init / efOnpucam_Init); efCopybombCam_SetFadeAlpha /
                                          efOnpucam_SetFadeAlpha copy it into every DObj material's alpha of `joint`;
                                          efChargeFade_Think eases it toward plGetCharge(ep->ply) by 0.03 per frame */
            struct HSD_JObj* joint;    /* 0x54: GObj_GetJObjAtIndex(g, 1) (efChargeFade_Init: index 0) */
            struct HSD_JObj* joint2;   /* 0x58: efChargeFade_Init: GObj_GetJObjAtIndex(g, 1), scale.y 0.5 */
        } fade;
        Vec3 drift;                    /* efStarshotbroken_Init / efAirwallhit_Init: from the request args; efStarshotbroken_Think /
                                          efAirwallhit_Think add it to the jobj translate each frame and damp it */
        struct {                       /* efMove_Init sets it from the request args, efMove_Think moves it */
            Vec3 pos;                  /* 0x50: += vel each frame */
            Vec3 front;                /* 0x5C: JObj_SetOrientationMtx forward (z) axis */
            Vec3 vel;                  /* 0x68: * 0.9 each frame */
            Vec3 up;                   /* 0x74: JObj_SetOrientationMtx up (y) axis */
        } move;
        struct {                       /* the wn bomb / time bomb blast model (wnbomb.c / wntimebomb.c) and the meteo landing effect (emMeteoLandEffect_OnCreate) */
            struct HSD_JObj* joint;    /* 0x50: GObj_GetJObjAtIndex(model, 4) (wnBomb_BlastEffectCallback / wnTimeBomb_BlastEffectCallback); wnBomb_BlastEffectThink /
                                          wnTimeBomb_BlastEffectThink scale it by 2 * the owner WnWork's kind_tail blast_scale */
        } blast;
        s32 timer;                     /* efStationfireStart_Init zeroes it; efStationfireStart_Think requests effect
                                          0x27A2 when it runs out and restarts it at 30; the finish effect counts 300
                                          frames down to its end (fn_vcFinishEffect_OnCreate /
                                          fn_vcFinishEffect_Think) */
    };
    /* 0x90 */ void* x90; /* freed (HSD_Free) by efFreeUser, the user data's free callback */
    u8 pad94[4];
} EfUser; /* size 0x98 */

/*
 * A model effect kind's data (efanime.c asserts "model"): efGetModelData(kind) returns it from
 * efGlobal.kind_tbl[kind / 10000 - 0x18][kind % 10000] (8-byte entries, this pointer first).
 * joint: loaded by HSD_JObjLoadJoint (efLoadModelJoint); the anim arrays are indexed by the anim number
 * efModelReqAnimByFlags starts and handed to efJObjAddAnimAll (the JObj tree AddAnim walk).
 */
typedef struct EfModel {
    /* 0x0 */ struct HSD_Joint* joint;
    /* 0x4 */ struct HSD_AnimJoint** animjoint;
    /* 0x8 */ struct HSD_MatAnimJoint** matanim_joint;
    /* 0xC */ struct HSD_ShapeAnimJoint** shapeanim_joint;
} EfModel;

/* One effect group (efGlobal.tbl[group], 8 bytes). */
typedef struct EfEntry {
    /* 0x0 */ u8 used : 1;              /* the slot is taken */
    u8 var_hidden : 1;                  /* the group's models are skipped by both model passes */
    u8 rest : 6;
    u8 pad1;
    /* 0x2 */ s16 linkNo; /* the group's particle link (allocated from ps_link_used; the generators' linkNo) */
    /* 0x4 */ struct HSD_CObj* only; /* the group's particles are drawn only through this CObj: the draw passes efDrawPtcl /
                                * efDrawMenuPtcl / efDrawEndingPtcl mask out linkNo under any other (as EfUser.only); 0
                                * from efAllocGroup */
} EfEntry;

/* effect groups (effect.c / eflib.c / efrequest.c asserts): the fixed ones, then the ones efAllocGroup hands out */
#define EfGroup_None -1
#define EfGroup_Max 0x206
#define Ef_Group_Auto_Num 0x200

typedef struct EfGlobal {
    /* 0x000 */ HSD_ObjAllocData gobj_data_alloc; /* 0x98-byte effect GObj user data, limit 0x100 (efAllocUser; efCreateUserGObj attaches it) */
    /* 0x02C */ HSD_ObjAllocData obj_alloc;     /* EfObj (0x68), limit 0x200 */
    /* 0x058 */ HSD_ObjAllocData alt_obj_alloc; /* EfObj with alt_alloc set (efAllocObj(alt)), limit 0x40 */
    /* 0x084 */ void* kind_tbl[13]; /* effect data of kinds 0x18..0x24 (id / 10000), kind_tbl[kind - 0x18] (efInstallModelData/efGetModelData) */
    /* 0x0B8 */ struct HSD_GObj* cur_gobj; /* the model effect GObj whose proc runs (efModelAnimProc / efModelEndTimerProc / efModelEndAnimProc set it around it) */
    /* 0x0BC */ u32 counter;
    /* 0x0C0 */ EfObj* effect_top[32];
    /* 0x140 */ EfObj* cur[32];
    /* 0x1C0 */ s32 count[32];
    /* 0x240 */ u32 ps_link_used;
    /* 0x244 */ u32 dispLinkMask; /* the particle links the draw passes show (efDrawPtcl / efDrawMenuPtcl / efDrawEndingPtcl pass it,
                                   * minus groups bound to another CObj, to psDispParticles); -1 from efInitObjAllocs, efShowGroupLink adds a
                                   * group's link */
    /* 0x248 */ s16 group_count; /* allocated auto groups (eflib.c alloc ++ / free --; the effect debug menu prints it as "gr%d") */
    /* 0x24A */ s16 group_ix; /* last group index handed out (eflib.c:347 `ix!=efGlobal.group_ix`) */
    /* 0x24C */ EfEntry* tbl;
    /* 0x250 */ s32 cur_group; /* the group effects spawned now join (efSetCurrentGroup / efClearCurrentGroup) */
    /* 0x254 */ struct HSD_GObj* assemblyGObj; /* efCreateAssemblyGObj's GObj (GX link efDrawAssemblyPtcl, proc efProcPtclAssembly); while it exists efGetGroupLinkNo gives every group link 1 */
    /* 0x258 */ s32 ptclHidden;  /* the particle draw passes return while set (efSetPtclHidden; the effect debug menu cycles it) */
    /* 0x25C */ s32 modelHidden; /* efDrawModels / efDrawModelsNoFog return while set (efSetModelHidden, debug menu) */
    /* 0x260 */ s32 x260;
    u8 pad264[4];
} EfGlobal; /* size 0x268 */

extern EfGlobal efGlobal; /* efGlobal */
/* the user funcs every effect particle generator gets (psSetUserFunc: the generator spawners and the child-generator hook) */
extern struct HSD_PSUserFunc efPtclUserFunc;

void efFreeUser(void* user_data); /* the effect GObj's user-data remove callback (GObj_InitUserData) */

#endif
