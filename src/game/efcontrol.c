#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efglobal.h"
#include "game/efrequest.h"
#include "game/efrequest2.h"
#include "game/efanime.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/plclearchecker.h"
#include "sysdolphin/baselib/mobj.h"
#include "game/efcontrol.h"

/* efcontrol.c: gives the ep a model GObj to run callbacks on (its own for a model effect, else a fresh one in
   ep->user_gobj whose eup->ep is the ep), installs procs a / b on it and calls cb(gobj, args) (efRequest passes its
   EfArgs). */
HSD_GObj* efControlSetup(EfObj* ep, HSD_GObjEvent a, HSD_GObjEvent b, void (*cb)(HSD_GObj*, EfArgs*), EfArgs* arg) {
    HSD_GObj* r;
    if (ep == NULL) {
        __assert("efcontrol.c", 0x23, "ep");
    }
    if (ep->is_model) {
        r = ep->u.gobj;
    } else {
        if (ep->u.gen.gp == NULL) {
            __assert("efcontrol.c", 0x2D, "ep->u.gen.gp");
        }
        if (ep->user_gobj != NULL) {
            HSD_GObjFree(ep->user_gobj);
        }
        ep->user_gobj = r = efCreateUserGObj(-1);
        if (r != NULL) {
            ((EfUser*)r->user_data)->ep = ep;
        }
    }
    if (r != NULL) {
        if (a != NULL) {
            HSD_GObj_SetupProc(r, a, 4);
        }
        if (b != NULL) {
            HSD_GObj_SetupProc(r, b, 0xB);
        }
        if (cb != NULL) {
            cb(r, arg);
        }
    }
    return r;
}

void efSuikomi_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    p->suikomi.x50 = 6;
    efReqAnim(p->ep, 0, 0.0f);
}

void efSuikomi_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    switch (p->anim_index) {
    case 0:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(p->ep, 1, 0.0f);
            efSetAnimLoop(p->ep);
        }
        break;
    case 1:
        break;
    }
}

void efCopyfire_Init(HSD_GObj* g, EfArgs* a) {
    efReqAnim(((EfUser*)g->user_data)->ep, 0, 0.0f);
}

void efCopyfireEnd_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    efReqAnim(p->ep, 2, 0.0f);
    efModelSetEndMode(p->ep, 2, 0, 0);
}

void efCopyfire_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    EfObj* o = p->ep;
    switch (p->anim_index) {
    case 0:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 1, 0.0f);
            efSetAnimLoop(o);
        }
        break;
    case 1:
    case 2:
    default:
        break;
    }
}

void fn_efCopyfireput_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    efReqAnim(p->ep, 0, 0.0f);
    efSetAnimLoop(p->ep);
}

void fn_efCopyfireput_Think(HSD_GObj* g)
{
}

void fn_efCopyfireputEnd_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    efReqAnim(p->ep, 1, 0.0f);
    efModelSetEndMode(p->ep, 2, 0, 0);
}

void fn_efCopyfireputEnd_Think(HSD_GObj* g)
{
}

void efPlasmaCharge_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    p->spawn.level = 0;
    p->spawn.timer = 0;
}

/* pool words defined after efChargeFade_Init (POOL block there) */
__declspec(section ".sdata2") extern const f32 STRUCT_FLOAT_COUNT_1805E2AF8;
__declspec(section ".sdata2") extern const f32 STRUCT_FLOAT_COUNT_1805E2AFC;
__declspec(section ".sdata2") extern const f32 STRUCT_FLOAT_COUNT_1805E2B00;
__declspec(section ".sdata2") extern const f32 STRUCT_FLOAT_COUNT_1805E2B04;
__declspec(section ".sdata2") extern const f32 STRUCT_FLOAT_COUNT_1805E2B08;

void efPlasmaCharge_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    s32 t;
    p->spawn.level++;
    if (p->spawn.level > 100) {
        p->spawn.level = 100;
    }
    t = STRUCT_FLOAT_COUNT_1805E2B00 + STRUCT_FLOAT_COUNT_1805E2B04 * p->spawn.level / STRUCT_FLOAT_COUNT_1805E2B08;
    p->spawn.timer++;
    if (p->spawn.timer > t) {
        p->spawn.timer = 0;
        efRequest(p->ep->owner, EfKind_P_1_PlasmaA, p->ep->group, 0xC9, p->jobj);
    }
}

#undef HSD_JObjSetMtxDirty

void efChargeFade_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p;
    ((EfUser*)g->user_data)->fade.alpha = 0.0f;
    p = g->user_data;
    p->fade.joint = GObj_GetJObjAtIndex(g, 0);
    p->fade.joint2 = GObj_GetJObjAtIndex(g, 1);
    HSD_JObjSetScaleY(p->fade.joint2, STRUCT_FLOAT_COUNT_1805E2AFC);
}
/* POOL: this file's pool has 1.0f (first read by efMove_Init) and 0.5f (efChargeFade_Init) between efPlasmaCharge_Think's
 * int->float magic and its 12 / -12 / 100, which no literal order gives: the run is defined here, after the extern reads in
 * efPlasmaCharge_Think / efChargeFade_Init (a cast read of 0.5f in efChargeFade_Init is kept in f31 across its calls). Later
 * readers of 1.0f use cast reads (`drift *= 1.0f` must not fold). */
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E2AF8 = 1.0f;
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E2AFC = 0.5f;
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E2B00 = 12.0f;
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E2B04 = -12.0f;
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E2B08 = 100.0f;
/* END POOL */

static inline void* DObjGetMObj(HSD_DObj* d) {
    void* r;
    if (d) {
        r = d->mobj;
    } else {
        r = NULL;
    }
    return r;
}

static inline void setAlpha(HSD_JObj* j, f32 a) {
    HSD_DObj* d = HSD_JObjGetDObj(j);
    if (d != NULL) {
        HSD_MObj* m = DObjGetMObj(d);
        if (m != NULL) {
            HSD_MObjSetAlpha(m, a);
        }
    }
}

void efChargeFade_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    f32 t = plGetCharge(p->ep->ply);
    f32 d = t - p->fade.alpha;
    f32 a;
    HSD_JObj* c;
    if (d > 0.03f) {
        p->fade.alpha += 0.03f;
    } else if (d < -0.03f) {
        p->fade.alpha = p->fade.alpha - 0.03f;
    } else {
        p->fade.alpha = t;
    }
    a = 0.999f * p->fade.alpha;
    setAlpha(j, a);
    if (j == NULL) {
        c = NULL;
    } else {
        c = j->child;
    }
    if (c != NULL) {
        setAlpha(c, a);
    }
}

void efStarshotbroken_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    EfObj* o = p->ep;
    efSetTransRot(o, a->pos, 0);
    efModelSetEndMode(o, 2, 0, 0);
    efReqAnim(o, 0, 0.0f);
    p->drift = *a->vec[0];
}

void efStarshotbroken_Think(HSD_GObj* g) {
    EfUser* p;
    HSD_JObj* j;
    Vec3 t;
    j = g->hsd_obj;
    p = g->user_data;
    HSD_JObjGetTranslation(j, &t);
    t.x = t.x + p->drift.x;
    t.y = t.y + p->drift.y;
    t.z = t.z + p->drift.z;
    HSD_JObjSetTranslate(j, &t);
    p->drift.x *= 0.9f;
    p->drift.y *= 0.9f;
    p->drift.z *= 0.9f;
}

void efMove_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    p->move.pos = *a->pos;
    p->move.up = *a->vec[0];
    p->move.front = *a->vec[1];
    p->move.vel = *a->vec[2];
    JObj_SetOrientationMtx(j, &p->move.front, &p->move.up, &p->move.pos, (*(const f32*)&STRUCT_FLOAT_COUNT_1805E2AF8));
}

void efMove_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    p->move.vel.x *= 0.9f;
    p->move.vel.y *= 0.9f;
    p->move.vel.z *= 0.9f;
    p->move.pos.x = p->move.pos.x + p->move.vel.x;
    p->move.pos.y = p->move.pos.y + p->move.vel.y;
    p->move.pos.z = p->move.pos.z + p->move.vel.z;
    JObj_SetOrientationMtx(j, &p->move.front, &p->move.up, &p->move.pos, (*(const f32*)&STRUCT_FLOAT_COUNT_1805E2AF8));
}

void fn_efCopybombCam_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    p->fade.alpha = 0.0f;
    p->fade.joint = GObj_GetJObjAtIndex(g, 1);
}

static inline HSD_DObj* DObjNext(HSD_DObj* d) {
    HSD_DObj* r;
    if (d) {
        r = d->next;
    } else {
        r = NULL;
    }
    return r;
}

void efCopybombCam_SetFadeAlpha(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = p->fade.joint;
    HSD_DObj* d;
    if (j == NULL) {
        return;
    }
    for (d = j->u.dobj; d != NULL; d = DObjNext(d)) {
        if (d->mobj != NULL) {
            HSD_Material* m = d->mobj->mat;
            if (m != NULL) {
                m->alpha = p->fade.alpha;
            }
        }
    }
}

void efOnpucam_Init(HSD_GObj* g, EfArgs* a) {
    EfUser* p = g->user_data;
    p->fade.alpha = 0.0f;
    p->fade.joint = GObj_GetJObjAtIndex(g, 1);
}

void efOnpucam_SetFadeAlpha(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = p->fade.joint;
    HSD_DObj* d;
    if (j == NULL) {
        return;
    }
    for (d = j->u.dobj; d != NULL; d = DObjNext(d)) {
        if (d->mobj != NULL) {
            HSD_Material* m = d->mobj->mat;
            if (m != NULL) {
                m->alpha = p->fade.alpha;
            }
        }
    }
}

void fn_efHphalf_Init(HSD_GObj* g, EfArgs* a)
{
}

void efHphalf_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    EfObj* o = p->ep;
    switch (p->anim_index) {
    case 0:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 1, 0.0f);
        }
        break;
    case 1:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 2, 0.0f);
            efModelSetEndMode(o, 2, 0, 0);
        }
        break;
    case 2:
    default:
        break;
    }
}

void fn_efCopytornado_Init(HSD_GObj* g, EfArgs* a)
{
}

void efCopytornado_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    EfObj* o = p->ep;
    switch (p->anim_index) {
    case 3:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 4, 0.0f);
            efSetAnimLoop(p->ep);
        }
        break;
    case 0:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 1, 0.0f);
            efSetAnimLoop(p->ep);
        }
        break;
    case 4:
    default:
        break;
    }
}

void efStationfireStart_Init(HSD_GObj* g, EfArgs* a) {
    ((EfUser*)g->user_data)->timer = 0;
}

void efStationfireStart_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    EfObj* o = p->ep;
    p->timer--;
    if (p->timer <= 0) {
        p->timer = 30;
        efRequest(g, EfKind_P_1_StationFireAll, p->ep->group, 0xCD, j);
    }
    switch (p->anim_index) {
    case 0:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 1, 0.0f);
            efSetAnimLoop(o);
        }
        break;
    case 1:
    case 2:
    default:
        break;
    }
}

void fn_efSpinturn_Init(HSD_GObj* g, EfArgs* a)
{
}

void efSpinturn_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    EfObj* o = p->ep;
    switch (p->anim_index) {
    case 3:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 4, 0.0f);
            efSetAnimLoop(o);
        }
        break;
    case 0:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 1, 0.0f);
            efSetAnimLoop(o);
        }
        break;
    }
}

void fn_efPanicspinturn_Init(HSD_GObj* g, EfArgs* a)
{
}

void fn_efPanicspinturn_Think(HSD_GObj* g) {
    EfUser* p = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    EfObj* o = p->ep;
    switch (p->anim_index) {
    case 3:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 4, 0.0f);
            efSetAnimLoop(o);
        }
        break;
    case 0:
        if (JObj_IsAnimPlaying(j) == 0) {
            efReqAnim(o, 1, 0.0f);
            efSetAnimLoop(o);
        }
        break;
    }
}

void efAirwallhit_Init(HSD_GObj* g, EfArgs* a) {
    Vec3* v = a->vec[2];
    ((EfUser*)g->user_data)->drift = *v;
}

void efAirwallhit_Think(HSD_GObj* g) {
    EfUser* p;
    HSD_JObj* j;
    j = g->hsd_obj;
    p = g->user_data;
    HSD_JObjAddTranslationX(j, p->drift.x);
    HSD_JObjAddTranslationY(j, p->drift.y);
    HSD_JObjAddTranslationZ(j, p->drift.z);
    p->drift.x *= (*(const f32*)&STRUCT_FLOAT_COUNT_1805E2AF8);
    p->drift.y *= (*(const f32*)&STRUCT_FLOAT_COUNT_1805E2AF8);
    p->drift.z *= (*(const f32*)&STRUCT_FLOAT_COUNT_1805E2AF8);
}
