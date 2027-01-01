#ifndef SYSDOLPHIN_BASELIB_PARTICLE_H
#define SYSDOLPHIN_BASELIB_PARTICLE_H

/*
 * Particle system entry points (sysdolphin particle.c / psappsrt.c).
 * The structures are in psstructs.h. The Melee names in the comments are the likely counterparts (same body shape).
 */

#include "types.h"
#include "sysdolphin/baselib/psstructs.h"

#ifdef __cplusplus
extern "C" {
#endif

void psKillAllParticle(void);                                   /* 0x8042B4AC */
struct HSD_Particle;
void psDeletePntJObjwithParticle(struct HSD_Particle* particle);                           /* 0x8042B7E4 */
void psKillFamily(u16 idnum, s32 linkNo);                    /* 0x8042B840: Melee psKillFamily */
void psKillGeneratorChild(HSD_Generator* gp);                        /* 0x8042B94C */
void psSetUserFunc(HSD_Generator* gp, HSD_PSUserFunc* userfunc); /* 0x8042BA60: gp->userfunc = userfunc (Melee psSetUserFunc) */
/* the particle interpreter's (psInterpretParticle) helpers */
HSD_Particle* psGenerateParticleID0(HSD_Particle** head, s32 linkNo, s32 bank, s32 id, s32 flgInterpret); /* 0x8042B350 */
void psGenerateParticle(s32 linkNo, s32 bank, s32 unused7, u32 kind, s32 texGroup, u8* list, s32 life, s32 palflag, f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz, f32 size, f32 grav, f32 fric, HSD_Generator* gp);
void psUpdateGeneratorFromJObj(HSD_Generator* gen);                       /* 0x8042BA68 */
u8* psReadFloat(u8* p, f32* out);                           /* 0x8042BBD8: reads a big-endian float from the command stream */
u8* psReadCount(u8* p, u16* out);                           /* 0x8042BC10 */
void psSpreadVelAroundGenVel(HSD_Particle* pp, f32 angle, f32 ax, f32 ay, f32 az); /* 0x8042BC40 */
void psSpreadVel(HSD_Particle* pp, f32 angle);              /* 0x8042C784 */
void psAimVelAtJObj(HSD_Particle* pp, HSD_JObj* jobj);         /* 0x8042C9FC: aims pp->vel at the joint, keeping its speed */
s32 applyForceJObj(HSD_Particle* pp, HSD_JObj* jobj, f32 force, f32 range); /* 0x8042CBA4: pulls pp->vel toward the joint; 1 once within range */
s32 psAddColorClamped(u8 old, f32 delta);                         /* 0x804300B4 */
void fn_psMtxSRT(Mtx m, Vec3* s, Quaternion* r, Vec3* t, Vec3* ss); /* 0x8043010C: HSD_MtxSRT */
void psSetGeneratorJObj(HSD_Generator* gp, HSD_JObj* jobj);        /* 0x8043012C: gp->jobj = jobj, with a reference */
HSD_Particle* psGetNextParticle(HSD_Particle* pp);                /* 0x80430190: returns pp->next */
f32 psinterpret_cos(f32 x);                                     /* 0x8042BEDC */
f32 psinterpret_sin(f32 x);                                     /* 0x8042C338 */
void psInterpretParticles(u32 mask);                                 /* 0x80430198 */
void psInitParticle(int arg);                                  /* 0x8042AD44 */
void psInitGenerator(s32 n);                                    /* 0x80430298 */
void psKillGeneratorByID(u16 id);                                   /* 0x80430394 */
void psKillAllGenerator(void);                                     /* 0x8043051C */
void psUpdateGenerators(u32 mask);                                 /* 0x804324EC */
HSD_Generator* psCreateGeneratorOnJObj(s32 linkNo, s32 bank, s32 gfx_id, void* jobj); /* 0x804328A0 */
HSD_Generator* psCreateGenerator(s32 linkNo, s32 bank, s32 idx);  /* 0x8043294C */
HSD_Generator* psCreateGeneratorAtJObj(s32 linkNo, s32 bank, s32 gfx_id, HSD_JObj* jobj); /* 0x80433098 */
void calcTornadoLastPos(HSD_Particle* pp, f32* x, f32* y, f32* z); /* 0x804333D4 */
HSD_psAppSRT* psAddGeneratorAppSRT_begin(HSD_Generator* gp, s32 status);  /* 0x80437CD8: allocates gp->appsrt */
void psRemoveAppSRT(void);
s32 psInitAppSRT(s32 num, u32 size);
int psRemoveParticleAppSRT(HSD_Particle* pp);               /* 0x80437F2C: returns the remaining usedCount, -1 if none */
int psRemoveGeneratorSRT(HSD_Generator* gp);                         /* 0x80437FCC: the generator counterpart */

/* Particle data banks (psInitDataBankLoad); Melee names/types, 64 banks in KAR. */
extern u32* var_psRefArray[64];        /* 0x8058C208: the bank's ref data (Melee hsd_804D0948) */
extern int psNumTexGroup[64];                      /* 0x8058C308: number of tex groups */
extern HSD_PSTexGroup** psTexGroupArray[64];          /* 0x8058C408 */
extern HSD_PSFormGroup** psFormGroupArray[64];            /* 0x8058C508: form groups or NULL */
extern int psNumCmdList[64];                        /* 0x8058C608: number of cmd lists */
extern HSD_PSCmdList** psCmdListArray[64]; /* 0x8058C708: cmd lists (Melee ptclref_804D0E5C) */
extern HSD_JObj* psPointJObj[256];                    /* 0x8058C808: point jobjs (Melee: 8) */
extern int (**psCallback)(HSD_Particle* pp);          /* 0x805DE358 */
extern u16 numPeakAppSRT;                             /* 0x805DE35C */
extern u16 numPeakGenerators;                         /* 0x805DE35E */
extern u16 numPeakParticles;                          /* 0x805DE360 */
extern u16 numAppSRT;                                 /* 0x805DE362 */
extern u16 numGenerators;                             /* 0x805DE364 */
extern u16 numParticles;                              /* 0x805DE366 */
extern void (*var_psChildGeneratorCallback)(HSD_Generator* parent, HSD_Generator* child, s32 bank, s32 idx); /* 0x805DE36C: called after the interpreter spawns a child generator */

void psSetPointJObj(s32 index, HSD_JObj* jobj);
void psClearPointJObj(void);                                     /* 0x8042B77C */
HSD_Particle* psInterpretParticle(HSD_Particle* pp, HSD_Particle* prev); /* 0x8042CCE8: the particle interpreter */
s32 psAttachParticleAppSRT(HSD_Particle* pp, HSD_psAppSRT* srt); /* 0x80437DDC */
int psAttachGeneratorAppSRT(HSD_Generator* gp, HSD_psAppSRT* srt); /* 0x80437E18 */
int psSetParticleAppSRT(HSD_Particle* pp, HSD_psAppSRT* srt);       /* 0x80437E54: psAttachParticleAppSRT that replaces an attached srt */
int psSetGeneratorAppSRT(HSD_Generator* gp, HSD_psAppSRT* srt);      /* 0x80437EC0: the generator counterpart */
void psRemoveParticle(void);
void psSetPointJObjNodup(HSD_JObj* jobj, s32 index);
HSD_Particle* psGenerateParticle0(HSD_Particle** head, s32 linkNo, s32 bank, s32 unused6, s32 unused7, u32 kind, s32 texGroup, u8* list, s32 life, f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz, f32 size, f32 grav, f32 fric, s32 palflag, HSD_Generator* gp, s32 flgInterpret);
void psInitDataBank(s32 bank, s32* cmdBank, s32* texBank, void* ref, s32* formBank);
void psInitDataBankLoad(s32 bank, s32* cmdBank, s32* texBank, void* ref, s32* formBank);
void psInitDataBankLocate(s32* cmdBank, s32* texBank, s32* formBank);

#ifdef __cplusplus
}
#endif

#endif
