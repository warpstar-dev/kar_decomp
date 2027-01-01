#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/efglobal.h"
#include "game/effect.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/particle.h"
#include "game/efdata.h"
#include "sysdolphin/baselib/hsdproto.h"

int efPtclOnCreate(HSD_Particle* pp);

HSD_PSUserFunc efPtclUserFunc = { efPtclOnCreate, NULL, NULL };

int efPtclOnCreate(HSD_Particle* pp) {
    HSD_Generator* gp = pp->gen;
    EfObj* o;
    if (gp == NULL) {
        __assert("efcallback.c", 0x24, "gp");
    }
    o = efFindObjByGenerator(gp, NULL);
    if (o == NULL) {
        return 0;
    }
    if (o->jobj != NULL) {
        psSetPointJObj(o->jobj_no, o->jobj);
        pp->pJObjOfs = o->jobj_no;
    }
    if (o->c80) {
        pp->vel.x = o->vel.x;
        pp->vel.y = o->vel.y;
        pp->vel.z = o->vel.z;
        pp->vel_flags |= 1;
    }
    if (o->c40) {
        pp->kind |= 2;
        pp->fric = o->fric;
    }
    if (o->c20) {
        pp->vel2.x = o->vel2.x;
        pp->vel2.y = o->vel2.y;
        pp->vel2.z = o->vel2.z;
        pp->fric2 = o->fric2;
        pp->vel_flags |= 2;
    }
    return 0;
}

void efOnChildGenerator(HSD_Generator* g, HSD_Generator* p, s32 unused, s32 q) {
    EfObj* src = efFindObjByGenerator(g, NULL);
    EfObj* o;
    if (src != NULL) {
        psSetUserFunc(p, &efPtclUserFunc);
        p->callback = efOnGeneratorEnd;
        o = efCreatePtclObj(q, p, -1, 0);
        if (o != NULL) {
            efSetParent(o, src);
            if (src->on_child != NULL) {
                src->on_child(o, q);
            }
        }
    }
}

void efOnGeneratorEnd(HSD_Generator* gp) {
    EfObj* prev;
    EfObj* o = efFindObjByGenerator(gp, &prev);
    if (o != NULL) {
        if (o->user_gobj != NULL) {
            HSD_GObjFree(o->user_gobj);
        }
        if (o->ref_count != 0) {
            o->u.gen.gp = NULL;
            return;
        }
        if (o->parent != NULL && efUnrefObj(o->parent) != 0) {
            effect_FindEntryByOwnerKey(o->id, &prev);
        }
        efUnlinkObj(o, prev);
        efFreeObj(o);
    }
}
