#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/effect.h"
#include "game/replay.h"
#include "dolphin/mtxtypes.h"
#include "game/gh.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"

#define G var_ghReplay

HSD_ObjAllocData gh_alloc_data; 

void ghInit(void) {
    if (ghInitRecorder() == 1) {
        HSD_ObjAllocInit(&gh_alloc_data, 0x78, 4);
    }
}

GhData* ghDataCommon;
Replay* var_ghReplay;

HSD_GObj* ghCreate(GhSpawnDesc* d) {
    HSD_GObj* g;
    GhWork* p;
    GhWork* u;

    if (G == NULL) {
        return NULL;
    }
    g = GObj_Create(0x12, 0xB, 0);
    GObj_SetupGXLink(g, ghGX, 7, 1);
    p = HSD_ObjAlloc(&gh_alloc_data);
    GObj_InitUserData(g, 0x12, ghFreeUserData, p);
    ghLoadCommon();
    fn_ghStartRecord(d->player, d->stage);
    u = g->user_data;
    u->gobj = g;
    u->var_no_path = 1;
    u->dbg_draw_u8 = 0;
    u->draw_switch.model = 1;
    u->pos = d->pos;
    u->world_pos = u->pos;
    u->prev_pos = u->world_pos;
    ghSetOrientation(u, &d->forward, &d->up);
    ghCopyAttr(p);
    if (ghDataCommon->model != NULL) {
        p->model = *ghDataCommon->model;
        p->joint_desc = ghDataCommon->model->joint;
        GObj_AddObject(p->gobj, HSD_GObj_JObjKind, HSD_JObjLoadJoint(p->joint_desc));
    }
    HSD_GObj_SetupProc(g, ghThink, 0);
    HSD_GObj_SetupProc(g, ghAnimThink, 1);
    HSD_GObj_SetupProc(g, ghUpdatePrevPos, 0x15);
    p->var_hidden = 0;
    ghApplyModelMatrix(p);
    p->anim_index = 0;
    p->anim = &ghDataCommon->anims[p->anim_index];
    ghStartAnim(p, 0.0f, 1.0f);
    ghAdvanceAnim(p);
    return g;
}

void ghThink(HSD_GObj* gobj)
{
}

void ghAnimThink(HSD_GObj* gobj) {
    ghAnimJObj(gobj->user_data);
}

void ghUpdatePrevPos(HSD_GObj* g) {
    GhWork* p = g->user_data;
    ghUpdatePos(p);
    ghApplyModelMatrix(p);
    JObj_GetWorldPosition(p->gobj->hsd_obj, NULL, &p->world_pos);
    p->prev_pos = p->pos;
}

void ghFreeUserData(void* user_data)
{
    HSD_ObjFree(&gh_alloc_data, user_data);
}
