#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efglobal.h"
#include "game/efrequest.h"
#include "game/effect.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/particle.h"
#include "game/efdata.h"
#include "sysdolphin/baselib/gobj.h"

/* sets the render callback of a model effect's GObj (efRequest passes efPushchargeStarGX) */
void efSetRenderCb(EfObj* ep, void (*cb)(struct HSD_GObj*, u32)) {
    HSD_GObj* q;
    if (ep->is_model) {
        q = ep->u.gobj;
        if (q != NULL) {
            q->render_cb = cb;
        }
    }
}

void efSetPly(EfObj* ep, s32 ply) {
    ep->ply = ply;
}

EfObj* efCreatePtcl(s32 kind, s32 group) {
    HSD_Generator* g;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGenerator(efGlobal.tbl[group].linkNo, kind / 10000, kind);
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclAtPos(s32 kind, s32 group, Vec3* v) {
    HSD_Generator* g;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGenerator(efGlobal.tbl[group].linkNo, kind / 10000, kind);
    if (g != NULL) {
        if (g->appsrt != NULL) {
            g->appsrt->translate.x = v->x;
            g->appsrt->translate.y = v->y;
            g->appsrt->translate.z = v->z;
            g->appsrt->var_billboard = 0;
        } else {
            g->pos.x = v->x;
            g->pos.y = v->y;
            g->pos.z = v->z;
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclOnJObj(s32 kind, s32 group, HSD_JObj* jobj) {
    HSD_Generator* g;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGeneratorOnJObj(efGetGroupLinkNo(group), kind / 10000, kind, jobj);
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclAtJObj(s32 kind, s32 group, HSD_JObj* jobj) {
    HSD_Generator* g;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGeneratorAtJObj(efGetGroupLinkNo(group), kind / 10000, kind, jobj);
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclAtPosSRT(s32 kind, s32 group, Vec3* v) {
    HSD_Generator* g;
    HSD_psAppSRT* q;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGenerator(efGetGroupLinkNo(group), kind / 10000, kind);
    if (g != NULL) {
        q = g->appsrt;
        if (q == NULL) {
            q = psAddGeneratorAppSRT_begin(g, 0);
        }
        if (q != NULL) {
            q->gp = g;
            if (v != NULL) {
                q->translate.x = v->x;
                q->translate.y = v->y;
                q->translate.z = v->z;
            }
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclAtPosRot(s32 kind, s32 group, Vec3* v, Vec3* w) {
    HSD_Generator* g;
    HSD_psAppSRT* q;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGenerator(efGetGroupLinkNo(group), kind / 10000, kind);
    if (g != NULL) {
        q = g->appsrt;
        if (q == NULL) {
            q = psAddGeneratorAppSRT_begin(g, 0);
        }
        if (q != NULL) {
            q->gp = g;
            if (v != NULL) {
                q->translate.x = v->x;
                q->translate.y = v->y;
                q->translate.z = v->z;
                q->rot.x = w->x;
                q->rot.y = w->y;
                q->rot.z = w->z;
            }
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclFollowPos(s32 kind, s32 group, HSD_JObj* jobj) {
    HSD_Generator* g;
    HSD_psAppSRT* q;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGeneratorOnJObj(efGetGroupLinkNo(group), kind / 10000, kind, jobj);
    if (g != NULL) {
        q = g->appsrt;
        if (q == NULL) {
            q = psAddGeneratorAppSRT_begin(g, 0);
        }
        if (q != NULL) {
            q->gp = g;
            g->type = (g->type & ~0x3E00) | 0x800;
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclFollowPosRot(s32 kind, s32 group, HSD_JObj* jobj) {
    HSD_Generator* g;
    HSD_psAppSRT* q;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGeneratorOnJObj(efGetGroupLinkNo(group), kind / 10000, kind, jobj);
    if (g != NULL) {
        q = g->appsrt;
        if (q == NULL) {
            q = psAddGeneratorAppSRT_begin(g, 0);
        }
        if (q != NULL) {
            q->gp = g;
            g->type = (g->type & ~0x3E00) | 0x2800;
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclFollowSRT(s32 kind, s32 group, HSD_JObj* jobj) {
    HSD_Generator* g;
    HSD_psAppSRT* q;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGeneratorOnJObj(efGetGroupLinkNo(group), kind / 10000, kind, jobj);
    if (g != NULL) {
        q = g->appsrt;
        if (q == NULL) {
            q = psAddGeneratorAppSRT_begin(g, 0);
        }
        if (q != NULL) {
            q->gp = g;
            g->type = (g->type & ~0x3E00) | 0x3800;
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclFollowScale(s32 kind, s32 group, HSD_JObj* jobj) {
    HSD_Generator* g;
    HSD_psAppSRT* q;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGeneratorOnJObj(efGetGroupLinkNo(group), kind / 10000, kind, jobj);
    if (g != NULL) {
        q = g->appsrt;
        if (q == NULL) {
            q = psAddGeneratorAppSRT_begin(g, 0);
        }
        if (q != NULL) {
            q->gp = g;
            g->type = (g->type & ~0x3E00) | 0x1000;
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

EfObj* efCreatePtclFollowPosScale(s32 kind, s32 group, HSD_JObj* jobj) {
    HSD_Generator* g;
    HSD_psAppSRT* q;
    if (efCheckToCreate(kind) == 0) {
        return NULL;
    }
    g = psCreateGeneratorOnJObj(efGetGroupLinkNo(group), kind / 10000, kind, jobj);
    if (g != NULL) {
        q = g->appsrt;
        if (q == NULL) {
            q = psAddGeneratorAppSRT_begin(g, 0);
        }
        if (q != NULL) {
            q->gp = g;
            g->type = (g->type & ~0x3E00) | 0x1800;
        }
    }
    if (g != NULL) {
        psSetUserFunc(g, &efPtclUserFunc);
        g->callback = efOnGeneratorEnd;
        return efCreatePtclObj(kind, g, group, 0);
    }
    return NULL;
}

s32 efLib_Cb_DPtcl(s32 unused0, s32 unused1, s32 id, HSD_JObj* c) {
    EfObj* r = efCreatePtclOnJObj(id, efGlobal.cur_group, c);
    HSD_GObj* e;
    if (r != NULL) {
        e = efGlobal.cur_gobj;
        if (e != NULL && HSD_GObjGetId(e) == 0x19) {
            efSetParent(r, ((EfUser*)e->user_data)->ep);
        }
    }
    return 0;
}

s32 efLib_Cb_SPtcl(s32 unused0, s32 unused1, s32 id, HSD_JObj* c) {
    EfObj* r = efCreatePtclAtJObj(id, efGlobal.cur_group, c);
    HSD_GObj* e;
    if (r != NULL) {
        e = efGlobal.cur_gobj;
        if (e != NULL && HSD_GObjGetId(e) == 0x19) {
            efSetParent(r, ((EfUser*)e->user_data)->ep);
        }
    }
    return 0;
}
