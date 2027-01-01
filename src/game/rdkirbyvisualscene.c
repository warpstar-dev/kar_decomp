#include "types.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/vckind.h"

void rdKirbyVisualScene_Enter(RdWork* p, s32 b) {
    Rider_ClearAllVel(p);
    Rider_ResetAllColAnim(p);
    p->kv.kirby.visual_scene.next = p->kv.kirby.visual_scene.next_gx = 0;
    p->kv.kirby.visual_scene.next = p->gobj->next;
    HSD_GObjPLinkChange(((void*)p->gobj), 0x20, 0);
    p->kv.kirby.visual_scene.next_gx = p->gobj->next_gx;
    HSD_GObjGXLinkChange(((void*)p->gobj), 0x1A, 1);
    p->cmd_vars[0] = 0;
    p->cmd_vars[1] = 0;
    Rider_ActionStateChange(p, 0x82, b + RDKIRBYMOTION_VSDRAGOON, 0, 0.0f, 1.0f, 0.0f);
    if (b == 0) {
        p->kv.kirby.visual_scene.is_bike = 0;
        p->kv.kirby.visual_scene.machine_kind = VCKIND_DRAGOON;
    } else {
        p->kv.kirby.visual_scene.is_bike = 0;
        p->kv.kirby.visual_scene.machine_kind = VCKIND_HYDRA;
    }
    p->no_hit_coll = 1;
    p->in_visual_scene = 1;
}

void rdKirbyVisualScene_Anim(RdWork* p) {
    if (p->cmd_vars[0] != 0) {
        p->cmd_vars[0] = 0;
        Rider_ReplaceMachine(p, p->kv.kirby.visual_scene.is_bike, p->kv.kirby.visual_scene.machine_kind, 0, 0, 1, 0, 0);
        Rider_FollowMachine(p);
        Rider_UpdateCamFromMachine(p);
    }
}

void rdKirbyVisualScene_Input(RdWork* p)
{
}

void rdKirbyVisualScene_Phys(RdWork* p)
{
}

void rdKirbyVisualScene_Coll(RdWork* p)
{
}

void rdKirbyVisualScene_PostColl(RdWork* p)
{
}

void rdKirbyVisualScene_Cam(RdWork* p)
{
}

void rdKirbyVisualScene_Exit(RdWork* p) {
    if (p->kv.kirby.visual_scene.next != NULL) {
        HSD_GObjPLinkChangeAfter(((void*)p->gobj), p->kv.kirby.visual_scene.next);
    } else {
        HSD_GObjPLinkChange(((void*)p->gobj), 10, 0);
    }
    if (p->kv.kirby.visual_scene.next_gx != NULL) {
        HSD_GObjGXLinkAfter(((void*)p->gobj), p->kv.kirby.visual_scene.next_gx);
    } else {
        HSD_GObjGXLinkChange(((void*)p->gobj), 6, 1);
    }
    Rider_EnterDefaultState(p);
}
