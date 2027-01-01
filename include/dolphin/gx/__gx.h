#ifndef _DOLPHIN_GX___GX_H_
#define _DOLPHIN_GX___GX_H_

/* GX library private header (__gx.h): FIFO write macros, register field helpers and the GX state block __GXData_struct
 * (gx). Shared by the src/lib GX units. */

#include "types.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXEnum.h"

typedef u8 GXBool;
typedef void (*GXDrawSyncCallback)(u16 token); /* SDK GXManage.h */
typedef void (*GXDrawDoneCallback)(void);
GXDrawSyncCallback GXSetDrawSyncCallback(GXDrawSyncCallback cb);
GXDrawDoneCallback GXSetDrawDoneCallback(GXDrawDoneCallback cb);
typedef void (*GXBreakPtCallback)(void);   /* SDK GXManage.h */
GXBreakPtCallback GXSetBreakPtCallback(GXBreakPtCallback cb);
void GXSetGPMetric(GXPerf0 perf0, GXPerf1 perf1); /* SDK GXPerf.h */

#define GX_WRITE_U8(ub) GXWGFifo.u8 = (u8)(ub)
#define GX_WRITE_U16(us) GXWGFifo.u16 = (u16)(us)
#define GX_WRITE_U32(ui) GXWGFifo.u32 = (u32)(ui)
#define GX_WRITE_F32(f) GXWGFifo.f32 = (f32)(f);

#define GX_WRITE_XF_REG(addr, value) \
    do { \
        GX_WRITE_U8(0x10); \
        GX_WRITE_U32(0x1000 + (addr)); \
        GX_WRITE_U32(value); \
    } while (0)

#define GX_WRITE_XF_REG_2(addr, value) \
    do { \
        GX_WRITE_U32(value); \
    } while (0)

#define GX_WRITE_XF_REG_F(addr, value) \
    do { \
        GX_WRITE_F32(value); \
    } while (0)

#define GX_WRITE_RAS_REG(value) \
    do { \
        GX_WRITE_U8(0x61); \
        GX_WRITE_U32(value); \
    } while (0)

#define GX_WRITE_SOME_REG2(a, b, c, addr) \
    do { \
        long regAddr; \
        GX_WRITE_U8(a); \
        GX_WRITE_U8(b); \
        GX_WRITE_U32(c); \
        regAddr = addr; \
        if (regAddr >= 0 && regAddr < 4) { \
            gx->indexBase[regAddr] = c; \
        } \
    } while (0)
#define GX_WRITE_SOME_REG3(a, b, c, addr) \
    do { \
        long regAddr; \
        GX_WRITE_U8(a); \
        GX_WRITE_U8(b); \
        GX_WRITE_U32(c); \
        regAddr = addr; \
        if (regAddr >= 0 && regAddr < 4) { \
            gx->indexStride[regAddr] = c; \
        } \
    } while (0)
#define GX_WRITE_SOME_REG4(a, b, c, addr) \
    do { \
        long regAddr; \
        GX_WRITE_U8(a); \
        GX_WRITE_U8(b); \
        GX_WRITE_U32(c); \
        regAddr = addr; \
    } while (0)

#define GET_REG_FIELD(reg, size, shift) \
    ((int)((reg) >> (shift)) & ((1 << (size)) - 1))

/* The SDK's register-field setter asserts the value's range (mp4 GXPriv.h); release builds keep the assert as an empty
 * expression statement. It generates no code but counts for the auto-inliner: without it __SetSURegs got inlined into
 * __GXSetSUTexRegs once GXTexture.c was one TU. */
#ifndef ASSERTMSGLINE
#define ASSERTMSGLINE(line, cond, msg) (void) 0
#endif

#define SET_REG_FIELD(line, reg, size, shift, val) \
    do { \
        ASSERTMSGLINE(line, ((u32)(val) & ~((1 << (size)) - 1)) == 0, "GX Internal: Register field out of range"); \
        (reg) = ((u32)(reg) & ~(((1 << (size)) - 1) << (shift))) | \
                ((u32)(val) << (shift)); \
    } while (0)

struct __GXData_struct {
    u16 vNumNot;                /* 0x0 */
    u16 bpSentNot;              /* 0x2 */
    u16 vNum;                   /* 0x4 */
    u16 vLim;                   /* 0x6 */
    u32 cpEnable;               /* 0x8 */
    u32 cpStatus;               /* 0xC */
    u32 cpClr;                  /* 0x10 */
    u32 vcdLo;                  /* 0x14 */
    u32 vcdHi;                  /* 0x18 */
    u32 vatA[8];                /* 0x1C */
    u32 vatB[8];                /* 0x3C */
    u32 vatC[8];                /* 0x5C */
    u32 lpSize;                 /* 0x7C */
    u32 matIdxA;                /* 0x80 */
    u32 matIdxB;                /* 0x84 */
    u32 indexBase[4];           /* 0x88 */
    u32 indexStride[4];         /* 0x98 */
    u32 ambColor[2];            /* 0xA8 */
    u32 matColor[2];            /* 0xB0 */
    u32 suTs0[8];               /* 0xB8 */
    u32 suTs1[8];               /* 0xD8 */
    u32 suScis0;                /* 0xF8 */
    u32 suScis1;                /* 0xFC */
    u32 tref[8];                /* 0x100 */
    u32 iref;                   /* 0x120 */
    u32 bpMask;                 /* 0x124 */
    u32 IndTexScale0;           /* 0x128 */
    u32 IndTexScale1;           /* 0x12C */
    u32 tevc[16];               /* 0x130 */
    u32 teva[16];               /* 0x170 */
    u32 tevKsel[8];             /* 0x1B0 */
    u32 cmode0;                 /* 0x1D0 */
    u32 cmode1;                 /* 0x1D4 */
    u32 zmode;                  /* 0x1D8 */
    u32 peCtrl;                 /* 0x1DC */
    u32 cpDispSrc;              /* 0x1E0 */
    u32 cpDispSize;             /* 0x1E4 */
    u32 cpDispStride;           /* 0x1E8 */
    u32 cpDisp;                 /* 0x1EC */
    u32 cpTexSrc;               /* 0x1F0 */
    u32 cpTexSize;              /* 0x1F4 */
    u32 cpTexStride;            /* 0x1F8 */
    u32 cpTex;                  /* 0x1FC */
    u8 cpTexZ;                  /* 0x200 */
    u32 genMode;                /* 0x204 */
    GXTexRegion TexRegions[8];  /* 0x208 */
    GXTexRegion TexRegionsCI[4]; /* 0x288 */
    u32 nextTexRgn;             /* 0x2C8 */
    u32 nextTexRgnCI;           /* 0x2CC */
    GXTlutRegion TlutRegions[20]; /* 0x2D0 */
    GXTexRegion* (*texRegionCallback)(GXTexObj*, u32); /* 0x410 */
    GXTlutRegion* (*tlutRegionCallback)(u32); /* 0x414 */
    u32 nrmType;                /* 0x418 */
    u8 hasNrms;                 /* 0x41C */
    u8 hasBiNrms;               /* 0x41D */
    u32 projType;               /* 0x420 */
    f32 projMtx[6];             /* 0x424 */
    f32 vpLeft;                 /* 0x43C */
    f32 vpTop;                  /* 0x440 */
    f32 vpWd;                   /* 0x444 */
    f32 vpHt;                   /* 0x448 */
    f32 vpNearz;                /* 0x44C */
    f32 vpFarz;                 /* 0x450 */
    u8 fgRange;                 /* 0x454 */
    f32 fgSideX;                /* 0x458 */
    u32 tImage0[8];             /* 0x45C */
    u32 tMode0[8];              /* 0x47C */
    u32 texmapId[16];           /* 0x49C */
    u32 tcsManEnab;             /* 0x4DC */
    u32 tevTcEnab;              /* 0x4E0 */
    u32 perf0;                  /* 0x4E4 */
    u32 perf1;                  /* 0x4E8 */
    u32 perfSel;                /* 0x4EC */
    u8 inDispList;              /* 0x4F0 */
    u8 dlSaveContext;           /* 0x4F1 */
    u8 abtWaitPECopy;           /* 0x4F2 */
    u8 dirtyVAT;                /* 0x4F3 */
    u32 dirtyState;             /* 0x4F4 */
};


typedef struct __GXData_struct GXData;   /* the name the GX units use */

extern struct __GXData_struct* const gx;
extern u16* __memReg;
extern u16* __peReg;
extern u16* __cpReg;
extern u32* __piReg;

/* the GX object internals (GXTexture.c / GXInitTlutRegion: __GXTexObjInt etc.) */
typedef struct __GXTexObjInt_struct {
    u32 mode0;
    u32 mode1;
    u32 image0;
    u32 image3;
    void* userData;
    int fmt;
    u32 tlutName;
    u16 loadCnt;
    u8 loadFmt;
    u8 flags;
} __GXTexObjInt;

typedef struct __GXTexRegionInt_struct {
    u32 image1;
    u32 image2;
    u16 sizeEven;
    u16 sizeOdd;
    u8 is32bMipmap;
    u8 isCached;
} __GXTexRegionInt;

typedef struct __GXTlutObjInt_struct {
    u32 tlut;
    u32 loadTlut0;
    u16 numEntries;
} __GXTlutObjInt;

typedef struct __GXTlutRegionInt_struct {
    u32 loadTlut1;
    __GXTlutObjInt tlutObj;
} __GXTlutRegionInt;

/* the internal light object behind GXLightObj (GXLight units). */
typedef struct __GXLightObjInt_struct {
    u32 reserved[3];
    u32 Color;
    f32 a[3];
    f32 k[3];
    f32 lpos[3];
    f32 ldir[3];
} GXLightObjInt;

/* SDK GXTexture.h: the texture / TLUT region allocators GXInit.c installs (GXTexture.c) */
typedef GXTexRegion* (*GXTexRegionCallback)(GXTexObj* t_obj, u32 mapID);
typedef GXTlutRegion* (*GXTlutRegionCallback)(u32 idx);
GXTexRegionCallback GXSetTexRegionCallback(GXTexRegionCallback texRegionCallback);
GXTlutRegionCallback GXSetTlutRegionCallback(GXTlutRegionCallback tlutRegionCallback);


#endif
