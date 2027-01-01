#ifndef _GAME_A2D_AUDIENCE_H_
#define _GAME_A2D_AUDIENCE_H_

/*
 * AudienceHandle : ObjCollect<AudienceHandle> (RTTI: __vt__14AudienceHandle 804BE210,
 * slot 0 the dtor __dt__14AudienceHandleFv, the rest the slots of ObjCollect<AudienceHandle>).
 * A handle an owner embeds by value (KirbyWork audience, MineMgr::Mine, the BG gears, Lbl8033C7D8, ...). Layout
 * from its ctor __ct__14AudienceHandleFv and the inline copies its owners expand (BGA000_Pera::BGA000_Pera,
 * MineMgr::Mine::Mine): ObjCollect level, own vtable, track = -1; 0x14 (the next member of every owner starts at +0x14).
 * track / id from its play method AudienceHandle_Play (asserts "level < AudienceLevelMax", a2d_soundhandle.cpp): it
 * plays MemoryOffset_63[kind][level] unless that id is still playing on track, like SoundHandle's track / id.
 * C: the same POD layout.
 */

#include "types.h"
#include "game/objcollect.h"


extern "C++" {
struct AudienceHandle;
extern "C" s32 AudienceHandle_Play(AudienceHandle* handle, u32 kind, u32 level);   /* 1: started, 0: already playing / failed */
struct AudienceHandle : ObjCollect<AudienceHandle> {
    s32 track;              /* 0x0C ctor -1; the playing track handle (lbaudio_PlaySFXPanSurround), -1 = none */
    s32 id;                 /* 0x10 the sound id playing on track (AudienceHandle_Play compares it signed: cmpw) */
    AudienceHandle() : track(-1) {}
};                          /* 0x14 */
typedef struct AudienceHandle AudienceHandle;
}


#endif
