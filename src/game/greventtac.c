#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/greventgenerator.h"
#include "game/grlib.h"
#include "game/ifwork.h"
#include "game/enemy.h"
#include "game/emwork.h"

static HSD_GObj* grEventTacGObj;
static s32 grEventTacDone;

void grEventTac_Start(void)
{
    grEventTacGObj = NULL;
    grEventTacDone = 0;
    CityEvent_ModifyItemFallDesc(1);
}

void grEventTac_Active(struct EvState* gep)
{
    Vec3 tmp;
    EmSpawnDesc p;
    HSD_GObj* g;
    s32 found;

    if (grEventTacDone == 0) {
        if (grEventTacGObj == NULL) {
            p.kind = EMKIND_TAC;
            grGetEventpos(CityEvent_GetCurrentEventposStart(gep) + HSD_Randi(CityEvent_GetCurrentEventposCount(gep)), &p.pos, &p.dir, &p.up);
            p.scale = 1.0f;
            p.spawn_index = -1;
            p.spawn_slot = -1;
            p.spawn_tag = 0;
            p.lifetime = 2000000000;
            p.spawn_param = CityEvent_GetCurrentKeyFrame(gep);
            p.ground_or_air = 0;
            p.bound_radius = (-1.0f);
            grEventTacGObj = Enemy_Create(&p);
            ifCreateEventMessage(&p.pos);
        } else {
            found = 0;
            for (g = HSD_GObjPLinkHead[12]; g != NULL; g = g->next) {
                if (g == grEventTacGObj) {
                    Enemy_GetPos(g, &tmp);
                    ifSetEventMessagePos(&tmp);
                    found = 1;
                    break;
                }
            }
            if (found == 0) {
                CityEvent_EnterFinishState(gep);
                grEventTacDone = 1;
                ifDestroyEventMessage();
            }
        }
    }
}

void grEventTac_Update(void) {
}

void grEventTac_End(void)
{
    grEventTacGObj = NULL;
    grEventTacDone = 0;
    CityEvent_ResetItemFallDesc(1);
}
