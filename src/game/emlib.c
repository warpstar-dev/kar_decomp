#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/enemy.h"
#include "game/iflib.h"
#include "game/hitcoll.h"
#include "game/rider.h"
#include "game/lbcblist.h"

void Enemy_GetPos(HSD_GObj* gobj, Vec3* out) {
    *out = ((EmWork*)gobj->user_data)->pos;
}

void Enemy_GetCenter(HSD_GObj* gobj, Vec3* out) {
    EmWork* p = gobj->user_data;
    if (p->data->model->count <= 2) {
        *out = p->pos;
    } else if (p->joints[2] != NULL) {
        JObj_GetWorldPosition(p->joints[2], NULL, out);
    } else {
        *out = p->pos;
    }
}

s32 Enemy_GetSpawnSlot(HSD_GObj* gobj)
{
    return ((EmWork*)gobj->user_data)->spawn_slot;
}

/* the enemy model's joint 2, else its root joint 0 */
struct HSD_JObj* fn_Enemy_GetCaptureJObj(HSD_GObj* gobj) {
    struct HSD_JObj** j = ((EmWork*)gobj->user_data)->joints;
    if (j[2] != NULL) {
        return j[2];
    }
    return j[0];
}

void Enemy_GetVel(HSD_GObj* gobj, Vec3* out) {
    *out = ((EmWork*)gobj->user_data)->vel;
}

s32 Enemy_GetKind(HSD_GObj* gobj)
{
    return ((EmWork*)gobj->user_data)->kind;
}

f32 Enemy_CanDespawn(HSD_GObj* gobj) {
    EmWork* u;
    s32 r;
    r = 0;
    u = gobj->user_data;
    if (u->cone_state == 2 && u->lifetime < 0) {
        s32 k = u->kind;
        if ((k > -1 && k < EMKIND_VCL_BROOM) || k == EMKIND_YAKU_GORDO) {
            switch (u->state) {
            case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
            case 11: case 12:
                r = 1;
                break;
            case 9: case 10: case 13:
                r = 0;
                break;
            default:
                r = 1;
                break;
            }
            if (u->hidden) {
                r = 0;
            }
        }
    }
    return r;
}

void Enemy_GetDirUp(HSD_GObj* gobj, Vec3* a, Vec3* b) {
    EmWork* p = gobj->user_data;
    *a = p->dir;
    *b = p->up;
}

void EventActor_EnableRendering(HSD_GObj* gobj) {
    ((EmWork*)gobj->user_data)->render_disabled = 0;
}

void EventActor_DisableRendering(HSD_GObj* gobj) {
    ((EmWork*)gobj->user_data)->render_disabled = 1;
}

s32 EventActor_IsInhalable(HSD_GObj* gobj) {
    EmWork* u = gobj->user_data;
    s32 kind = u->kind;
    switch (kind) {
    case EMKIND_GORDO:
    case EMKIND_GORDO_ST:
    case EMKIND_GORDO_ST2:
        return 0;
    }
    if (kind < EMKIND_VCL_BROOM) {
        if (u->rider_gobj != NULL || u->render_disabled) {
            return 0;
        }
        return 1;
    }
    return 0;
}

void Enemy_DestroyInhaled(HSD_GObj* gobj, s32 x) {
    EmWork* p = gobj->user_data;
    Enemy_StartAttackerAccelBonus(p, x);
    Enemy_AddHitIcon(p, x);
    EventActor_Destroy(gobj);
}

s32 Enemy_GetCopyKind(HSD_GObj* gobj)
{
    return ((EmWork*)gobj->user_data)->attr.copy_kind;
}

void Enemy_Show(HSD_GObj* gobj) {
    EmWork* u = gobj->user_data;
    Enemy_ShowJObj(gobj->hsd_obj);
    if (u->linked_enemy != NULL) {
        Enemy_ShowJObj(u->linked_enemy->hsd_obj);
    }
    Game_ShowEnemyAbility(gobj);
    u->visible = 1;
}

void Enemy_Hide(HSD_GObj* gobj) {
    EmWork* u = gobj->user_data;
    Enemy_HideJObj(gobj->hsd_obj);
    if (u->linked_enemy != NULL) {
        Enemy_HideJObj(u->linked_enemy->hsd_obj);
    }
    Game_HideEnemyAbility(gobj);
    u->visible = 0;
}

void Enemy_GetSplinePos(HSD_GObj* gobj, s32* a, f32* b)
{
    EmWork* p = gobj->user_data;
    *a = p->pass.spline_idx;
    *b = p->pass.spline_param;
}

struct HSD_Spline* Enemy_GetSpline(HSD_GObj* gobj)
{
    return ((EmWork*)gobj->user_data)->pass.spline;
}

struct HSD_Spline* Enemy_GetOppSpline(HSD_GObj* gobj)
{
    return ((EmWork*)gobj->user_data)->pass.opp_spline;
}

s32 Enemy_IsLiveGObj(HSD_GObj* n)
{
    s32 r = 0;
    if (n != NULL) {
        HSD_GObj* it;
        for (it = HSD_GObjPLinkHead[12]; it != NULL; it = it->next) {
            if (n == it) {
                r = 1;
                break;
            }
        }
    }
    return r;
}

s32 EnemyGObj_GetGimmickMode(HSD_GObj* gobj)
{
    EmWork* p = gobj->user_data;
    return (f32)p->attr.var_gimmick_mode;
}

HSD_GObj* Enemy_OnInhale(HSD_GObj* gobj, HSD_GObj* target)
{
    Vec3 pos;
    Vec3 tgt;
    Vec3 d;
    HSD_GObj* r = target;
    EmWork* p = target->user_data;

    switch (p->kind) {
    case EMKIND_SWORD:
    case EMKIND_SWORD_ST:
    case EMKIND_SWORD_ST2:
        break;
    case EMKIND_CAPPY:
    case EMKIND_CAPPY_ST:
    case EMKIND_CAPPY_ST2:
        p->inhale_ply = RiderGObj_GetPly(gobj);
        p->inhaled = 1;
        RiderGObj_GetCenter(gobj, &pos);
        Enemy_GetCenter(target, &tgt);
        d.x = pos.x - tgt.x;
        d.y = pos.y - tgt.y;
        d.z = pos.z - tgt.z;
        if (PSVECMag(&d) > 8.0f) {
            r = emCappy_TakeHat(target);
            if (r == NULL) {
                r = target;
            } else if (r != target) {
                emCappyLoseHat_Enter(target->user_data);
            }
        }
        break;
    case EMKIND_SCARFY:
    case EMKIND_GORDO:
    case EMKIND_SCARFY_ST:
    case EMKIND_GORDO_ST:
    case EMKIND_SCARFY_ST2:
    case EMKIND_GORDO_ST2:
        r = NULL;
        p->inhale_ply = RiderGObj_GetPly(gobj);
        p->inhaled = 1;
        break;
    case EMKIND_TAC:
    case EMKIND_DYNA:
    case EMKIND_METEO:
        r = NULL;
        p->inhale_ply = RiderGObj_GetPly(gobj);
        p->inhaled = 1;
        break;
    }
    return r;
}

void Enemy_ReleaseFromCannon(HSD_GObj* gobj, struct HSD_AnimJoint* a)
{
    EmWork* q;
    HSD_GObj* o;
    EmWork* p = gobj->user_data;

    if (p->yaku_gobj != NULL) {
        p->yaku_gobj = NULL;
    }
    o = p->gobj;
    q = o->user_data;
    Enemy_ShowJObj(o->hsd_obj);
    if (q->linked_enemy != NULL) {
        Enemy_ShowJObj(q->linked_enemy->hsd_obj);
    }
    Game_ShowEnemyAbility(o);
    q->visible = 1;
    HurtData_EndIntangibility(p->coll);
    ((EmWork*)p->gobj->user_data)->render_disabled = 0;
    emSuperJump_Enter(p, a, -1, 0.0f);
}

void Enemy_ReleaseFromYaku(HSD_GObj* gobj, Vec3* v)
{
    EmWork* p = gobj->user_data;
    f32 f;

    p->vel = *v;
    if (p->yaku_gobj != NULL) {
        p->yaku_gobj = NULL;
    }
    EnemyPath_Init(p);
    Enemy_ClearAccelAndVelocity(p);
    ((EmWork*)p->gobj->user_data)->render_disabled = 0;
    HurtData_EndIntangibility(p->coll);
    if (p->ground_or_air == 1) {
        Enemy_UpdateGravity(p);
        f = p->attr.gravity;
        p->accel.x = p->gravity_dir.x * f;
        p->accel.y = p->gravity_dir.y * f;
        p->accel.z = p->gravity_dir.z * f;
    }
    if (p->yaku_release_cb != NULL) {
        p->yaku_release_cb(p);
    } else {
        EventActor_Destroy(p->gobj);
    }
}

void fn_Enemy_DestroyGObj(HSD_GObj* gobj) {
    EventActor_Destroy(gobj);
}

void Enemy_SetTransform(HSD_GObj* gobj, Vec3* a, Vec3* b, Vec3* c)
{
    EmWork* p = gobj->user_data;
    if (a != NULL) {
        p->pos = *a;
    }
    if (c != NULL) {
        p->dir = *c;
    }
    if (b != NULL) {
        p->up = *b;
    }
    Enemy_SetOrientation(p, (Vec3*)(&p->dir), (Vec3*)(&p->up));
}

HitObject* EventActorGObj_GetHurtData(HSD_GObj* gobj)
{
    return ((EmWork*)gobj->user_data)->coll;
}

void Enemy_GetMarkerPos(HSD_GObj* gobj, Vec3* out)
{
    EmWork* p = gobj->user_data;
    HSD_JObj* j = ((void**)p->joints)[p->attr.marker_joint];
    if (j != NULL) {
        JObj_GetWorldPosition(j, NULL, out);
        out->y = 0.1f * (p->attr.marker_height * p->scale) + out->y;
    } else {
        *out = p->pos;
        out->y = 0.1f * (1.75f * (p->attr.marker_height * p->scale)) + out->y;
    }
}

s32 Enemy_CanBeLockedOn(HSD_GObj* gobj) {
    return !((EmWork*) gobj->user_data)->no_lock_on;
}

void Enemy_AddCallback(HSD_GObj* gobj, void* key, void (*cb)(void* key)) {
    EmWork* ud = gobj->user_data;
    ud->cb_list = lbCbListAdd(ud->cb_list, key, cb);
}

void Enemy_RemoveCallback(HSD_GObj* gobj, void* key) {
    EmWork* ud = gobj->user_data;
    ud->cb_list = lbCbListRemove(ud->cb_list, key);
}

f32 Enemy_GetFrameRate(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    return p->frame_rate;
}

char* fn_Enemy_GetKindFilename(s32 id) {
    return Enemy_GetFilename(id);
}

void Enemy_SetDamageTotal(HSD_GObj* gobj, s32 damage_total) {
    ((EmWork*)gobj->user_data)->damage_total = damage_total;
}

s32 Enemy_GetDamageTotal(HSD_GObj* gobj)
{
    return ((EmWork*)gobj->user_data)->damage_total;
}

s32 Enemy_IsCountedKind(s32 k)
{
    s32 r = 0;
    if (k > -1 && k < 0x4F) {
        switch (k) {
        case 0x7:
        case 0x13:
        case 0x1F:
        case 0x2B:
        case 0x37:
        case 0x43:
        case 0x48:
        case 0x49:
        case 0x4A:
            r = 0;
            break;
        default:
            r = 1;
            break;
        }
    }
    return r;
}

s32 fn_EnemyGObj_IsCountedKind(HSD_GObj* gobj)
{
    s32 r = 0;
    if (gobj != NULL) {
        r = Enemy_IsCountedKind(((EmWork*)gobj->user_data)->kind);
    }
    return r;
}

s32 EnemyGObj_IsDynaLanding(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    if (p->kind == EMKIND_DYNA) {
        s32 k = p->state;
        if (k == 0xF || k == 0x10) {
            return 1;
        }
    }
    return 0;
}
