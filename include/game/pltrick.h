#ifndef _GAME_PLTRICK_H_
#define _GAME_PLTRICK_H_

/*
 * pltrick (0x80231B88-0x80231BDC; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HitAtkRec* plTrickGetAtkRec(s32 player); /* player i's rider atk_rec */

struct HitAtkRec;
u16 plIncrementAttackSerial(void);
s32 plCountDamagedRivals(s32 i);
void Machine_StoreAttacker(s32 port, s32 b, struct HitAtkRec* c, struct HitAtkRec* d);
struct Ent;
struct HitAtkRec;
void PreloadEntry_SetRiderKind(struct Ent* p, s32 i, s32 rider_kind);
void PreloadEntry_SetVcKind(struct Ent* p, s32 i, s32 v);
void PreloadEntry_SetMachineKind(struct Ent* p, s32 i, s32 v);
void PreloadEntry_SetWalkMotion(struct Ent* p, s32 i, s32 walk_motion);
void PreloadEntry_InitAll(struct Ent* p);
void Preload_ClearEntries(void);
void Preload_LoadEntries(void);
struct EntSet;
void Preload_CommitEntries(struct EntSet* src);
struct HSD_GObj;
void plRecordEnemyDefeat(s32 a, struct HitAtkRec* b, struct HSD_GObj* o);

#endif
