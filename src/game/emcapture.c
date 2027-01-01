#include "game/enemy.h"
#include "types.h"
#include "game/emcommonstate.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "game/emwork.h"
#include "game/lbairride.h"
#include "game/hitcoll.h"
#include "game/rider.h"
#include <sysdolphin/baselib/jobj.h>
#include "game/iflib.h"

void EventActor_OnCapture(EmWork* u, struct HSD_GObj* rider, s32 inhaled_slot) {
    Vec3 v;

    u->no_lock_on = 1;
    u->rider_gobj = rider;
    EventActor_DisableRendering(u->gobj);
    Enemy_FlushCollMotion(u);
    HurtData_BeginIntangibility(u->coll);
    u->ply = RiderGObj_GetPly(rider);
    u->inhaled_slot = inhaled_slot;
    if (u->linked_enemy != NULL) {
        ((EmWork*)u->linked_enemy->user_data)->vel = u->vel;
    }
    Enemy_ClearAccelAndVelocity(u);
    if (emKindDescTable[u->kind]->capture != NULL) {
        emKindDescTable[u->kind]->capture(u);
    }
    Game_DestroyEnemyAbility(u->gobj);
    if (emCommonData->hold_scale_limit < u->data->attr->size * u->scale) {
        RiderGObj_CalcInhaledOffset(u->rider_gobj, &v, u->inhaled_slot);
        u->hold_dist0 = PSVECMag(&v);
        u->hold_dist = u->hold_dist0;
        u->hold_scale = 1.0f;
        u->hold_scale_min = emCommonData->hold_scale_limit / (u->data->attr->size * u->scale);
        u->hold_scaling = 1;
    } else {
        u->hold_scaling = 0;
    }
    u->inhale_timer = 0;
    Enemy_ActionStateChange(u, 10, 0.0f, 0x10, 1.5f,
                0.0f);
}

void emCapture_Phys(EmWork* p) {
    Vec3 v;
    HSD_JObj* jobj;
    s32 i;

    for (i = 0; i < 2; i++) {
        if ((jobj = p->aim[i].jobj) != NULL) {
            HSD_JObjGetTranslation(jobj, &v);
            v.x = p->pos.x + v.x;
            v.y = p->pos.y + v.y;
            v.z = p->pos.z + v.z;
            JObj_SetOrientationMtx(p->aim[i].jobj, &p->aim[i].dir, &p->aim[i].up, &v, p->scale);
        }
    }
}

void emCapture_Coll(EmWork* p) {
    p->inhale_timer++;
    if (p->inhale_timer > 120) {
        EventActor_Destroy(p->gobj);
    }
}

void emCapture_PostColl(EmWork* p) {
    Vec3 b;
    Vec3 a;
    Vec3 d;
    HSD_JObj* jobj;
    f32 s;

    RiderGObj_GetInhaledPos(p->rider_gobj, &a, p->inhaled_slot);
    Enemy_GetCenter(p->gobj, &b);
    d.x = a.x - b.x;
    d.y = a.y - b.y;
    d.z = a.z - b.z;
    p->pos.x += d.x;
    p->pos.y += d.y;
    p->pos.z += d.z;
    if (p->hold_scaling == 0) {
        return;
    }
    RiderGObj_CalcInhaledOffset(p->rider_gobj, &d, p->inhaled_slot);
    p->hold_dist = PSVECMag(&d);
    if (p->hold_dist < 0.001f) {
        p->hold_dist = 0.001f;
    }
    p->hold_scale = (1.0f - p->hold_scale_min) * (p->hold_dist / p->hold_dist0) + p->hold_scale_min;
    jobj = fn_Enemy_GetCaptureJObj(p->gobj);
    if (jobj == NULL) {
        return;
    }
    s = p->hold_scale;
    d.z = s;
    d.y = s;
    d.x = s;
    HSD_JObjSetScale(jobj, &d);
    switch (p->kind) {
    case 6:
    case 0x1E:
    case 0x36:
        HSD_JObjSetScale(p->joints[8], &d);
        break;
    }
}
