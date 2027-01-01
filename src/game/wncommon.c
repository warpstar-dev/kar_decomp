#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/wnwork.h"
#include "game/lbvector.h"
#include "game/wnlib.h"
#include "game/lbairride.h"
#include "game/rider.h"
#include "game/grlib.h"

void wnClearAccelVel(WnWork* p) {
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
    p->vel.x = p->vel.y = p->vel.z = 0.0f;
}

void wnSetOrientation(WnWork* p, Vec3* a, Vec3* b) {
    lbvector_NormalizeWithAxisFallback(b, &p->up);
    lbvector_CrossNormalize(&p->up, a, &p->side);
    lbvector_CrossNormalize(&p->side, &p->up, &p->forward);
}

void wnSetOrientationByForward(WnWork* p, Vec3* a, Vec3* b) {
    lbvector_NormalizeWithAxisFallback(a, &p->forward);
    lbvector_CrossNormalize(b, &p->forward, &p->side);
    lbvector_CrossNormalize(&p->forward, &p->side, &p->up);
}

void wnUpdateModelTransform(WnWork* p) {
    JObj_SetOrientationMtx(*((void**)p->joints), &p->forward, &p->up, &p->pos, p->scale * p->common.model_scale);
}

void wnClearAccel(WnWork* p) {
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
}

void wnDespawn(WnWork* p) {
    WnWorkFn f = wnKindDescTable[p->kind]->expire;
    if (f != NULL) {
        f(p);
        p->expired = 1;
    } else {
        HSD_GObjFree(p->gobj);
    }
}

void wnAttachToOwner(WnWork* p, s32 i) {
    HSD_JObj* r = RiderGObj_GetWeaponJObj(p->owner);
    JObj_AttachPositionRotation(p->joints[i], r);
    p->attached = 1;
}

void wnDetachFromOwner(WnWork* p, s32 i) {
    HSD_JObj* j;
    JObj_Detach(p->joints[i]);
    j = p->joints[0];
    lbCopyJointSRTAll(j == NULL ? NULL : j->child, p->joint_desc->child);
    p->attached = 0;
}

void wnUpdateOwnerHidden(WnWork* p) {
    if (p->attached) {
        if (RiderGObj_IsHidden(p->owner) != 0) {
            if (!p->var_owner_hidden_set) {
                p->owner_hidden = 1;
                p->var_owner_hidden_set = 1;
            }
        } else {
            if (p->var_owner_hidden_set) {
                p->owner_hidden = 0;
                p->var_owner_hidden_set = 0;
            }
        }
    }
}

s32 wnIsOwnerHitlag(WnWork* p) {
    return RiderGObj_IsHitlagWithMachine(p->owner);
}

s32 wnIsOwnerHitlagVictim(WnWork* p) {
    return RiderGObj_IsHitlagVictimWithMachine(p->owner);
}

void wnUpdateGravity(WnWork* p) {
    p->gravity = grGetGravity(&p->pos, &p->gravity_dir);
}
