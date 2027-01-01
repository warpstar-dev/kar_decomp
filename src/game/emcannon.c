#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/emwork.h"
#include "game/hitcoll.h"
#include "game/grlib.h"

void emCannon_Enter(EmWork* p) {
    Vec3 a;
    Vec3 b;
    p->no_lock_on = 1;
    if (p->kind < EMKIND_TAC) {
        p->ground_or_air = 1;
        Enemy_ClearAccelAndVelocity(p);
        HurtData_BeginIntangibility(p->coll);
        EventActor_DisableRendering(p->gobj);
        Enemy_Hide(p->gobj);
        grGetYakuReferencePositionAndVectors(p->yaku_gobj, &p->pos, &a, &b);
        Enemy_SetOrientation(p, &a, &b);
        Enemy_ActionStateChange(p, 0xD, 0.0f, 0x11, 1.0f, 0.0f);
        if (p->linked_enemy != NULL) {
            Enemy_ActionStateChange(p->linked_enemy->user_data, 0xE, 0.0f, 0, 1.0f, 0.0f);
        }
    }
}
