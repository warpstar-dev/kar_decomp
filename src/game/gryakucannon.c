#include "types.h"
#include "game/gryaku.h"
#include "game/gryakucannon.h"
#include "game/gryakulib.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "game/gryakuaudio.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/graudio.h"
#include "game/emwork.h"
#include "game/grlib.h"
#include "game/machine.h"

void grYakuCannon_Create(void* ground, s32 data_kind) {
    grYakuCannon_Init(grYakuCreate(Gr_YakuKind_Cannon, data_kind));
}

/* gryakucannon.c kind 48 init (grYakuCannon_Create creates kind 0x30) */

void grYakuCannon_Init(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuCannonParam* d = u->data->param.cannon;
    u->lc.cannon.userInfo[0].gobj = NULL;
    u->lc.cannon.userInfo[0].timer = 0;
    u->lc.cannon.userInfo[1].gobj = NULL;
    u->lc.cannon.userInfo[1].timer = 0;
    u->lc.cannon.userInfo[2].gobj = NULL;
    u->lc.cannon.userInfo[2].timer = 0;
    u->lc.cannon.userInfo[3].gobj = NULL;
    u->lc.cannon.userInfo[3].timer = 0;
    u->lc.cannon.userInfo[4].gobj = NULL;
    u->lc.cannon.userInfo[4].timer = 0;
    u->lc.cannon.userInfo[5].gobj = NULL;
    u->lc.cannon.userInfo[5].timer = 0;
    u->lc.cannon.userInfo[6].gobj = NULL;
    u->lc.cannon.userInfo[6].timer = 0;
    u->lc.cannon.userInfo[7].gobj = NULL;
    u->lc.cannon.userInfo[7].timer = 0;
    u->lc.cannon.userInfo[8].gobj = NULL;
    u->lc.cannon.userInfo[8].timer = 0;
    u->lc.cannon.userInfo[9].gobj = NULL;
    u->lc.cannon.userInfo[9].timer = 0;
    u->lc.cannon.head = 0;
    u->lc.cannon.tail = 0;
    u->lc.cannon.shot_wait = 0;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuCannonIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuCannon_StateTable[] = {
    { { grYakuCannonIdle_Anim, NULL, NULL, NULL } },
    { { grYakuCannonReload_Anim, NULL, NULL, NULL } },
};

/* kind 48 */
GroundYakuFuncs grYakuCannon_Funcs = { grYakuCannon_StateTable, NULL, NULL, NULL, NULL };

void grYakuCannonIdle_Enter(HSD_GObj* gobj) {
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuCannonIdle_Anim(HSD_GObj* gobj)
{
    int i;
    GroundYakuCannonParam* info;
    GroundYaku* d;
    GrGlobal* g;
    GroundYaku* gyp; /* the slot as a base: gyp->lc.cannon.userInfo[0] is slot i */

    d = gobj->user_data;
    info = d->data->param.cannon;
    for (i = d->lc.cannon.head; i != d->lc.cannon.tail; i = (i + 1) % 10) {
        gyp = (GroundYaku*)((u8*)d + i * 8);
        if (gyp->lc.cannon.userInfo[0].timer > 0) {
            gyp->lc.cannon.userInfo[0].timer--;
        }
        if (gyp->lc.cannon.userInfo[0].timer <= 0) {
            g = grGlobalP;
            switch (d->state) {
            case 0:
                if (gyp->lc.cannon.userInfo[0].gobj == NULL) {
                    __assert("gryakucannon.c", 0x93, "gyp->lc.cannon.userInfo[i].gobj");
                }
                if (Machine_IsMachineGObj(gyp->lc.cannon.userInfo[0].gobj)) {
                    MachineGObj_ReleaseFromCannon(gyp->lc.cannon.userInfo[0].gobj, (*g->data->sub_anim_data->cannon)[info->launch_target], info->sfx);
                } else if (gyp->lc.cannon.userInfo[0].gobj->classifier == 0x15) {
                    Enemy_ReleaseFromCannon(gyp->lc.cannon.userInfo[0].gobj, (*g->data->sub_anim_data->cannon)[info->launch_target]);
                    if (d->fgm.idDataNum > 0) {
                        graudio_PlayFgmEntryId(&d->fgm, 0);
                    }
                }
                gyp->lc.cannon.userInfo[0].gobj = NULL;
                gyp->lc.cannon.userInfo[0].timer = 0;
                d->lc.cannon.head++;
                d->lc.cannon.head %= 10;
                d->lc.cannon.shot_wait = info->shot_wait;
                Gr_StateChange(gobj->user_data, 1, -1, -1, 0, 0.0f, 1.0f, 0.0f);
                break;
            case 1:
                break;
            }
        }
    }
}

void grYakuCannonReload_Anim(HSD_GObj* gobj)
{
    int i;
    GroundYakuCannonParam* info;
    GroundYaku* d;
    GrGlobal* g;
    GroundYaku* e;

    d = getYaku(gobj);
    d->lc.cannon.shot_wait--;
    if (d->lc.cannon.shot_wait <= 0) {
        Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 1.0f, 0.0f);
    }
    d = gobj->user_data;
    info = d->data->param.cannon;
    for (i = d->lc.cannon.head; i != d->lc.cannon.tail; i = (i + 1) % 10) {
        e = (GroundYaku*)((u8*)d + i * 8);
        if (e->lc.cannon.userInfo[0].timer > 0) {
            e->lc.cannon.userInfo[0].timer--;
        }
        if (e->lc.cannon.userInfo[0].timer <= 0) {
            g = grGlobalP;
            switch (d->state) {
            case 0:
                if (e->lc.cannon.userInfo[0].gobj == NULL) {
                    __assert("gryakucannon.c", 0x93, "gyp->lc.cannon.userInfo[i].gobj");
                }
                if (Machine_IsMachineGObj(e->lc.cannon.userInfo[0].gobj)) {
                    MachineGObj_ReleaseFromCannon(e->lc.cannon.userInfo[0].gobj, (*g->data->sub_anim_data->cannon)[info->launch_target], info->sfx);
                } else if (e->lc.cannon.userInfo[0].gobj->classifier == 0x15) {
                    Enemy_ReleaseFromCannon(e->lc.cannon.userInfo[0].gobj, (*g->data->sub_anim_data->cannon)[info->launch_target]);
                    if (d->fgm.idDataNum > 0) {
                        graudio_PlayFgmEntryId(&d->fgm, 0);
                    }
                }
                e->lc.cannon.userInfo[0].gobj = NULL;
                e->lc.cannon.userInfo[0].timer = 0;
                d->lc.cannon.head++;
                d->lc.cannon.head %= 10;
                d->lc.cannon.shot_wait = info->shot_wait;
                Gr_StateChange(gobj->user_data, 1, -1, -1, 0, 0.0f, 1.0f, 0.0f);
                break;
            case 1:
                break;
            }
        }
    }
}

static inline s32 cannonQueueShiftOne(GroundYaku* gyp, u32 i)
{
    s32 j = i;
    i = (j + 1) % 10;
    gyp->lc.cannon.userInfo[j] = gyp->lc.cannon.userInfo[i];
    return i;
}
static inline void cannonQueueDropPriority(GroundYaku* gyp) {
    s32 i;
    gyp->lc.cannon.tail = (--gyp->lc.cannon.tail >= 0) ? gyp->lc.cannon.tail : 9;
    for (i = gyp->lc.cannon.tail; i != gyp->lc.cannon.head;) {
        if (gyp->lc.cannon.userInfo[i].gobj->classifier == 0x15) {
            fn_Enemy_DestroyGObj(gyp->lc.cannon.userInfo[i].gobj);
            break;
        }
        i = (--i >= 0) ? i : 9;
    }
    while (i != gyp->lc.cannon.tail) {
        i = cannonQueueShiftOne(gyp, i);
    }
}
s32 gryakucannon_EnqueueUser(HSD_GObj* gobj, HSD_GObj* user) {
    GroundYakuCannonParam* info;
    GroundYaku* gyp = gobj->user_data;

    if ((gyp->lc.cannon.tail + 1) % 10 == gyp->lc.cannon.head) {
        switch (user->classifier) {
        case 0x10:
            cannonQueueDropPriority(gyp);
            break;
        case 0x15:
            return 0;
        }
    }
    info = gyp->data->param.cannon;
    gyp->lc.cannon.userInfo[gyp->lc.cannon.tail].gobj = user;
    gyp->lc.cannon.userInfo[gyp->lc.cannon.tail].timer = info->user_timer;
    gyp->lc.cannon.tail++;
    gyp->lc.cannon.tail %= 10;
    return 1;
}

void gryakucannon_GetReferencePositionAndVectors(HSD_GObj* gobj, Vec3* pos, Vec3* a, Vec3* b) {
    GroundYakuCannonParam* d = ((GroundYaku*) gobj->user_data)->data->param.cannon;
    grGetPartsTranslate(d->joint_index, pos);
    grGetPartsAxisZ(d->joint_index, a);
    grGetPartsAxisY(d->joint_index, b);
}

void gryakucannon_GetLaunchAnimJoint(HSD_GObj* gobj, struct HSD_AnimJoint** out) {
    *out = (*grGlobalP->data->sub_anim_data->cannon)[((GroundYaku*) gobj->user_data)->data->param.cannon->launch_target];
}

void gryakucannon_ReplaceQueuedUserGobj(HSD_GObj* gobj, HSD_GObj* old, HSD_GObj* new) {
    GroundYaku* u = gobj->user_data;
    s32 i;
    for (i = u->lc.cannon.head; i != u->lc.cannon.tail; i = (i + 1) % 10) {
        if (u->lc.cannon.userInfo[i].gobj == old) {
            u->lc.cannon.userInfo[i].gobj = new;
            return;
        }
    }
    __assert("gryakucannon.c", 0x15C, "0");
}
