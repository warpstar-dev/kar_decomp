#ifndef _KAR_HSD_PROTO_H_
#define _KAR_HSD_PROTO_H_

/*
 * KAR (GKYE01) light prototypes of the hot HSD JObj/GObj helpers.
 *
 * The full API headers (jobj.h, gobj.h) drag in debug.h, object.h and the
 * static inlines; most game units only call a handful of these functions,
 * so they include this header instead of declaring them locally. It needs
 * only the struct tags: a unit may still define its own HSD_JObj/HSD_GObj
 * view (struct tags match, duplicate identical typedefs are legal in MWCC),
 * or include hsdtypes.h/gobjtypes.h for the real layouts.
 *
 * Spelled as the large majority of the callers compiled them. Callers that
 * pass an s32 or a differently-tagged struct pointer (MWCC C: "illegal
 * implicit conversion") keep their local declaration.
 */

#include "types.h"

typedef struct HSD_JObj HSD_JObj;
typedef struct HSD_GObj HSD_GObj;
struct HSD_Joint;
struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;

#ifdef __cplusplus
extern "C" {
#endif

/* jobj.c */
void HSD_JObjSetMtxDirtySub(HSD_JObj* jobj);
void HSD_JObjSetupMatrixSub(HSD_JObj* jobj);
void HSD_JObjAnim(HSD_JObj* jobj);
void HSD_JObjAnimAll(HSD_JObj* jobj);
void HSD_JObjReqAnimAll(HSD_JObj* jobj, f32 frame);
void HSD_JObjReqAnim(HSD_JObj* jobj, f32 frame);

/* the tree functions; declared here for the units that keep their own inlines (jobj.h includes this header) */
void HSD_JObjUnref(HSD_JObj* jobj);
HSD_JObj* HSD_JObjLoadJoint(struct HSD_Joint* joint);
void HSD_JObjSetFlagsAll(HSD_JObj* jobj, u32 flags);
void HSD_JObjClearFlagsAll(HSD_JObj* jobj, u32 flags);
void HSD_JObjModifyFlagsAll(HSD_JObj* jobj, u32 flags, u32 mask);
void HSD_JObjAddAnimAll(HSD_JObj* jobj, struct HSD_AnimJoint* ajoint, struct HSD_MatAnimJoint* mjoint,
                        struct HSD_ShapeAnimJoint* sjoint);
void HSD_JObjAddAnim(HSD_JObj* jobj, struct HSD_AnimJoint* an_joint, struct HSD_MatAnimJoint* mat_joint,
                     struct HSD_ShapeAnimJoint* sh_joint);
void HSD_JObjRemoveAnim(HSD_JObj* jobj);
void HSD_JObjRemoveAnimAllByFlags(HSD_JObj* jobj, u32 flags);
void HSD_JObjReqAnimByFlags(HSD_JObj* jobj, u32 flags, f32 frame);
void HSD_JObjDispAll(HSD_JObj* jobj, f32 (*vmtx)[4], u32 flags, u32 rendermode);

/* gobjplink.c: HSD_GObjFree (Melee HSD_GObjPLink_80390228): removes user data, object, procs and links, then frees the
 * GObj. */
void HSD_GObjFree(HSD_GObj* gobj);

#ifdef __cplusplus
}
#endif

#endif
