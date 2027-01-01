#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "game/gryaku.h"
#include "game/emwork.h"

void grYakuEnemyMoverMove_Anim(HSD_GObj* gobj);

static void grYakuEnemyMoverWait_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    data->lc.breakFloorKind59.wait_timer--;
    if (data->lc.breakFloorKind59.wait_timer <= 0) {
        Gr_StateChange(gobj->user_data, 1, -1, -1, 0, 0.0f, 0.0f, 0.0f);
    }
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuEnemyMover_StateTable[] = {
    { { grYakuEnemyMoverWait_Anim, NULL, NULL, NULL } },
    { { grYakuEnemyMoverMove_Anim, NULL, NULL, NULL } },
};

/* kind 59 */
GroundYakuFuncs var_grYakuEnemyMover_Funcs = { var_grYakuEnemyMover_StateTable, NULL, NULL, NULL, NULL };

static inline s32 notZero(Vec3 v) {
    if (v.x >= 9.99999975e-06f || v.x <= -9.99999975e-06f ||
        v.y >= 9.99999975e-06f || v.y <= -9.99999975e-06f ||
        v.z >= 9.99999975e-06f || v.z <= -9.99999975e-06f) {
        return 0;
    }
    return 1;
}

static inline void flip(GroundYaku* p, f32 f) {
    p->lc.breakFloorKind59.wait_timer = p->data->param.breakFloorKind59->end_wait;
    p->lc.breakFloorKind59.velocity.x = -p->lc.breakFloorKind59.velocity.x;
    p->lc.breakFloorKind59.velocity.y = -p->lc.breakFloorKind59.velocity.y;
    p->lc.breakFloorKind59.velocity.z = -p->lc.breakFloorKind59.velocity.z;
    p->lc.breakFloorKind59.to_end1 = !p->lc.breakFloorKind59.to_end1;
    Gr_StateChange((void*)p, 0, -1, -1, 0, f, f, f);
}

void grYakuEnemyMoverMove_Anim(HSD_GObj* gobj) {
    GroundYaku* o = gobj->user_data;
    Vec3 pos;
    Vec3 tgt;
    Vec3 a;
    Vec3 b;
    Vec3 d;
    Vec3* src;

    Enemy_GetPos(o->lc.breakFloorKind59.enemy_gobj, &pos);
    Enemy_GetDirUp(o->lc.breakFloorKind59.enemy_gobj, &a, &b);
    pos.x += o->lc.breakFloorKind59.velocity.x;
    pos.y += o->lc.breakFloorKind59.velocity.y;
    pos.z += o->lc.breakFloorKind59.velocity.z;
    if (o->lc.breakFloorKind59.to_end1) {
        src = &o->lc.breakFloorKind59.endpoint[1];
    } else {
        src = &o->lc.breakFloorKind59.endpoint[0];
    }
    tgt = *src;
    d.x = tgt.x - pos.x;
    d.y = tgt.y - pos.y;
    d.z = tgt.z - pos.z;
    if (notZero(d) || o->lc.breakFloorKind59.velocity.x * d.x + o->lc.breakFloorKind59.velocity.y * d.y + o->lc.breakFloorKind59.velocity.z * d.z <= 0.0f) {
        Enemy_SetTransform(o->lc.breakFloorKind59.enemy_gobj, &tgt, &b, &a);
        flip(gobj->user_data, 0.0f);
    } else {
        Enemy_SetTransform(o->lc.breakFloorKind59.enemy_gobj, &pos, &b, &a);
    }
}

