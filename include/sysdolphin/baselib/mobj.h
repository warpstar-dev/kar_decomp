#ifndef _KAR_HSD_MOBJ_H_
#define _KAR_HSD_MOBJ_H_

/* HSD material objects (mobj.c): the material animation joint tree (HSD_MatAnimJoint, Melee sysdolphin/baselib/mobj.h). */

#include "types.h"
#include <sysdolphin/baselib/class.h>

typedef struct HSD_MatAnimJoint {
    struct HSD_MatAnimJoint* child;
    struct HSD_MatAnimJoint* next;
    struct HSD_MatAnim* matanim;
} HSD_MatAnimJoint;

/* material animation and material descriptor (Melee mobj.h names). */
typedef struct HSD_MatAnim {
    /* 0x00 */ struct HSD_MatAnim* next;
    /* 0x04 */ struct HSD_AObjDesc* aobjdesc;
    /* 0x08 */ struct HSD_TexAnim* texanim;
    /* 0x0C */ struct HSD_RenderAnim* renderanim;
} HSD_MatAnim;

typedef struct HSD_MObjDesc {
    /* 0x00 */ char* class_name;
    /* 0x04 */ u32 rendermode;
    /* 0x08 */ struct HSD_TObjDesc* texdesc;      /* HSD_TObjDesc list */
    /* 0x0C */ struct HSD_Material* mat;
    /* 0x10 */ void* renderdesc;
    /* 0x14 */ struct HSD_PEDesc* pedesc;
} HSD_MObjDesc;


/* Melee mobj.h's class info; KAR adds `update` at 0x4C (as in the other HSD info structs). */
typedef struct HSD_MObjInfo {
    /* 0x00 */ HSD_ClassInfo parent;
    /* 0x3C */ void (*setup)(HSD_MObj* mobj, u32 rendermode);
    /* 0x40 */ int (*load)(HSD_MObj* mobj, HSD_MObjDesc* desc);
    /* 0x44 */ union HSD_TExp* (*make_texp)(HSD_MObj* mobj, struct HSD_TObj* tobj_top, union HSD_TExp** list);
    /* 0x48 */ void (*setup_tev)(HSD_MObj* mobj, struct HSD_TObj* tobj, u32 rendermode);
    /* 0x4C */ HSD_ObjUpdateFunc update; /* KAR */
    /* 0x50 */ void (*unset)(HSD_MObj* mobj, u32 rendermode);
} HSD_MObjInfo;

#define HSD_MOBJ_INFO(i) ((HSD_MObjInfo*) (i))
#define HSD_MOBJ_METHOD(o) HSD_MOBJ_INFO((o)->parent.class_info)

/* lib/mobj.c: the MObj class */
extern HSD_MObjInfo hsdMObj;

#ifdef __cplusplus
extern "C" {
#endif
void HSD_SetMaterialShininess(f32 shininess);

void HSD_StateSetZMode(s32 arg0, s32 func, s32 arg2);

struct HSD_MObj;
struct HSD_MatAnim;
void HSD_MObjSetCurrent(struct HSD_MObj* mobj);
void HSD_MObjRemoveAnimByFlags(struct HSD_MObj* mobj, u32 flags);
void HSD_MObjAddAnim(struct HSD_MObj* mobj, struct HSD_MatAnim* matanim);
void HSD_MObjReqAnimByFlags(struct HSD_MObj* mobj, f32 startframe, u32 flags);
void HSD_MObjAnim(struct HSD_MObj* mobj);
void HSD_MObjRemove(struct HSD_MObj* mobj);

struct HSD_ClassInfo;
struct HSD_MObj;
struct HSD_MObjDesc;
struct HSD_TObj;
void HSD_MObjSetFlags(struct HSD_MObj* mobj, u32 flags);
void HSD_MObjClearFlags(struct HSD_MObj* mobj, u32 flags);
struct HSD_ClassInfo* HSD_MObjGetDefaultClass(void);
void HSD_MObjSetDefaultClass(HSD_ClassInfo* info);
struct HSD_MObj* HSD_MObjLoadDesc(struct HSD_MObjDesc* mobjdesc);
union HSD_TExp* MObjMakeTExp(struct HSD_MObj* mobj, struct HSD_TObj* tobj_top, union HSD_TExp** list);
void HSD_MObjSetup(struct HSD_MObj* mobj, u32 rendermode);
void HSD_MObjSetAlpha(struct HSD_MObj* mobj, f32 alpha);
void HSD_MObjAddShadowTexture(struct HSD_TObj* tobj);
void HSD_MObjDeleteShadowTexture(struct HSD_TObj* tobj);

struct HSD_MObj;
struct HSD_TObj;
struct HSD_TObj* HSD_MObjGetTObj(struct HSD_MObj* mobj);
void HSD_MObjCompileTev(struct HSD_MObj* mobj);
HSD_MObj* HSD_MObjAlloc(void);
void HSD_MObjUnset(HSD_MObj* mobj, u32 rendermode);
HSD_Material* HSD_MaterialAlloc(void);
void MObjSetupTev(HSD_MObj* mobj, HSD_TObj* tobj, u32 rendermode);

#ifdef __cplusplus
}
#endif

#endif
