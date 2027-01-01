#ifndef GAME_EFANIME_H
#define GAME_EFANIME_H

/*
 * efanime.c (0x8023FDDC..0x80240284, HAL file name from its asserts): the animation of model effects
 * (an EfUser GObj, ep->u.gobj). Prototypes. Some take the ep and act only
 * when it is a model (ep->is_model), the others take the model GObj itself.
 * efModelReqAnimByFlags: starts animation idx of the kind's EfModel (its animjoint / matanim_joint / shapeanim_joint
 *   arrays, assert "model"), installs the anim proc in eup->anim_proc and records idx in eup->anim_index;
 * efReqAnim: the same through the ep (eup->anim_index = idx); efResetModel: reloads the kind's JObj (assert "jobj");
 * efSetAnimLoop: loops every AObj; efModelSetAnimRate / efSetAnimRate: HSD_AObjSetRate on every anim;
 * efModelSetAnimFrame: HSD_JObjReqAnimAllByFlags(0x7FF, frame) + HSD_JObjAnimAll.
 */

#include "types.h"

struct EfObj;
struct HSD_GObj;

#ifdef __cplusplus
extern "C" {
#endif

s32 efModelReqAnimByFlags(struct HSD_GObj* gobj, s32 idx, u32 flags, f32 f);
void efReqAnim(struct EfObj* ep, s32 idx, f32 f);
void efResetModel(struct EfObj* ep);
void efSetAnimLoop(struct EfObj* ep);
s32 efModelIsAnimEnd(struct HSD_GObj* gobj);
void efModelSetAnimRate(struct HSD_GObj* gobj, f32 rate);
void efSetAnimRate(struct EfObj* ep, f32 rate);
void efModelSetAnimFrame(struct HSD_GObj* gobj, f32 frame);
f32 efModelGetAnimEndFrame(struct HSD_GObj* gobj);

#ifdef __cplusplus
}
#endif

#endif
