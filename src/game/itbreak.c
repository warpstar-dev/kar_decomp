#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/hitcoll.h"
#include "game/itwork.h"
#include "game/iflib.h"
#include "game/itcommonstate.h"
#include "game/efdata.h"

void Box_Break(HSD_GObj* g) {
    ItWork* p = g->user_data;
    s32 i;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    HurtData_BeginIntangibility(p->coll);
    Item_SetDespawnPauseFlag(p);
    Item_ActionStateChange(g, 1, 0, 0.0f, 1.0f, 0.0f);
    p->effect_key = Box_RequestHitEffect(g, 1);
    Box_PlayBreakSFX(p);
    fn_Game_DestroyBoxCt(g);
    Item_HideModel(g);
    Item_FreeShadow(p);
    if (p->content_kind != -2) {
        Box_SpawnItems(p);
        for (i = 0; i < 4; i++) {
            if (p->spawned[i] != 0) {
                Item_SetPickupWait(p->spawned[i], itCommonParam->drop_respawn_timer);
            }
        }
    }
    p->break_timer = 8;
}

void itBreak_Anim(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    s32 i;
    s32 any;
    if (efIsEffectKeyActive(p->effect_key) != 1) {
        if (p->break_timer > 0) {
            p->break_timer -= 1;
            if (p->break_timer == 0) {
                Item_DisableTrigger(gobj);
            }
        } else {
            any = 0;
            for (i = 0; i < 4; i++) {
                if (p->spawned[i] != 0) {
                    any = 1;
                    break;
                }
            }
            if (any == 0) {
                Item_Destroy(gobj);
            }
        }
    }
}

void itBreak_Phys(struct HSD_GObj* gobj)
{
}

void itBreak_Coll(struct HSD_GObj* gobj)
{
}

void itBreak_PostColl(struct HSD_GObj* gobj)
{
}
