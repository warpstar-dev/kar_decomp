#ifndef GAME_EFCONTROL_H
#define GAME_EFCONTROL_H

/*
 * efcontrol.c (0x8023E570.., HAL file name from efControlSetup's assert "ep"): the model GObj an effect runs its
 * callbacks on. efControlSetup gives the ep that GObj (its own for a model effect, else a fresh one in ep->user_gobj),
 * installs procs a / b on it and calls cb(gobj, args); efRequest passes its EfArgs and one proc pair per cmd.
 * The rest are those procs and setup callbacks.
 */

#include "types.h"
#include "msl/setjmp.h"
#include "game/efrequest.h"
#include "sysdolphin/baselib/gobj.h"

struct EfObj;
struct HSD_GObj;

#ifdef __cplusplus
extern "C" {
#endif
struct HSD_DObj;
struct HSD_MatAnim;
struct HSD_ShapeAnimDObj;

struct HSD_GObj* efControlSetup(struct EfObj* ep, HSD_GObjEvent a, HSD_GObjEvent b, void (*cb)(struct HSD_GObj*, EfArgs*), EfArgs* arg);

void efSuikomi_Init(struct HSD_GObj* g, EfArgs* a);
void efSuikomi_Think(struct HSD_GObj* g);
void efCopyfire_Init(struct HSD_GObj* g, EfArgs* a);
void efCopyfireEnd_Init(struct HSD_GObj* g, EfArgs* a);
void efCopyfire_Think(struct HSD_GObj* g);
void fn_efCopyfireput_Init(struct HSD_GObj* g, EfArgs* a);
void fn_efCopyfireput_Think(struct HSD_GObj* g);
void fn_efCopyfireputEnd_Init(struct HSD_GObj* g, EfArgs* a);
void fn_efCopyfireputEnd_Think(struct HSD_GObj* g);
void efPlasmaCharge_Init(struct HSD_GObj* g, EfArgs* a);
void efPlasmaCharge_Think(struct HSD_GObj* g);
void efChargeFade_Init(struct HSD_GObj* g, EfArgs* a);
void efChargeFade_Think(struct HSD_GObj* g);
void efStarshotbroken_Init(struct HSD_GObj* g, EfArgs* a);
void efStarshotbroken_Think(struct HSD_GObj* g);
void efMove_Init(struct HSD_GObj* g, EfArgs* a);
void efMove_Think(struct HSD_GObj* g);
void fn_efCopybombCam_Init(struct HSD_GObj* g, EfArgs* a);
void efCopybombCam_SetFadeAlpha(struct HSD_GObj* g);
void efOnpucam_Init(struct HSD_GObj* g, EfArgs* a);
void efOnpucam_SetFadeAlpha(struct HSD_GObj* g);
void fn_efHphalf_Init(struct HSD_GObj* g, EfArgs* a);
void efHphalf_Think(struct HSD_GObj* g);
void fn_efCopytornado_Init(struct HSD_GObj* g, EfArgs* a);
void efCopytornado_Think(struct HSD_GObj* g);
void efStationfireStart_Init(struct HSD_GObj* g, EfArgs* a);
void efStationfireStart_Think(struct HSD_GObj* g);
void fn_efSpinturn_Init(struct HSD_GObj* g, EfArgs* a);
void efSpinturn_Think(struct HSD_GObj* g);
void fn_efPanicspinturn_Init(struct HSD_GObj* g, EfArgs* a);
void fn_efPanicspinturn_Think(struct HSD_GObj* g);
void efAirwallhit_Init(struct HSD_GObj* g, EfArgs* a);
void efAirwallhit_Think(struct HSD_GObj* g);
struct HSD_AnimJoint;
struct HSD_GObj;
struct HSD_JObj;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;
/* the HSD_ForeachAnim callback of efModelIsAnimEnd / efModelGetAnimEndFrame: stores the first AObj in *out and long-jumps
 * back through efModelAnimEndJmpBuf (their __setjmp) */
void efModelFindAnimCb(void* a, void** out);
extern jmp_buf efModelAnimEndJmpBuf;
void efModelAnimProc(struct HSD_GObj* gobj);
void efJObjAddAnimAll(struct HSD_JObj* jobj, struct HSD_AnimJoint* ajoint, struct HSD_MatAnimJoint* mjoint, struct HSD_ShapeAnimJoint* sjoint, u32 flags);
void efDObjAddAnimAll(struct HSD_DObj* dobj, struct HSD_MatAnim* mtanim, struct HSD_ShapeAnimDObj* shanim, u32 flags);

#ifdef __cplusplus
}
#endif

#endif
