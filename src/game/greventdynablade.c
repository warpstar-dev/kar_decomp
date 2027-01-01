#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/greventgenerator.h"
#include "game/itdata.h"
#include "game/lbvector.h"
#include "game/ifwork.h"
#include "game/grlib.h"
#include "game/emwork.h"
#include "game/enemy.h"

static s32 grEventDynaBladeSpawnNum; /* Dyna Blades spawned so far */
static HSD_GObj* grEventDynaBladeGObj;
static s32 grEventDynaBladeDamage; /* damage taken */
static s32 grEventDynaBladeDone;
static u8 grEventDynaBladePosOrder[20]; /* the eventpos order */

void grEventDynaBlade_Start(struct EvState* gep)
{
    s32 i;
    u8* p;
    u8 tmp;
    s32 r;

    grEventDynaBladeGObj = NULL;
    grEventDynaBladeDone = 0;
    grEventDynaBladeDamage = 0;
    grEventDynaBladeSpawnNum = 0;
    itBeginDynabladeEvent();
    CityEvent_ModifyItemFallDesc(0);
    for (i = 0; i < 20; i++) {
        grEventDynaBladePosOrder[i] = i + CityEvent_GetCurrentEventposStart(gep);
    }
    for (i = CityEvent_GetCurrentEventposCount(gep) - 1; i > 1; i--) {
        r = HSD_Randi(i + 1);
        tmp = grEventDynaBladePosOrder[i];
        grEventDynaBladePosOrder[i] = grEventDynaBladePosOrder[r];
        grEventDynaBladePosOrder[r] = tmp;
    }
}

void grEventDynaBlade_Active(struct EvState* gep)
{
    Vec3 tmp;
    EmSpawnDesc p;
    HSD_GObj* g;
    s32 found;
    u32 end;
    f32 ang;

    if (grEventDynaBladeDone == 0) {
        if (grEventDynaBladeGObj == NULL) {
            p.kind = EMKIND_DYNA;
            grGetEventpos(grEventDynaBladePosOrder[grEventDynaBladeSpawnNum], &p.pos, &p.dir, &p.up);
            p.up.x = 0.0f;
            p.up.y = 1.0f;
            p.up.z = 0.0f;
            lbvector_CrossNormalize(&p.up, &p.dir, &tmp);
            lbvector_CrossNormalize(&tmp, &p.up, &p.dir);
            ang = 6.283185307179586 * HSD_Randf();
            lbvector_RotateAboutAxis(&p.dir, &p.up, ang);
            p.scale = 1.0f;
            p.spawn_index = -1;
            p.spawn_slot = -1;
            p.spawn_tag = 0;
            p.lifetime = 2000000000;
            CityEvent_GetStateElapsedFrames(gep);
            CityEvent_GetCurrentKeyFrame(gep);
            end = CityEvent_GetCurrentKeyFrame(gep);
            p.spawn_param = end - CityEvent_GetStateElapsedFrames(gep);
            p.ground_or_air = 0;
            p.bound_radius = (-1.0f);
            grEventDynaBladeGObj = Enemy_Create(&p);
            Enemy_SetDamageTotal(grEventDynaBladeGObj, grEventDynaBladeDamage);
            ifCreateEventMessage(&p.pos);
            grEventDynaBladeSpawnNum++;
        } else {
            found = 0;
            for (g = HSD_GObjPLinkHead[12]; g != NULL; g = g->next) {
                if (g == grEventDynaBladeGObj) {
                    found = 1;
                    break;
                }
            }
            if (found == 0) {
                ifDestroyEventMessage();
                end = CityEvent_GetCurrentKeyFrame(gep);
                if (CityEvent_GetStateElapsedFrames(gep) >= end || grEventDynaBladeDamage >= 100000) {
                    CityEvent_EnterFinishState(gep);
                    grEventDynaBladeDone = 1;
                }
                grEventDynaBladeGObj = NULL;
            } else {
                grEventDynaBladeDamage = Enemy_GetDamageTotal(grEventDynaBladeGObj);
            }
        }
    }
}

void grEventDynaBlade_Update(void) {
}

void grEventDynaBlade_End(struct EvState* gep)
{
    s32 i;

    grEventDynaBladeGObj = NULL;
    grEventDynaBladeDone = 0;
    grEventDynaBladeDamage = 0;
    grEventDynaBladeSpawnNum = 0;
    itEndDynabladeEvent();
    CityEvent_ResetItemFallDesc(0);
    for (i = 0; i < 20; i++) {
        grEventDynaBladePosOrder[i] = i + CityEvent_GetCurrentEventposStart(gep);
    }
}
