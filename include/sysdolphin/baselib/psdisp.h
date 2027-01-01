#ifndef SYSDOLPHIN_BASELIB_PSDISP_H
#define SYSDOLPHIN_BASELIB_PSDISP_H

/*
 * psdisp (0x80433240-0x80436D4C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/fog.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A Mtx as a struct, so psDispParticles copies its billboard matrix by assignment (Melee psdisp.c). */
typedef struct psdisp_Mtx {
    Mtx mtx;
} psdisp_Mtx;

/* The 2-byte header of a trail strip in psDispSubMakePolygon's texform data: the GX primitive and its vertex count. */
typedef struct TrailStripHdr {
    u8 kind;
    u8 count;
} TrailStripHdr;

/* A vertex of the strip: its texture coordinates, which also place it (0.5, 0.5 is the particle's centre). */
typedef struct TrailStripVtx {
    f32 u;
    f32 v;
} TrailStripVtx;

struct HSD_Particle;
struct HSD_Particle;
void psSetFog(struct HSD_Fog* fog);
void psRemoveFog(void);
f32 psdisp_cos(f32 x);
f32 psdisp_sin(f32 x);
void psCalcTornadoLastPosAppSRT(struct HSD_Particle* pp, f32* x, f32* y, f32* z);
struct HSD_Particle* psDispSubPointTrail(struct HSD_Particle* pp);
void psDispSubAPPSRTPoint(struct HSD_Particle* pp);
void psDispParticles(u32 target_link, u32 sw);
void psDispSub(struct HSD_Particle* pp, u8* texform);
void psDispSubAppSRT(struct HSD_Particle* pp, u8* texform);
void psDispSubMakePolygon(struct HSD_Particle* pp, u8* p, f32 curX, f32 curY, f32 curZ, f32 prevX, f32 prevY, f32 prevZ,
                 f32 rightX, f32 rightY, f32 rightZ, f32 upX, f32 upY, f32 upZ);
/* Melee psdisp.c's static setupTevReg / setupChanReg; KAR has them out of line at the end of psdisp.c (they read
 * psdisp.c's prevColor* / prevChan* statics) */
void setupTevReg(struct HSD_Particle* pp);
void setupChanReg(struct HSD_Particle* pp);

#ifdef __cplusplus
}
#endif

#endif
