#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbarealight.h"
#include "game/lbvector.h"
#include "msl/runtime.h"
#include "game/dbmap.h"
#include "game/lbarealightuser.h"

static LbAreaLightUser* lbAreaLightUserList;

void lbarealight_InitUser(void) {
    lbAreaLightUserList = NULL;
}

LbAreaLightUser* lbarealight_CreateUser(void) {
    LbAreaLightUser* n = HSD_ObjAlloc(&lbAreaLightUser_alloc_data);
    n->next = lbAreaLightUserList;
    lbAreaLightUserList = n;
    return n;
}

void lbarealight_FreeUser(LbAreaLightUser* item) {
    LbAreaLightUser* it;

    if (lbAreaLightUserList == item) {
        lbAreaLightUserList = item->next;
    } else {
        for (it = lbAreaLightUserList; it != NULL; it = it->next) {
            if (it->next == item) {
                it->next = item->next;
                goto done;
            }
        }
        OSReport("not find Free!! alup = %x\n", item);
        __assert("lbarealightuser.c", 0x43, "0");
    }
done:
    HSD_ObjFree(&lbAreaLightUser_alloc_data, item);
}

void lbarealight_AddUserLight(LbAreaLightList* l, LbAreaLight* src, Vec3* v, f32 w) {
    s32 n = l->count;
    s32 pos = n;
    s32 i;

    for (i = 0; i < n; i++) {
        if (src->prio > l->e[i].light->prio) {
            pos = i;
            break;
        }
    }
    if (pos >= 10) {
        return;
    }
    if (n >= 10) {
        l->count = 9;
    }
    for (i = l->count; i > pos; i--) {
        l->e[i] = l->e[i - 1];
    }
    l->e[pos].light = src;
    l->e[pos].w = w;
    if (v != NULL) {
        l->e[pos].v = *v;
    }
    l->count++;
}

#define K_ONE 1.0f

void GXColor_Lerp(GXColor* a, GXColor* b, GXColor* out, f32 t) {
    f32 s = K_ONE - t;
    out->r = a->r * s + b->r * t;
    out->g = a->g * s + b->g * t;
    out->b = a->b * s + b->b * t;
    out->a = a->a * s + b->a * t;
}

void lbarealight_BlendUserLights(LbAreaLightUser* o) {
    LbAreaLightParam b0;
    LbAreaLightParam blk;
    s32 ok;
    LbAreaLightList* l;
    LbAreaLightEntry* ambient0;
    LbAreaLightEntry* ambient1;
    s32 i;
    LbAreaLightEntry* diffuse0;
    LbAreaLightEntry* diffuse1;
    LbAreaLightEntry* c = NULL;

    l = &o->list;
    diffuse1 = NULL;
    diffuse0 = NULL;
    ambient1 = NULL;
    ambient0 = NULL;
    for (i = 0; i < l->count; i++) {
        if (l->e[i].light->flag & LbALFlag_Ambient) {
            if (ambient0 == NULL) {
                ambient0 = &l->e[i];
            } else {
                ambient1 = &l->e[i];
                break;
            }
        }
    }
    for (i = 0; i < l->count; i++) {
        if (l->e[i].light->flag & LbALFlag_Diffuse) {
            if (diffuse0 == NULL) {
                diffuse0 = &l->e[i];
            } else {
                diffuse1 = &l->e[i];
                break;
            }
        }
    }
    for (i = 0; i < l->count; i++) {
        if (l->e[i].light->flag & 4) {
            c = &l->e[i];
            break;
        }
    }
    ok = 0;
    if (ambient0 != NULL && diffuse0 != NULL) {
        ok = 1;
    }
    if (!ok) {
        __assert("lbarealightuser.c", 0xBE, "ambient0 && diffuse0");
    }
    o->flag = 3;
    if (c != NULL) {
        o->flag |= 4;
        o->var_priority = c->light->var_priority;
    }
    lbAreaLightTypeFuncTable[ambient0->light->type].get_param(o, ambient0, &b0);
    lbAreaLightTypeFuncTable[diffuse0->light->type].get_param(o, diffuse0, &o->param);
    if ((ambient0->light->flag & 8) && K_ONE != ambient0->w) {
        if (ambient1 == NULL) {
            __assert("lbarealightuser.c", 0xD2, "ambient1");
        }
        lbAreaLightTypeFuncTable[ambient1->light->type].get_param(o, ambient1, &blk);
        GXColor_Lerp(&blk.ambient, &b0.ambient, &b0.ambient, ambient0->w);
    }
    if ((diffuse0->light->flag & 0x30) && K_ONE != diffuse0->w) {
        if (diffuse1 == NULL) {
            __assert("lbarealightuser.c", 0xD8, "diffuse1");
        }
        lbAreaLightTypeFuncTable[diffuse1->light->type].get_param(o, diffuse1, &blk);
        if (diffuse0->light->flag & 0x10) {
            GXColor_Lerp(&blk.diffuse.color, &o->param.diffuse.color, &o->param.diffuse.color, diffuse0->w);
        }
        if (diffuse0->light->flag & 0x20) {
            lbvector_Lerp(&blk.diffuse.pos, &o->param.diffuse.pos, &o->param.diffuse.pos, diffuse0->w);
        }
    }
    o->param.ambient = b0.ambient;
    if (c != NULL) {
        lbAreaLightTypeFuncTable[c->light->type].get_param(o, c, &blk);
        if (c->light->flag & 0x10) {
            blk.diffuse_a.color.a = blk.diffuse_a.color.a * c->w;
        }
        o->param.diffuse_a = blk.diffuse_a;
    }
}

void fn_lbarealightuser_Update(struct LbAreaLightUser* a, struct Vec3* b) {
    lbarealight_UpdateUser(a, b);
}

void lbarealight_UpdateUser(LbAreaLightUser* o, Vec3* v) {
    LbAreaLight* it;

    o->pos = *v;
    o->list.count = 0;
    for (it = lbAreaLightRoot->list; it != NULL; it = it->next) {
        if (it->enabled) {
            if (lbAreaLightTypeFuncTable[it->type].test != NULL) {
                lbAreaLightTypeFuncTable[it->type].test(o, it);
            }
        }
    }
    if (lbAreaLightRoot->cb != NULL) {
        lbAreaLightRoot->cb(o);
    }
    lbarealight_BlendUserLights(o);
}

/* an area light user's blended ambient / diffuse colour and light vector (dbGroundLightGetAmbDif's when dbGroundLightIsEditing says so) */
void lbarealight_GetUserAmbDif(LbAreaLightUser* o, GXColor* amb, GXColor* dif, Vec3* pos) {
    if (dbGroundLightIsEditing() != 0) {
        dbGroundLightGetAmbDif(amb, dif, pos);
    } else {
        *amb = o->param.ambient;
        *dif = o->param.diffuse.color;
        *pos = o->param.diffuse.pos;
    }
}

/* an area light user's second colour / vector (param.diffuse_a) and var_priority, when a flag-4 light reaches it (flag & 4) */
s32 lbarealight_GetUserDifA(LbAreaLightUser* o, GXColor* a, Vec3* v, u8* c) {
    if (dbGroundLightGetDifA(a, v) != 0) {
        return 1;
    }
    if (o->flag & 4) {
        *a = o->param.diffuse_a.color;
        *v = o->param.diffuse_a.pos;
        *c = o->var_priority;
        return 1;
    }
    return 0;
}

LbAreaLightUser* lbarealight_GetUserList(void) {
    return lbAreaLightUserList;
}
