#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/itcommonstate.h"
#include "game/lbairride.h"

void itExpire_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    Item_ClearBlinkState(p);
    fn_Item_SetMotionStateMode(g, 0);
    Item_SetDespawnPauseFlag(p);
    Item_ActionStateChange(g, 0, 4, p->damage_frame, 1.0f, 0.0f);
}

void itExpire_Anim(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    if (JObj_IsAnimRewinded(gobj->hsd_obj) == 0 && Item_TickBlinkVisibility(p, 2, 10) == 0) {
        Item_Destroy(gobj);
    }
}

void itExpire_Phys(struct HSD_GObj* gobj)
{
}

void itExpire_Coll(struct HSD_GObj* gobj)
{
}

void itExpire_PostColl(struct HSD_GObj* gobj)
{
}
