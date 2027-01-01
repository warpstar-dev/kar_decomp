#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/itdata.h"
#include "game/greventgenerator.h"
#include "game/hitcoll.h"

void grEventFakeItems_Start(struct EvState* gep)
{
    itBeginFakeItemsEvent(CityEvent_GetCurrentParam(gep));
    CityEvent_ModifyItemFallDesc(15);
}

void grEventFakeItems_Active(struct EvState* gep)
{
    u32 end;

    end = CityEvent_GetCurrentKeyFrame(gep);
    if (CityEvent_GetStateElapsedFrames(gep) >= end) {
        itEndFakeItemsEvent();
        CityEvent_ResetItemFallDesc(15);
        CityEvent_EnterFinishState(gep);
    }
}

void grEventFakeItems_FillHitInit(GrEventFakeItemsParam* tbl, HitInit* out)
{
    GrEventFakeItemsHit* rec;
    s32 r;
    r = HSD_Randi(tbl->count);
    rec = tbl->recs;
    rec = &rec[r];

    out->damage = rec->damage;
    out->damage_scale = 0.0f;
    out->scale = rec->scale;
    out->offset.x = 0.0f;
    out->offset.y = 0.0f;
    out->offset.z = 0.0f;
    out->push_out = 0.0f;
    out->weight = 1.0f;
    out->amount = rec->amount;
    out->amount_scale = 0.0f;
    out->min_rel_speed = (-1.0f);
    out->attack_kind = rec->attack_kind;
    out->sfx_severity = rec->b;
    out->sfx = rec->sfx;
    out->var_can_clash = 0;
    out->hits_air = 1;
    out->hits_ground = 1;
    out->target_kinds = 1;
    out->rehit_frames = 0;
    out->ignore_scale = 0;
    out->always_hit = 0;
    out->group = 0;
    out->var_hits_camera_eye = 0;
    out->bone_capsule = 0;
}
