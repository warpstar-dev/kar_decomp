#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/wnlib.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/wnwork.h"
#include "game/lbcamera.h"

typedef struct { u32 key; HSD_GObj* g; } Ent;

s32 wnCountByOwner(s32 kind, HSD_GObj* owner) {
    HSD_GObj* g;
    s32 n = 0;
    for (g = HSD_GObjPLinkHead[14]; g != NULL; g = g->next) {
        WnWork* p = g->user_data;
        if (p->kind == kind && owner == p->owner && !p->expired) {
            n++;
        }
    }
    return n;
}

HSD_GObj* wnGetOldestByOwner(s32 kind, HSD_GObj* owner) {
    Ent buf[256];
    Ent* e = buf;
    HSD_GObj* g;
    s32 n = 0;
    s32 i;
    s32 best;
    u32 max;
    for (g = HSD_GObjPLinkHead[14]; g != NULL; g = g->next) {
        WnWork* p = g->user_data;
        if (p->kind == kind && owner == p->owner && !p->expired) {
            e->g = g;
            n++;
            e->key = p->frame;
            e++;
        }
    }
    if (n != 0) {
        max = buf[0].key;
        best = 0;
        for (i = 1; i < n; i++) {
            if (buf[i].key > max) {
                max = buf[i].key;
                best = i;
            }
        }
        return buf[best].g;
    }
    return NULL;
}

void wnDespawnGObj(HSD_GObj* gobj) {
    wnDespawn(gobj->user_data);
}

s32 WeaponGObj_GetOwnerPly(HSD_GObj* gobj) {
    HSD_GObj* owner = ((WnWork*)gobj->user_data)->owner;
    if (owner != NULL) {
        switch (HSD_GObjGetId(owner)) {
        case 0x11:
            return RiderGObj_GetPly(owner);
        case 0x10:
            return MachineGObj_GetRiderPly(owner);
        }
    }
    return 5;
}

/* the weapon's hit object */
struct HitObject* WeaponGObj_GetHurtData(HSD_GObj* gobj)
{
    return ((WnWork*)gobj->user_data)->coll;
}

struct HSD_GObj* WeaponGObj_GetOwner(HSD_GObj* gobj)
{
    return ((WnWork*)gobj->user_data)->owner;
}

s32 WeaponGObj_CanOwnerHit(HSD_GObj* g) {
    return ((WnWork*)g->user_data)->owner_can_hit;
}

s32 WeaponGObj_CanTeamHit(HSD_GObj* g) {
    return ((WnWork*)g->user_data)->team_can_hit;
}

s32 WeaponGObj_IsHitlag(HSD_GObj* g) {
    return ((WnWork*)g->user_data)->hitlag;
}

s32 WeaponGObj_IsHitlagVictim(HSD_GObj* g) {
    return ((WnWork*)g->user_data)->hitlag_victim;
}

HitAtkRec* WeaponGObj_GetAtkRec(HSD_GObj* g) {
    return &((WnWork*)g->user_data)->atk_rec;
}

s32 WeaponGObj_GetKind(HSD_GObj* gobj)
{
    return ((WnWork*)gobj->user_data)->kind;
}

s32 wnIsInView(WnWork* p, struct HSD_CObj* cobj) {
    p->in_view = lbcamera_IsSphereVisible(cobj, &p->joint_pos, p->scale * p->common.radius, 5.0f);
    return p->in_view;
}
