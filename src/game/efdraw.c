#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efglobal.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/grlib.h"
#include "game/efdata.h"
#include "game/effect.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/efrequest.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/psdisp.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include <sysdolphin/baselib/jobj.h>

void efDrawModels(HSD_GObj* gobj, u32 pass) {
    EfObj* o;
    HSD_GObj* g;
    HSD_CObj* c;
    EfUser* u;
    void* t;
    HSD_GObj* saved;
    HSD_GObj* g2;
    EfObj* o2;
    EfUser* u2;
    void* t2;
    HSD_GObj* s2;
    if (efIsModelHidden() != 0) {
        return;
    }
    c = HSD_CObjGetCurrent();
    if (grIsEffectFogOn() != 0) {
        grEnableFog();
    } else {
        grDisableFog();
    }

    for (g = HSD_GObjPLinkHead[16]; g != NULL; g = g->next) {
        u = g->user_data;
        if (u == NULL) {
            continue;
        }
        if (!u->var_fog) {
            continue;
        }
        o = u->ep;
        if (o->no_fog) {
            continue;
        }
        if (u->only != NULL && u->only != c) {
            continue;
        }
        if (u->except != NULL && u->except == c) {
            continue;
        }
        if (o != NULL && efIsGroupHidden(o->group) != 0) {
            continue;
        }
        t = efGlobal.tbl[o->group].only;
        if (t != NULL && t != c) {
            continue;
        }
        if (g->render_cb == NULL) {
            continue;
        }
        if (pass == 0) {
            efUpdateFollowCObj(g);
        }
        saved = hsdGObj_current_render;
        hsdGObj_current_render = g;
        g->render_cb(g, pass);
        hsdGObj_current_render = saved;
    }
    grDisableFog();

    for (g2 = HSD_GObjPLinkHead[16]; g2 != NULL; g2 = g2->next) {
        u2 = g2->user_data;
        if (u2 == NULL) {
            continue;
        }
        if (u2->var_fog) {
            continue;
        }
        o2 = u2->ep;
        if (o2->no_fog) {
            continue;
        }
        if (u2->only != NULL && u2->only != c) {
            continue;
        }
        if (u2->except != NULL && u2->except == c) {
            continue;
        }
        if (o2 != NULL && efIsGroupHidden(o2->group) != 0) {
            continue;
        }
        t2 = efGlobal.tbl[o2->group].only;
        if (t2 != NULL && t2 != c) {
            continue;
        }
        if (g2->render_cb == NULL) {
            continue;
        }
        if (pass == 0) {
            efUpdateFollowCObj(g2);
        }
        s2 = hsdGObj_current_render;
        hsdGObj_current_render = g2;
        g2->render_cb(g2, pass);
        hsdGObj_current_render = s2;
    }
    grEnableFog();
}

void efDrawModelsNoFog(HSD_GObj* gobj, u32 pass) {
    EfObj* o;
    HSD_GObj* g;
    HSD_CObj* c;
    EfUser* u;
    void* t;
    HSD_GObj* saved;
    if (efIsModelHidden() != 0) {
        return;
    }
    c = HSD_CObjGetCurrent();
    grDisableFog();

    for (g = HSD_GObjPLinkHead[16]; g != NULL; g = g->next) {
        u = g->user_data;
        if (u == NULL) {
            continue;
        }
        
        o = u->ep;
        if (!o->no_fog) {
            continue;
        }
        if (u->only != NULL && u->only != c) {
            continue;
        }
        if (u->except != NULL && u->except == c) {
            continue;
        }
        if (o != NULL && efIsGroupHidden(o->group) != 0) {
            continue;
        }
        t = efGlobal.tbl[o->group].only;
        if (t != NULL && t != c) {
            continue;
        }
        if (g->render_cb == NULL) {
            continue;
        }
        if (pass == 0) {
            efUpdateFollowCObj(g);
        }
        saved = hsdGObj_current_render;
        hsdGObj_current_render = g;
        g->render_cb(g, pass);
        hsdGObj_current_render = saved;
    }
    grEnableFog();
}

void efModelGX(HSD_GObj* gobj, u32 pass) {
    HSD_GObj_JObjCallback(gobj, pass);
}

void efDrawPtcl(HSD_GObj* unused, u32 a) {
    HSD_CObj* c;
    EfEntry* e;
    s32 i;
    u32 mask;
    u32 fog;
    s32 m;
    if (efIsPtclHidden() == 0) {
        c = HSD_CObjGetCurrent();
        mask = 0;
        e = efGlobal.tbl;
        for (i = 0; i < 0x206; e++, i++) {
            if (e->used && e->only != NULL && e->only != c) {
                mask |= 1 << e->linkNo;
            }
        }
        fog = efGlobal.dispLinkMask & ~mask;
        if (grIsEffectFogOn() != 0) {
            grEnableFog();
            psSetFog(grGetFog());
        } else {
            grDisableFog();
            psRemoveFog();
        }
        if (a == 0) {
            m = 0;
        } else if (a == 1) {
            m = 1;
        } else {
            m = 2;
        }
        psDispParticles(fog, m);
        psRemoveFog();
        grEnableFog();
    }
}

void efDrawMenuPtcl(HSD_GObj* unused, u32 a) {
    HSD_CObj* c;
    EfEntry* e;
    s32 i;
    u32 mask;
    s32 m;
    if (efIsPtclHidden() == 0) {
        psRemoveFog();
        c = HSD_CObjGetCurrent();
        mask = 0;
        e = efGlobal.tbl;
        for (i = 0; i < 0x206; e++, i++) {
            if (e->used && e->only != NULL && e->only != c) {
                mask |= 1 << e->linkNo;
            }
        }
        mask = efGlobal.dispLinkMask & ~mask;
        if (a == 0) {
            m = 0;
        } else if (a == 1) {
            m = 1;
        } else {
            m = 2;
        }
        psDispParticles(mask, m);
    }
}

void efDrawAssemblyPtcl(HSD_GObj* unused, u32 a) {
    s32 m;
    if (efIsPtclHidden() == 0) {
        psRemoveFog();
        HSD_CObjGetCurrent();
        if (a == 0) {
            m = 0;
        } else if (a == 1) {
            m = 1;
        } else {
            m = 2;
        }
        psDispParticles(2, m);
    }
}

void efDrawEndingPtcl(HSD_GObj* gobj, u32 mode) {
    if (efIsPtclHidden() == 0) {
        s32 m;
        u32 v;
        EfEntry* e;
        s32 i;
        u32 mask;
        HSD_CObj* cobj;
        psRemoveFog();
        cobj = HSD_CObjGetCurrent();
        mask = 0;
        e = efGlobal.tbl;
        for (i = 0; i < 0x206; e++, i++) {
            if (e->used && e->only != NULL && e->only != cobj) {
                mask |= 1 << e->linkNo;
            }
        }
        v = efGlobal.dispLinkMask & ~mask;
        if (mode == 0) {
            m = 0;
        } else if (mode == 1) {
            m = 1;
        } else {
            m = 2;
        }
        psDispParticles(v, m);
    }
}

void efPushchargeStarGX(HSD_GObj* gobj, u32 pass) {
    if (HSD_JObjGetFlags(gobj->hsd_obj) & 0x10) {
        return;
    }
    if (pass == 0) {
        EfUser* p = gobj->user_data;
        Vec3 eye;
        HSD_JObj* j;
        f32 d;
        HSD_CObjGetEyeVector(HSD_CObjGetCurrent(), &eye);
        HSD_JObjSetupMatrix(p->fade.joint);
        HSD_JObjSetupMatrix(p->fade.joint2);
        j = p->fade.joint;
        d = eye.x * j->mtx[0][1] + eye.y * j->mtx[1][1] + eye.z * j->mtx[2][1];
        if (d < 0.0f) {
            d = -d;
        }
        {
            f32 c = d;
            f32 s;
            if (d > 1.0f) {
                c = 1.0f;
            }
            s = 0.75f * c + 0.25f;
            HSD_JObjSetScaleY(p->fade.joint2, s);
        }
    }
    HSD_GObj_JObjCallback(gobj, pass);
}
