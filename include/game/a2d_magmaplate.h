#ifndef _GAME_A2D_MAGMAPLATE_H_
#define _GAME_A2D_MAGMAPLATE_H_

/*
 * The magma plates of the BG4000 (volcano) course. Class names from the RTTI / vtables:
 *   MagmaPlate          (__vt__10MagmaPlate; 0x1B0 bytes, its vptr after the members; ctor
 *                       __ct__10MagmaPlateFP8HSD_JObjP8HSD_JObjlPUsPUs in game/a2d_magmaplate.cpp)
 *   MagmaPlateContainer (__vt__19MagmaPlateContainer, its vptr after the members; ctor MagmaPlateContainer::MagmaPlateContainer, dtor
 *                       __dt__19MagmaPlateContainerFv): BG4000::magmaPlates (BG4000 + 0x04)
 * MagmaPlate itself is defined in game/a2d_effector.h (it embeds three effectors; that header includes this one);
 * here it is a forward declaration.
 * C++ only.
 */

#include "types.h"
#include "msl/vector_t.h"

struct MagmaPlate;

/* MagmaPlateContainer: layout from its ctor MagmaPlateContainer::MagmaPlateContainer (clears the vector and both counters, then `new`s a MagmaPlate
 * for each plate joint pair, passing &count and &total, and counts it in count) */
struct MagmaPlateContainer {
    Vector<MagmaPlate*> plates; /* 0x00 one per plate joint pair the ctor finds */
    u16 count;                  /* 0x0C the ctor's plate count (each MagmaPlate keeps &count) */
    u16 total;                  /* 0x0E 0 in the ctor (each MagmaPlate keeps &total); Reset clears it */
    void Update();              /* the MagmaPlate member of the same name on every plate */
    void Draw();
    void Reset();
    void Erupt();
    void SetRate(f32 rate);
    void OnGroundHit();
    MagmaPlateContainer(u8 load, struct FL_JObj* model, s32 n);
    virtual ~MagmaPlateContainer(); /* 0x10 the vptr, behind the members */
};                              /* 0x14 */

#endif
