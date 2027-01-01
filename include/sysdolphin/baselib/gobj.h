#ifndef _KAR_HSD_GOBJ_H_
#define _KAR_HSD_GOBJ_H_

/*
 * KAR HSD GObj system (Melee gobj.h / gobjproc.h / gobjplink.h ...).
 * Globals are defined in lib/gobj.c (.sbss 0x805DE318-0x805DE350,
 * .bss 0x8058C190-0x8058C1F4) and lib/gobjinit.c (HSD_GObjLibInitData, 0x8058C190).
 * Melee names are mapped onto the KAR symbols.txt names with macros.
 */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/objalloc.h>
#include <sysdolphin/baselib/gobjtypes.h>
#include <sysdolphin/baselib/hsdproto.h> /* HSD_GObjFree */

#define HSD_GOBJ_GXLINK_NONE ((u8) 0xFF)
#define HSD_GOBJ_OBJ_NONE 0xFF
#define HSD_GOBJ_USER_DATA_NONE 0xFF

typedef struct HSD_GObj HSD_GObj;
typedef struct HSD_GObjProc HSD_GObjProc;
typedef void (*HSD_GObjEvent)(HSD_GObj* gobj);
/* pass is unsigned: every KAR render callback that tests it uses cmplwi (Item_GX, Rider_GX, HSD_SisLib_GXLink ...;
 * Melee's decomp writes `pass != 2U` for the same reason). */
typedef void (*GObj_RenderFunc)(HSD_GObj* gobj, u32 pass);
typedef void (*GObjFunc)(void* obj);

/* struct HSD_GObj: sysdolphin/baselib/gobjtypes.h */

struct HSD_GObjProc {
    /* 0x00 */ HSD_GObjProc* child;
    /* 0x04 */ HSD_GObjProc* next;
    /* 0x08 */ HSD_GObjProc* prev;
    /* 0x0C */ u8 s_link;
    /* 0x0D */ u8 flags_1 : 1;
    /* 0x0D */ u8 flags_2 : 1;
    /* 0x0D */ u8 flags_3 : 2;
    /* 0x0D */ u8 flags_4 : 2;
    /* 0x10 */ HSD_GObj* gobj;
    /* 0x14 */ HSD_GObjEvent on_invoke;
};

typedef struct GObjFuncs {
    struct GObjFuncs* next;
    u8 size;
    GObjFunc* funcs;
} GObjFuncs;

typedef struct HSD_GObjLibInitDataType {
    u8 p_link_max;
    u8 gx_link_max;
    u8 gproc_pri_max;
    GObjFuncs* funcs;
    u64* plink_skip_mask; /* the p_links HSD_GObj_RunProcs leaves out (a bit each) */
} HSD_GObjLibInitDataType;

typedef struct _unk_gobj_struct {
    union {
        u32 flags;
        struct {
            u32 in_delayed_proc : 1;
            u32 delay_remove_gobj : 1;
            u32 delay_remove_proc : 1;
            u32 delay_change_gobj_pri : 1;
        };
    };
    u32 type;
    u8 p_link;
    u8 p_prio;
    HSD_GObj* gobj;
    u8 x10_pad[4]; /* KAR: object is 0x14 bytes (Melee 0x10) */
} HSD_GObjDelayedProcInfoType;


extern GObjFunc* hsdGObj_obj_funcs;
extern HSD_GObj* hsdGObj_current_render;
extern HSD_GObj* hsdGObj_current_gx;
extern HSD_GObj* HSD_GObj_CurrentInvokedProcGObj;
extern HSD_GObj** hsdGObj_gx_link_tails;
extern HSD_GObj** HSD_GObjGXLinkHead;
extern HSD_GObj** plinklow_gobjs;
extern HSD_GObj** HSD_GObjPLinkHead;
extern HSD_GObjProc* HSD_GObj_NextInvokedProc;
extern s32 HSD_GObj_CurrentInvokedSLink;
extern HSD_GObjProc* HSD_GObj_CurrentInvokedProc;
extern s32 hsdGObjProc_run_phase;
extern HSD_GObjProc** HSD_GObj_GObjProcHead;
extern HSD_GObjProc** HSD_GObj_ProcList;
extern HSD_GObjDelayedProcInfoType HSD_GObj_DelayedProcInfo;
extern HSD_ObjAllocData gobj_alloc_data;
extern HSD_ObjAllocData gobjproc_alloc_data;
extern HSD_GObjLibInitDataType HSD_GObjLibInitData;
/* the object kinds of the standard camera / light / JObj / fog GObj objects (GObj_AddObject's kind argument; Melee
 * gobj.h names) */
extern u8 HSD_GObj_CameraKind;
extern u8 HSD_GObj_LightKind;
extern u8 HSD_GObj_JObjKind;
extern u8 HSD_GObj_FogKind;

/* lib/gobjplink.c / gobjobject.c / gobjgxlink.c / gobjproc.c / gobjuserdata.c. GObj_SetupGXLinkMax is in
 * sysdolphin/baselib/gobjgxlink.h. */
#ifdef __cplusplus
extern "C" {
#endif
HSD_GObj* GObj_Create(u16 classifier, u8 p_link, u8 priority);
HSD_GObj* CreateGObj(s32 where, u16 classifier, u8 p_link, u8 priority, HSD_GObj* position);
void GObj_AddObject(HSD_GObj* gobj, u8 kind, void* obj);
HSD_GObj* GObj_SetupGXLink(HSD_GObj* gobj, GObj_RenderFunc render_cb, u8 gx_link, u8 priority);
HSD_GObjProc* HSD_GObj_SetupProc(HSD_GObj* gobj, HSD_GObjEvent func, u8 pri);
void GObj_InitUserData(HSD_GObj* gobj, u8 kind, void (*remove_func)(void* user_data), void* data);
void GObj_RemoveUserData(HSD_GObj* gobj);
void HSD_GObj_JObjCallback(struct HSD_GObj* gobj, u32 pass);

void GObj_RenderCamera(struct HSD_GObj* gobj, u32 renderpass);

void HSD_GObjPLinkChange(HSD_GObj* gobj, u8 p_link, u8 priority);
void HSD_GObjGXLinkChange(HSD_GObj* gobj, u8 gx_link, u8 priority);
void* HSD_GObjObjectUnlink(HSD_GObj* gobj);
void* HSD_GObjUserDataUnlink(HSD_GObj* gobj);
void HSD_GObj_LObjCallback(HSD_GObj* gobj, u32 unused);

void HSD_GObjObjectRemove(HSD_GObj* gobj);

/* lib/gobjinit.c */
void HSD_GObjSetInitDefaults(HSD_GObjLibInitDataType* data);
void HSD_GObjInit(HSD_GObjLibInitDataType* data);

struct HSD_GObj;
void HSD_GObjProcSetSkipFlagAll(struct HSD_GObj* gobj);
void HSD_GObj_RunProcs(void);
void GObj_RenderGXLinks(HSD_GObj* gobj, u32 mask); /* GObj_RenderGXLinks in Melee's gobj.h */
void HSD_GObjPLinkChange_Internal(u32 type, HSD_GObj* gobj, u8 p_link, u8 priority, HSD_GObj* position);
void HSD_GObjProc_RemoveProc(HSD_GObjProc* gproc);
void HSD_GObjProc_UnqueueProc(HSD_GObjProc* gproc);
void HSD_GObjProc_RemoveAllProcs(HSD_GObj* gobj);
void HSD_GObjProc_QueueProc(HSD_GObjProc* gproc);
void HSD_GObjPLinkChangeAfter(HSD_GObj* gobj, HSD_GObj* position);
u8 GObj_AddFuncTable(HSD_GObjLibInitDataType* data, GObjFuncs* funcs);
void GObj_RegisterDefaultFuncs(HSD_GObjLibInitDataType* data);

void HSD_GObjDefaultObjectRemove(HSD_Obj* obj);
void HSD_GObjDefaultObjectRemoveAlt(HSD_Obj* obj);
void HSD_GObjProcSetPauseFlagAll(HSD_GObj* gobj);
void HSD_GObjProcClearPauseFlagAll(HSD_GObj* gobj);
void HSD_GObjProcClearSkipFlagAll(HSD_GObj* gobj);
void GObj_RunGXLinkMaxCallbacks(void);
s32 HSD_GObj_GetRenderMask(u32 i);

/* the kind of object: an assert of grairflow.c and dbmapgravity.c reads "HSD_GObjGetId(gobj) == Gm_GObj_Id_Airflow" */
static inline u16 HSD_GObjGetId(HSD_GObj* gobj) { return gobj->classifier; }
/* lib/hsd_3A76.c (sislib) reads it through this getter, as in Melee's baselib */
static inline void* HSD_GObjGetUserData(HSD_GObj* gobj) { return gobj->user_data; }
static inline void* HSD_GObjGetHSDObj(HSD_GObj* gobj) { return gobj->hsd_obj; }

#ifdef __cplusplus
}
#endif

#endif
