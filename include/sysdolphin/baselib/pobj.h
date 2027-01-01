#ifndef _KAR_HSD_POBJ_H_
#define _KAR_HSD_POBJ_H_

/* KAR pobj.h subset. KAR adds `aobj` at 0x18 (size 0x1C) and drops the
 * trailing aobj of HSD_ShapeSet; HSD_PObjInfo gains `update` at 0x48. */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/hsdtypes.h> /* HSD_PObj layout */

typedef struct HSD_ShapeSet HSD_ShapeSet;
struct HSD_VtxDescList;

/* from pobj.c (Melee pobj.h layouts; KAR drops HSD_ShapeSet's trailing aobj). */
typedef struct HSD_Envelope {
    struct HSD_Envelope* next;
    HSD_JObj* jobj;
    f32 weight;
} HSD_Envelope;

struct HSD_ShapeSet {
    u16 flags;
    u16 nb_shape;
    int nb_vertex_index;
    HSD_VtxDescList* vertex_desc;
    u8** vertex_idx_list;
    s32 nb_normal_index;
    HSD_VtxDescList* normal_desc;
    u8** normal_idx_list;
    union {
        f32* bp;
        f32 bl;
    } blend;
};

typedef struct HSD_EnvelopeDesc {
    void* joint;
    f32 weight;
} HSD_EnvelopeDesc;

typedef struct HSD_ShapeSetDesc {
    u16 flags;
    u16 nb_shape;
    s32 nb_vertex_index;
    struct HSD_VtxDescList* vertex_desc;
    u8** vertex_idx_list;
    s32 nb_normal_index;
    struct HSD_VtxDescList* normal_desc;
    u8** normal_idx_list;
} HSD_ShapeSetDesc;

/* Same as Melee: the pobj descriptor of the dat files. */
typedef struct HSD_PObjDesc {
    char* class_name;
    struct HSD_PObjDesc* next;
    struct HSD_VtxDescList* verts;
    u16 flags;
    u16 n_display;
    u8* display;
    union {
        void* joint;
        HSD_ShapeSetDesc* shape_set;
        HSD_EnvelopeDesc** envelope_p;
    } u;
} HSD_PObjDesc;


typedef struct HSD_PObjInfo {
    HSD_ClassInfo parent;
    void (*disp)(HSD_PObj* pobj, Mtx vmtx, Mtx pmtx, u32 rendermode); /* 0x3C */
    void (*setup_mtx)(HSD_PObj* pobj, Mtx vmtx, Mtx pmtx, u32 rendermode); /* 0x40 */
    int (*load)(HSD_PObj* pobj, struct HSD_PObjDesc* desc);           /* 0x44 */
    HSD_ObjUpdateFunc update;                                         /* 0x48 KAR */
} HSD_PObjInfo;

/* lib/pobj.c: the PObj class */
extern HSD_PObjInfo hsdPObj;

#ifdef __cplusplus
extern "C" {
#endif
void HSD_ClearVtxDesc(void);

struct HSD_PObj;
struct HSD_PObjInfo;
struct HSD_ShapeAnim;
u32 HSD_PObjGetFlags(struct HSD_PObj* pobj);
void HSD_PObjRemoveAnimAllByFlags(struct HSD_PObj* pobj, u32 flags);
void HSD_PObjAddAnimAll(struct HSD_PObj* pobj, struct HSD_ShapeAnim* shapeanim);
void HSD_PObjReqAnimAllByFlags(struct HSD_PObj* pobj, f32 startframe, u32 flags);
void HSD_PObjAnimAll(struct HSD_PObj* pobj);
void HSD_PObjRemoveAll(struct HSD_PObj* pobj);
void HSD_PObjSetDefaultClass(struct HSD_PObjInfo* info);
struct HSD_PObjInfo* HSD_PObjGetCurrent(void);
struct HSD_PObj* HSD_PObjAlloc(void);
void HSD_PObjClearMtxMark(void* obj, u32 mark);
void HSD_PObjDisp(struct HSD_PObj* pobj, Mtx vmtx, Mtx pmtx, u32 rendermode);
HSD_PObj* HSD_PObjLoadDesc(HSD_PObjDesc* pobjdesc);
void HSD_PObjResolveRefsAll(HSD_PObj* pobj, HSD_PObjDesc* pdesc);

#ifdef __cplusplus
}
#endif

#endif
