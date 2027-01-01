#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/replay.h"
#include "game/gh.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/effect.h"
#include "game/lbarchive.h"
#include "game/lbdvd.h"
#include "game/lbcamera.h"

extern Replay* var_ghReplay;
#define G var_ghReplay

void ghUpdatePos(GhWork* p) {
    s32 f;
    s32 q;
    s32 d;
    f32 inv;
    Vec3 next;

    if (G->var_has_best == 1) {
        f = G->frame;
        if (f < 0) {
            f = 0;
        }
        q = f / 3;
        if (f == 0x1C20 && f == G->buf[G->play_buf].n) {
            p->pos = G->buf[G->play_buf].v[q + 1];
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
        } else if (f < 0x1C20 && f < G->buf[G->play_buf].n) {
            if (f % 3 == 0) {
                p->pos = G->buf[G->play_buf].v[q];
                if (q + 1 < 0x961) {
                    next = G->buf[G->play_buf].v[q + 1];
                    d = G->buf[G->play_buf].n - f;
                    if (d > 3) {
                        d = 3;
                    }
                    if (d != 0) {
                        inv = 1.0f / (f32)d;
                        p->vel.x = next.x - p->pos.x;
                        p->vel.y = next.y - p->pos.y;
                        p->vel.z = next.z - p->pos.z;
                        p->vel.x *= inv;
                        p->vel.y *= inv;
                        p->vel.z *= inv;
                    } else {
                        p->vel.x = p->vel.y = p->vel.z = 0.0f;
                    }
                } else {
                    p->vel.x = p->vel.y = p->vel.z = 0.0f;
                }
            } else {
                p->pos.x += p->vel.x;
                p->pos.y += p->vel.y;
                p->pos.z += p->vel.z;
            }
            if (!G->var_restarted) {
                p->var_no_path = 0;
            }
        } else {
            p->var_no_path = 1;
        }
    }
}

void ghSetOrientation(GhWork* p, Vec3* a, Vec3* b) {
    lbvector_NormalizeWithAxisFallback(b, &p->up);
    lbvector_CrossNormalize(&p->up, a, &p->side);
    lbvector_CrossNormalize(&p->side, &p->up, &p->forward);
}

void ghApplyModelMatrix(GhWork* p) {
    JObj_SetOrientationMtx(p->gobj->hsd_obj, &p->forward, &p->up, &p->pos, 1.0f);
}

void ghLoadCommon(void) {
    lbLoadArchive(0, "GhCommon.dat", &ghDataCommon, "ghDataCommon", 0);
}

/* ghLoadRecorderBuffer */
void ghLoadRecorderBuffer(void) {
    var_ghReplay = lbDvd_GetGhostRecorderBuffer();
}

void ghGX(HSD_GObj* g, u32 pass) {
    GhWork* p = g->user_data;
    if (pass == 0) {
        ghIsInView(p, HSD_CObjGetCurrent());
    }
    if (p->visible && p->draw_switch.model && !p->var_no_path && !p->var_hidden) {
        HSD_GObj_JObjCallback(g, pass);
    }
}

void ghAdvanceAnim(GhWork* p) {
    if (p->anim_index != -1 && (p->anim->animjoint != NULL || p->anim->matanim_joint != NULL)) {
        HSD_JObjAnimAll(p->gobj->hsd_obj);
    }
}

void ghAnimJObj(GhWork* p) {
    if (p->anim_index != -1 && (p->anim->animjoint != NULL || p->anim->matanim_joint != NULL)) {
        HSD_JObjAnimAll(p->gobj->hsd_obj);
    }
}

void ghStartAnim(GhWork* p, f32 fa, f32 fb) {
    HSD_JObj* j;
    GhAnim* info;
    s32 mask;
    u32 flags;

    info = p->anim;
    j = p->gobj->hsd_obj;
    HSD_JObjRemoveAnimAll(j);
    lbCopyJointSRTAll(j == NULL ? NULL : j->child, p->model.joint->child);
    HSD_JObjAddAnimAll(j, info->animjoint, info->matanim_joint, 0);
    if (info->matanim_joint != NULL) {
        flags = 0x15;
        mask = 0xFFFF;
    } else {
        flags = 1;
        mask = 0xFB7F;
    }
    HSD_JObjReqAnimAllByFlags(j, flags, fa);
    if (info->var_loop) {
        JObj_SetAllAOBJLoopByFlags(j, mask);
    }
    JObj_SetAllAOBJRateByFlags(j, mask, fb);
}

s32 ghIsInView(GhWork* p, struct HSD_CObj* cobj) {
    p->visible = lbcamera_IsSphereVisible(cobj, &p->world_pos, p->var_attr.cam_sphere_radius, 5.0f);
    return p->visible;
}

void ghCopyAttr(GhWork* p) {
    p->var_attr = *ghDataCommon->var_attr;
}
