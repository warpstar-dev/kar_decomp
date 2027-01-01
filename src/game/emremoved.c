#include "types.h"
#include "game/emwork.h"
#include "game/hitcoll.h"
#include "game/enemy.h"
#include "game/emcommonstate.h"
#include "dolphin/mtxtypes.h"
#include "game/efrequest.h"

void Enemy_EnterRemoved(EmWork* u) {
    u->no_lock_on = 1;
    Enemy_ClearAccelAndVelocity(u);
    Enemy_ActionStateChange(u, 9, 0.0f, 0x10, 1.0f,
                0.0f);
    switch (u->kind) {
    case 0x48:
    case 0x49:
    case 0x4A:
        u->state_frames = -600;
        break;
    default:
        Enemy_Hide(u->gobj);
        u->state_frames = 0;
        break;
    }
    EventActor_DisableRendering(u->gobj);
    HurtData_BeginIntangibility(u->coll);
    Enemy_FlushCollMotion(u);
}

static inline void stopEffects(EmWork* u) {
    Vec3 pos;
    if (u->death_effect != -1) {
        Enemy_GetCenter(u->gobj, &pos);
        efRequest(u->gobj, u->death_effect, 0, 100, &pos);
        u->death_effect = -1;
    }
    if (u->death_sfx != -1) {
        Enemy_PlaySFX(u, u->death_sfx, 0);
        u->death_sfx = -1;
    }
}

void emRemoved_Anim(EmWork* p) {
    switch (p->kind) {
    case 0x48:
    case 0x49:
    case 0x4A:
        if (EventActor_JObjCheck(p) != 0 && p->state_frames < 0) {
            Enemy_Hide(p->gobj);
            stopEffects(p);
            p->state_frames = 600;
        }
        break;
    }
    if (p->state_frames == 0) {
        stopEffects(p);
    }
    p->state_frames++;
    if (p->state_frames > 120) {
        EventActor_Destroy(p->gobj);
    }
}
