#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/video.h"
#include "sysdolphin/baselib/initialize.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/vi.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/id.h"
#include "dolphin/gx/GXStruct.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/objalloc.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/robj.h"
#include "sysdolphin/baselib/fobj.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "msl/stdarg.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/shadow.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/list.h"
#include "sysdolphin/baselib/random.h"

static void* FrameBuffer[HSD_VI_XFB_MAX];
extern HSD_MemReport memReport; /* defined at the end: the compiler lays it out behind FrameBuffer, though the first function uses it first */

static s32 current_heap = -1;
static GXRenderModeObj* rmode = &GXNtsc480IntDf;
static s32 current_z_fmt = 2; /* GX_ZC_MID */
static u32 iparam_fifo_size = 0x40000;
static s32 iparam_xfb_max_num = 2;
GXColor var_initLightColor = { 0 };

/* the .sbss statics, last address first (the compiler lays .sbss out last-declared first); Melee initialize.c names where it has the object */
static s32 current_render_pass;
static s32 HSD_CacheInvalidateFlags;
static s32 shown;
static s32 iparam_memory_callbacks;
static s32 HSD_HeapMaxSize;
static s32 init_done;
static s32 current_pix_fmt;
static void* DefaultFifoObj;
static u32 HSD_FillHeapPattern;
static s32 HSD_FillHeapEnabled;
static u32 hsd_heap_next_arena_hi;
static u32 hsd_heap_next_arena_lo;
static u32 HSD_HeapHi;
static u32 HSD_HeapLo;

#define OSRoundUp32B(x) (((u32) (x) + 32 - 1) & ~(32 - 1))

#define OSRoundDown32B(x) (((u32) (x)) & ~(32 - 1))

static inline void HSD_GXSetFifoObj(void* fifo)
{
    DefaultFifoObj = fifo;
    memReport.gxfifo = iparam_fifo_size;
}

static void HSD_GXInit(void);
static void HSD_ObjInit(void);
void HSD_InitComponent(void)
{
    DVDInit();
    HSD_AllocateXFB(iparam_xfb_max_num, rmode);
    {
        void* fifo = HSD_AllocateFifo(iparam_fifo_size);
        HSD_GXSetFifoObj(GXInit(fifo, iparam_fifo_size));
    }
    HSD_OSInit();
    {
        HSD_VIStatus vi_status;
        GXColor black = { 0, 0, 0, 0 };

        vi_status.rmode = *rmode;
        vi_status.black = TRUE;
        vi_status.vf = TRUE;
        vi_status.gamma = 0;
        vi_status.clear_clr = black;
        vi_status.clear_z = 0xFFFFFF;
        vi_status.update_clr = TRUE;
        vi_status.update_alpha = TRUE;
        vi_status.update_z = TRUE;

        HSD_VIInit(&vi_status, FrameBuffer[0], FrameBuffer[1], FrameBuffer[2]);
    }

    HSD_GXInit();
    HSD_DVDInit();
    HSD_IDSetup();
    VIWaitForRetrace();
    HSD_ObjInit();
    init_done = TRUE;
}

void HSD_DVDInit(void)
{
}

void** HSD_AllocateXFB(s32 nbuffer, GXRenderModeObj* rm)
{
    s32 i;
    u32 fb_size;

    if (rm == NULL) {
        return NULL;
    }
    fb_size = ((rm->fbWidth + 0xF) & 0xFFF0) * rm->xfbHeight * 2;
    memReport.xfb = fb_size * nbuffer;
    for (i = 0; i < nbuffer; i++) {
        if ((FrameBuffer[i] = OSAllocFromArenaLo(fb_size, 32)) == NULL) {
            HSD_Panic("initialize.c", 244, "No memory space remains for XFB.\n");
        }
    }
    for (i = nbuffer; i < HSD_VI_XFB_MAX; i++) {
        FrameBuffer[i] = NULL;
    }
    return FrameBuffer;
}

void* HSD_AllocateFifo(u32 size)
{
    void* fifo;

    fifo = OSAllocFromArenaLo(size, 32);
    if (fifo == NULL) {
        HSD_Panic("initialize.c", 263, "no space remains for gx fifo.\n");
    }
    return fifo;
}

static void HSD_GXInit(void)
{
    GXLightObj lightobj;
    int i;

    GXInitLightPos(&lightobj, 1.0f, 0.0f, 0.0f);
    GXInitLightDir(&lightobj, 1.0f, 0.0f, 0.0f);
    GXInitLightAttn(&lightobj, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    GXInitLightColor(&lightobj, var_initLightColor);

    for (i = 0; i < 8; i++) {
        GXLoadLightObjImm(&lightobj, HSD_Index2LightID(i));
    }
    HSD_StateInvalidate(-1);
}

void HSD_OSInit(void)
{
    u32 new_arena_lo;
    u32 new_arena_hi;
    u32 old_arena_lo = (u32) OSGetArenaLo();
    u32 old_arena_hi = (u32) OSGetArenaHi();

    memReport.total = OSGetPhysicalMemSize();
    memReport.system = memReport.total - (u32) OSGetArenaHi() +
                       (u32) OSGetArenaLo() - memReport.xfb - memReport.gxfifo;

    if (!iparam_memory_callbacks) {
        __mem_cb cb;
        cb.alloc = _HSD_MemAllocDefaultCB;
        cb.free = _HSD_MemFreeDefaultCB;
        cb.get_remain = _HSD_MemGetRemainDefaultCB;
        cb.clear = _HSD_MemClearDefaultCB;
        cb.check_own = (void*) HSD_MemCheckOwnDefaultCB;
        _HSD_MemSetCallbacks(&cb, sizeof(cb));

        if (hsd_heap_next_arena_lo != 0 && hsd_heap_next_arena_hi != 0) {
            u32 i;

            HSD_HeapLo = hsd_heap_next_arena_lo;
            HSD_HeapHi = hsd_heap_next_arena_hi;
            hsd_heap_next_arena_lo = 0;
            hsd_heap_next_arena_hi = 0;

            if (HSD_FillHeapEnabled) {
                for (i = 0; i < (HSD_HeapHi - HSD_HeapLo) >> 2; i++) {
                    ((u32*) HSD_HeapLo)[i] = HSD_FillHeapPattern;
                }
            }
            OSSetCurrentHeap(current_heap = OSCreateHeap((void*) HSD_HeapLo, (void*) HSD_HeapHi));
            memReport.heap = HSD_HeapHi - HSD_HeapLo;
            HSD_ObjSetHeap(memReport.heap, NULL);
        } else {
            u32 i;

            new_arena_lo = OSRoundUp32B((u32) OSGetArenaLo());
            new_arena_hi = (u32) OSGetArenaHi();
            HSD_HeapLo = new_arena_lo;
            if (HSD_HeapMaxSize > 0) {
                u32 want = new_arena_lo + HSD_HeapMaxSize;
                HSD_HeapHi = want;
                if (want > new_arena_hi) {
                    HSD_HeapHi = new_arena_hi;
                }
                HSD_HeapHi = OSRoundDown32B(HSD_HeapHi);
            } else {
                HSD_HeapHi = OSRoundDown32B(new_arena_hi);
            }

            if (HSD_FillHeapEnabled) {
                for (i = 0; i < (HSD_HeapHi - HSD_HeapLo) >> 2; i++) {
                    ((u32*) HSD_HeapLo)[i] = HSD_FillHeapPattern;
                }
            }
            OSSetCurrentHeap(current_heap = OSCreateHeap((void*) HSD_HeapLo, (void*) HSD_HeapHi));
            memReport.heap = HSD_HeapHi - HSD_HeapLo;
            HSD_ObjSetHeap(memReport.heap, NULL);
            OSSetArenaLo((void*) HSD_HeapHi);
        }
    }
}

void* _HSD_MemAllocDefaultCB(u32 size, u32 align, u32 flag)
{
    void* addr;

    if (size == 0) {
        return NULL;
    }
    addr = OSAllocFromHeap(HSD_GetHeap(), size);
    if (addr == NULL) {
        __assert(__FILE__, 397, "addr");
    }
    return addr;
}

void _HSD_MemFreeDefaultCB(void* p)
{
    OSFreeToHeap(HSD_GetHeap(), p);
}

u32 _HSD_MemGetRemainDefaultCB(void)
{
    return OSCheckHeap(HSD_GetHeap());
}

void _HSD_MemClearDefaultCB(void) {
    u32 i;

    OSDestroyHeap(current_heap);
    if (hsd_heap_next_arena_lo != 0 && hsd_heap_next_arena_hi != 0) {
        HSD_HeapLo = hsd_heap_next_arena_lo;
        HSD_HeapHi = hsd_heap_next_arena_hi;
        hsd_heap_next_arena_lo = 0;
        hsd_heap_next_arena_hi = 0;
    }
    if (HSD_FillHeapEnabled) {
        for (i = 0; i < (HSD_HeapHi - HSD_HeapLo) >> 2; i++) {
            ((u32*)HSD_HeapLo)[i] = HSD_FillHeapPattern;
        }
    }
    current_heap = (u32)OSCreateHeap((void*)HSD_HeapLo, (void*)HSD_HeapHi);
    OSSetCurrentHeap(current_heap);
}

BOOL HSD_MemCheckOwnDefaultCB(u32 addr)
{
    BOOL result = FALSE;

    if (HSD_HeapLo <= addr && addr < HSD_HeapHi) {
        result = TRUE;
    }
    return result;
}

s32 HSD_GetHeap(void)
{
    HSD_ASSERT(465, !iparam_memory_callbacks);
    return current_heap;
}

void HSD_SetHeap(s32 heap)
{
    current_heap = heap;
}

void HSD_SetNextArena(void* lo, void* hi)
{
    HSD_ASSERT(0x1ED, !iparam_memory_callbacks);
    if ((lo == NULL && hi != NULL) || (lo != NULL && hi == NULL)) {
        OSReport("missing argument.\n");
    } else {
        hsd_heap_next_arena_lo = (u32) lo;
        hsd_heap_next_arena_hi = (u32) hi;
    }
}

void HSD_GetNextArena(u32* lo, u32* hi)
{
    HSD_ASSERT(517, !iparam_memory_callbacks);
    if (lo != NULL) {
        *lo = HSD_HeapLo;
    }
    if (hi != NULL) {
        *hi = HSD_HeapHi;
    }
}

void HSD_ClearHeap(void)
{
    int i;
    void (*cb_table[])(void) = {
        _HSD_AObjForgetMemory, _HSD_DispForgetMemory, _HSD_IDForgetMemory, _HSD_ObjAllocForgetMemory,
        _HSD_RandForgetMemory, _HSD_RObjForgetMemory, NULL
    };

    hsdForgetClassLibrary("sysdolphin_base_library");
    for (i = 0; cb_table[i] != NULL; i++) {
        cb_table[i]();
    }
    HSD_ObjInit();
    _HSD_MemClear();
    memReport.heap = _HSD_MemGetRemain();
}

s32 HSD_GetCurrentRenderPass(void)
{
    return current_render_pass;
}

void HSD_StartRender(s32 pass)
{
    GXRenderModeObj* rmode = HSD_VIGetRenderMode();
    current_render_pass = pass;
    if (rmode->aa) {
        GXSetPixelFmt(2, current_z_fmt);
    } else {
        GXSetPixelFmt(current_pix_fmt, 0);
    }
    GXSetFieldMode(rmode->field_rendering, rmode->xfbHeight < rmode->viHeight);
    if (HSD_CacheInvalidateFlags) {
        if (HSD_CacheInvalidateFlags & 1) {
            GXInvalidateVtxCache();
        }
        if (HSD_CacheInvalidateFlags & 2) {
            GXInvalidateTexAll();
        }
        HSD_CacheInvalidateFlags = 0;
    }
}

void HSD_EndRender(void)
{
    if (current_render_pass == HSD_RP_OFFSCREEN) {
        return;
    }
}

void _HSD_NeedCacheInvalidate(s32 flags)
{
    HSD_CacheInvalidateFlags |= flags;
}

void HSD_SetPixelFormat(s32 pix_fmt, s32 z_fmt)
{
    if (pix_fmt == 2) {
        __assert(__FILE__, 791, "pix_fmt != GX_PF_RGB565_Z16");
    }
    current_pix_fmt = pix_fmt;
    current_z_fmt = z_fmt;
}

static void HSD_ObjInit(void)
{
    HSD_ListInitAllocData();
    HSD_AObjInitAllocData();
    HSD_FObjInitAllocData();
    HSD_IDInitAllocData();
    HSD_VecInitAllocData();
    HSD_MtxInitAllocData();
    HSD_RObjInitAllocData();
    HSD_RenderInitAllocData();
    HSD_ShadowInitAllocData();
    HSD_ZListInitAllocData();
}

struct HSD_ObjDumpStat_types {
    HSD_ObjAllocData* (*func)(void);
    char* label;
};

void HSD_ObjDumpStat(void)
{
    struct HSD_ObjDumpStat_types types[] = {
        { HSD_AObjGetAllocData, "aobj" },
        { HSD_FObjGetAllocData, "fobj" },
        { HSD_IDGetAllocData, "id" },
        { HSD_SListGetAllocData, "slist" },
        { HSD_DListGetAllocData, "dlist" },
        { HSD_VecGetAllocData, "vec" },
        { HSD_MtxGetAllocData, "mtx" },
        { HSD_RObjGetAllocData, "robj" },
        { HSD_RvalueObjGetAllocData, "rval" },
        { HSD_ShadowGetAllocData, "shadow" },
        { HSD_RenderGetAllocData, "render" },
        { HSD_ChanGetAllocData, "chan" },
        { HSD_TevRegGetAllocData, "tevreg" },
        { NULL, NULL }
    };
    int i;

    for (i = 0; types[i].label; i++) {
        OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n", types[i].label,
                 HSD_ObjAllocGetUsing(types[i].func()),
                 HSD_ObjAllocGetFreed(types[i].func()),
                 HSD_ObjAllocGetPeak(types[i].func()));
    }
}

BOOL HSD_SetInitParameter(s32 param, ...)
{
    va_list ap;
    BOOL ok = FALSE;

    if (init_done) {
        if (!shown) {
            OSReport("init parameter should be set before invoking HSD_Init().\n");
            shown = TRUE;
        }
        return FALSE;
    }

    va_start(ap, param);
    switch (param) {
    case 0: {
        u32 fifo_size = va_arg(ap, u32);
        if (fifo_size > 0) {
            iparam_fifo_size = fifo_size;
            ok = TRUE;
        }
    } break;

    case 1: {
        u32 xfb_max_num = va_arg(ap, u32);
        if (xfb_max_num > 0) {
            iparam_xfb_max_num = xfb_max_num;
            ok = TRUE;
        }
    } break;

    case 5: {
        u32 size = va_arg(ap, u32);
        if (size < OSGetPhysicalMemSize()) {
            HSD_HeapMaxSize = size;
            ok = TRUE;
        }
    } break;

    case 6: {
        u32 lo = va_arg(ap, u32);
        u32 hi = va_arg(ap, u32);
        ok = TRUE;
        hsd_heap_next_arena_lo = lo;
        hsd_heap_next_arena_hi = hi;
    } break;

    case 7: {
        u32 value = va_arg(ap, u32);
        ok = TRUE;
        HSD_FillHeapEnabled = TRUE;
        HSD_FillHeapPattern = value;
    } break;

    case 8: {
        __mem_cb funcs;
        funcs.alloc = va_arg(ap, void*);
        funcs.free = va_arg(ap, void*);
        funcs.clear = va_arg(ap, void*);
        funcs.get_remain = va_arg(ap, void*);
        funcs.check_own = va_arg(ap, void*);
        if (va_arg(ap, void*) != NULL) {
            OSReport("ERROR in HSD_SetInitParameter():\n");
            OSReport("  HSD_INIT_MEMORY_CALLBACKS was given invalid arguments.\n");
        } else {
            _HSD_MemSetCallbacks(&funcs, sizeof(funcs));
            ok = TRUE;
            iparam_memory_callbacks = TRUE;
        }
    } break;

    case 4: {
        GXRenderModeObj* rm = va_arg(ap, GXRenderModeObj*);
        if (rm != NULL) {
            rmode = rm;
            ok = TRUE;
        }
    } break;

    case 2:
        OSReport("ERROR in HSD_SetInitParameter():\n");
        OSReport("  HSD_INIT_HEAP_MAX_NUM is obsolete since 1.3.0.0. \n");
        if (va_arg(ap, s32) == 0) {
            ok = TRUE;
        }
        break;

    case 3:
        OSReport("ERROR in HSD_SetInitParameter():\n");
        OSReport("  HSD_INIT_AUDIO_HEAP_SIZE is obsolete since 1.3.0.0. \n");
        break;
    }
    va_end(ap);

    return ok;
}

HSD_MemReport memReport;
