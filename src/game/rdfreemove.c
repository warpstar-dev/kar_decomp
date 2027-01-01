#include "types.h"
#include "game/machine.h"
#include "game/rdcommonstate.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/rddata.h"
#include "game/mpcoll.h"

void rdFreeMove_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDSTATE_FREEMOVE, -1, 0, 0.0f, 1.0f, 0.0f);
    p->free_move = 1;
}

void rdFreeMove_Anim(RdWork* p)
{
}

void rdFreeMove_Input(RdWork* p) {
    f32 x = p->nml_stickX;
    f32 y = p->nml_stickY;
    f32 cx = p->nml_subStickX;
    f32 cy = p->nml_subStickY;
    s32 btn;
    if (x) {
        x = (x + ((x < 0.0f) ? stc_rdCommonParam->dzx : -stc_rdCommonParam->dzx)) /
            (1.0f - stc_rdCommonParam->dzx);
    }
    if (y) {
        y = (y + ((y < 0.0f) ? stc_rdCommonParam->dzy : -stc_rdCommonParam->dzy)) /
            (1.0f - stc_rdCommonParam->dzy);
    }
    if (cx) {
        cx = (cx + ((cx < 0.0f) ? stc_rdCommonParam->dzcx : -stc_rdCommonParam->dzcx)) /
             (1.0f - stc_rdCommonParam->dzcx);
    }
    if (cy) {
        cy = (cy + ((cy < 0.0f) ? stc_rdCommonParam->dzcy : -stc_rdCommonParam->dzcy)) /
             (1.0f - stc_rdCommonParam->dzcy);
    }
    btn = p->button;
    MachineGObj_SetFreeMoveInput(p->machine_gobj, x, y, cx, cy, btn & 0x40, btn & 0x20);
}

void rdFreeMove_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdFreeMove_Coll(RdWork* p)
{
}

void rdFreeMove_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdFreeMove_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
