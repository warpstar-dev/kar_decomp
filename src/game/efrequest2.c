#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "game/efglobal.h"
#include "game/efdata.h"
#include "game/efrequest.h"
#include "game/efanime.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbvector.h"
#include "game/effect.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/efrequest2.h"
#include "sysdolphin/baselib/mtx.h"
#include "game/vecinline.h"

/* lbvector.c writes the angles to a Vec3; HSD_JObjSetRotation takes them from this Quaternion */
void lbVector_EulerAnglesFromPartialONB(Quaternion* result_angles, Vec3* dir, Vec3* up);

void efModelEndTimerProc(HSD_GObj* gobj) {
    EfGlobal* gl = &efGlobal;
    EfUser* u = gobj->user_data;
    void* saved = gl->cur_gobj;
    gl->cur_gobj = gobj;
    u->end_timer++;
    if (u->end_timer >= u->end_frames) {
        if (u->kill_at_end) {
            efKillByKey(u->ep->id);
        } else {
            efDestroyByKey(u->ep->id);
        }
    }
    gl->cur_gobj = saved;
}

void efModelEndAnimProc(HSD_GObj* gobj) {
    EfGlobal* gl = &efGlobal;
    void* saved;
    EfUser* u;
    u = gobj->user_data;
    saved = gl->cur_gobj;
    gl->cur_gobj = gobj;
    if (efModelIsAnimEnd(gobj) != 0) {
        if (u->kill_at_end) {
            efKillByKey(u->ep->id);
        } else {
            efDestroyByKey(u->ep->id);
        }
    }
    gl->cur_gobj = saved;
}

char String__efrequest2_c[] = "efrequest2.c";

/* kind 0x5A5B9's model: one bare joint (scale 1) */
HSD_Joint var_efBlankModelJoint = { NULL, 0, NULL, NULL, NULL, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, NULL, NULL };
EfModel var_efBlankModel = { &var_efBlankModelJoint };

void efModelSetEndMode(EfObj* ep, s32 mode, s32 flag, s32 end_frames) {
    HSD_GObj* gobj;
    EfUser* eup;
    if (ep == NULL) {
        __assert(String__efrequest2_c, 0x244, "ep");
    }
    if (ep->is_model) {
        gobj = ep->u.gobj;
        if (gobj == NULL) {
            __assert(String__efrequest2_c, 0x24A, "gobj");
        }
        eup = gobj->user_data;
        if (eup == NULL) {
            __assert(String__efrequest2_c, 0x24C, "eup");
        }
        if (eup->proc != NULL) {
            HSD_GObjProc_RemoveProc(eup->proc);
        }
        switch (mode) {
        case 0:
            eup->proc = NULL;
            break;
        case 1:
            eup->proc = HSD_GObj_SetupProc(gobj, efModelEndTimerProc, 0xB);
            eup->end_timer = 0;
            eup->end_frames = end_frames;
            break;
        case 2:
            eup->proc = HSD_GObj_SetupProc(gobj, efModelEndAnimProc, 0xB);
            break;
        }
        eup->kill_at_end = flag;
    }
}

HSD_GObj* efCreateUserGObj(s32 a) {
    HSD_GObj* g;
    EfUser* d;
    d = efAllocUser();
    if (d == NULL) {
        return NULL;
    }
    g = (HSD_GObj*)GObj_Create(0x19, 0x10, 0);
    if (g != NULL) {
        GObj_InitUserData(g, 0x19, efFreeUser, d);
        efInitUser(d, a, g);
    }
    return g;
}

void* efLoadModelJoint(u32 kind)
{
    EfModel* m;
    if (kind == 0x5A5B9) {
        m = &var_efBlankModel;
    } else {
        m = efGetModelData(kind);
        if (m == NULL || m->joint == NULL) {
            OSReport("not found effect model data(kind=%d)\n", kind);
            __assert(String__efrequest2_c, 0x2ad, "0");
            return NULL;
        }
    }
    return HSD_JObjLoadJoint(m->joint);
}

EfObj* efModelCreateGObj(u32 kind, s32 group, s32 alt)
{
    HSD_GObj* g;
    void* j;
    EfObj* r;

    g = (HSD_GObj*)efCreateUserGObj(kind);
    if (g == NULL) {
        return NULL;
    }
    j = efLoadModelJoint(kind);
    if (j == NULL) {
        HSD_GObjFree(g);
        return NULL;
    }
    GObj_AddObject(g, HSD_GObj_JObjKind, j);
    r = efCreateModelObj(kind, g, group, alt);
    if (r == NULL) {
        HSD_GObjFree(g);
        return NULL;
    }
    ((EfUser*) g->user_data)->ep = r;
    g->render_cb = efModelGX;
    return r;
}

static void efUpdateFollowJObj(HSD_GObj* g) {
    EfUser* u = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    Vec3 t;
    Quaternion q;
    Vec3 s;
    s32 bad;
    f32 x;
    f32 k;
    if (u->flags & 1) {
        HSD_JObjSetupMatrix(u->jobj);
        HSD_MtxGetTranslate(u->jobj->mtx, &t);
        if (u->flags & 0x100) {
            t.x += u->ofs.x;
            t.y += u->ofs.y;
            t.z += u->ofs.z;
        }
        HSD_JObjSetTranslate(j, &t);
    }
    if (u->flags & 2) {
        HSD_JObjSetupMatrix(u->jobj);
        HSD_MtxGetRotation(u->jobj->mtx, &q);
        HSD_JObjSetRotation(j, &q);
    }
    if (u->flags & 4) {
        HSD_JObjSetupMatrix(u->jobj);
        HSD_MtxGetScale(u->jobj->mtx, &s);
        bad = 0;
        x = s.x;
        if (x < 0.0f) {
            x = -x;
        }
        if (x < (k = 1e-05f)) {
            s.x = k;
            bad = 1;
        }
        x = s.y;
        if (x < 0.0f) {
            x = -x;
        }
        if (x < (k = 1e-05f)) {
            s.y = k;
            bad = 1;
        }
        x = s.z;
        if (x < 0.0f) {
            x = -x;
        }
        if (x < (k = 1e-05f)) {
            s.z = k;
            bad = 1;
        }
        if (bad) {
            OSReport("Warning: effect request scale is zero. (kind=%d)\n", u->kind);
        }
        x = u->scale;
        s.x *= x;
        s.y *= x;
        s.z *= x;
        HSD_JObjSetScale(j, &s);
    } else {
        HSD_JObjSetScaleX(j, u->scale);
        HSD_JObjSetScaleY(j, u->scale);
        HSD_JObjSetScaleZ(j, u->scale);
    }
}

void efUpdateFollowCObj(HSD_GObj* g) {
    HSD_JObj* j;
    EfUser* u;
    Vec3 pos;
    Vec3 up;
    Vec3 ev;
    Vec3 right;
    Quaternion q;
    u = g->user_data;
    j = g->hsd_obj;
    if (u->flags & 0x10) {
        HSD_CObjGetEyePosition(u->cobj, (Vec3*)&pos);
        if (u->flags & 0x100) {
            pos.x += u->ofs.x;
            pos.y += u->ofs.y;
            pos.z += u->ofs.z;
        }
        HSD_JObjSetTranslate(j, &pos);
    }
    if (u->flags & 0x20) {
        HSD_CObjGetEyeVector(u->cobj, (Vec3*)&ev);
        HSD_CObjGetUpVector(u->cobj, (Vec3*)&up);
        right = vecCross(&up, &ev);
        if (PSVECMag((Vec3*)&right) > 0.0001f) {
            lbvector_NormalizeWithAxisFallback((Vec3*)&right, (Vec3*)&right);
            up = vecCross(&ev, &right);
            if (PSVECMag((Vec3*)&up) > 0.0001f) {
                lbvector_NormalizeWithAxisFallback((Vec3*)&up, (Vec3*)&up);
                lbVector_EulerAnglesFromPartialONB(&q, &ev, &up);
                HSD_JObjSetRotation(j, &q);
            }
        }
    }
}

void efSetTransRot(EfObj* ep, Vec3* t, Vec3* r) {
    HSD_GObj* u = ep->u.gobj;
    EfUser* d = u->user_data;
    HSD_JObj* j = u->hsd_obj;
    if (t != NULL) {
        HSD_JObjSetTranslate(j, t);
    }
    if (r != NULL) {
        HSD_JObjSetRotationX(j, r->x);
        HSD_JObjSetRotationY(j, r->y);
        HSD_JObjSetRotationZ(j, r->z);
    }
    d->flags = 0;
}

void efSetOrientation(EfObj* ep, struct Vec3* a, struct Vec3* b, struct Vec3* c) {
    HSD_GObj* u = ep->u.gobj;
    EfUser* d = u->user_data;
    JObj_SetOrientationMtx(u->hsd_obj, b, c, a, 1.0f);
    d->flags = 0;
}

void efSetOrientationMtx(EfObj* ep, struct Vec3* a, struct Vec3* b, struct Vec3* c, f32 f) {
    HSD_GObj* u = ep->u.gobj;
    EfUser* d = u->user_data;
    JObj_SetOrientationMtx(u->hsd_obj, b, c, a, f);
    d->flags = 0;
}

void EffectModel_AttachToJObj(EfObj* ep, void* a, u32 flags) {
    HSD_GObj* u = ep->u.gobj;
    EfUser* d = u->user_data;
    d->flags = flags;
    if (flags & 7) {
        HSD_GObj_SetupProc(u, efUpdateFollowJObj, 0xB);
        d->jobj = a;
    }
    if (flags & 0x30) {
        d->cobj = a;
    }
}

void efSetOffset(EfObj* ep, Vec3* v) {
    EfUser* d = ep->u.gobj->user_data;
    if (v != NULL) {
        d->flags |= 0x100;
        d->ofs = *v;
    } else {
        d->flags &= ~0x100;
    }
}

void efSetScale(EfObj* ep, f32 f) {
    HSD_GObj* u = ep->u.gobj;
    HSD_JObj* j = u->hsd_obj;
    EfUser* d = u->user_data;
    if (f < 1e-05f) {
        f = 1.0f;
    }
    d->scale = f;
    if (j != NULL) {
        HSD_JObjSetScaleX(j, f);
        HSD_JObjSetScaleY(j, f);
        HSD_JObjSetScaleZ(j, f);
    }
}

void efSetVel(EfObj* ep, Vec3* v, f32 fric) {
    ep->c80 = 1;
    ep->vel = *v;
    if (fric > 0.0f) {
        ep->c40 = 1;
        ep->fric = fric;
    }
}

void efSetSecondVel(EfObj* ep, Vec3* v, f32 f) {
    ep->c20 = 1;
    ep->vel2 = *v;
    ep->fric2 = f;
}
