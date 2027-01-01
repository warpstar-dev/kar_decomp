#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/greventgenerator.h"
#include "game/itdata.h"
#include "game/grlib.h"
#include "game/enemy.h"
#include "game/emwork.h"

static s32 grEventMeteorDone; /* the event finished without a work */
static GrEventMeteorParam* grEventMeteorParam;
static GrEventMeteorWork* grEventMeteorWork;
static HSD_ObjAllocData grEventMeteorWork_alloc_data; /* its pool: one 0x218-byte entry */

void grEventMeteor_GetAngle(s32 i, f32* out)
{
    if (grEventMeteorWork != NULL && grEventMeteorParam != NULL) {
        *out = 0.017453292f * grEventMeteorParam->locs[i].scale;
    }
}

void grEventMeteor_GetFallParam(s32 i, f32* x, f32* y, f32* z)
{
    if (grEventMeteorWork != NULL && grEventMeteorParam != NULL) {
        *x = grEventMeteorParam->vecs[i].x;
        *y = grEventMeteorParam->vecs[i].y;
        *z = grEventMeteorParam->vecs[i].z;
    }
}

void grEventMeteor_InitWork(struct EvState* gep)
{
    GrEventMeteorParam* src;
    s32 i;
    s32 total;
    s32 r;
    s32 acc;

    src = CityEvent_GetCurrentParam(gep);
    grEventMeteorWork->x0 = 0;
    grEventMeteorWork->spawn_timer = 0;
    grEventMeteorWork->pattern = -1;
    grEventMeteorWork->wave_num = 0;
    grEventMeteorWork->wave = 0;
    grEventMeteorWork->done = 0;
    for (i = 0; i < 48U; i++) {
        grEventMeteorWork->a8[i] = -1;
        grEventMeteorWork->a38[i] = -1;
        grEventMeteorWork->a98[i] = -1;
        grEventMeteorWork->a68[i] = -1;
        grEventMeteorWork->aF8[i] = 0;
        grEventMeteorWork->a158[i] = 0;
        }
    total = 0;
    for (i = 0; i < src->count; i++) {
        if (src->weights[i].weight > 0) {
            total += src->weights[i].weight;
        }
    }
    r = HSD_Randi(total);
    for (i = 0, total = 0; i < src->count; i++) {
        if (src->weights[i].weight > 0) {
            total += src->weights[i].weight;
            if (r < total) {
                grEventMeteorWork->pattern = src->weights[i].id;
                break;
            }
        }
    }
    grEventMeteorWork->wave_num = 0;
    for (i = 0; i < 48; i++) {
        if (src->tbl[grEventMeteorWork->pattern][i].a == -1 && src->tbl[grEventMeteorWork->pattern][i].b == -1) {
            break;
        }
        grEventMeteorWork->a8[i] = src->tbl[grEventMeteorWork->pattern][i].a;
        grEventMeteorWork->a38[i] = src->tbl[grEventMeteorWork->pattern][i].b;
        grEventMeteorWork->a98[i] = src->tbl[grEventMeteorWork->pattern][i].d;
        grEventMeteorWork->a68[i] = src->tbl[grEventMeteorWork->pattern][i].c;
        grEventMeteorWork->aF8[i] = src->tbl[grEventMeteorWork->pattern][i].e;
        grEventMeteorWork->wave_num++;
    }
}

void grEventMeteor_Start(struct EvState* gep)
{
    HSD_ObjAllocInit(&grEventMeteorWork_alloc_data, 0x218, 4);
    if ((grEventMeteorWork = HSD_ObjAlloc(&grEventMeteorWork_alloc_data)) != NULL &&
        (grEventMeteorParam = CityEvent_GetCurrentParam(gep)) != NULL)
    {
        grEventMeteor_InitWork(gep);
        itBeginMeteorEvent();
        CityEvent_ModifyItemFallDesc(2);
        grEventMeteorDone = 0;
    } else {
        grEventMeteorWork = NULL;
        grEventMeteorParam = NULL;
        grEventMeteorDone = 0;
    }
}

static inline f32 lerp(f32 a, f32 b, f32 t)
{
    f32 d = b - a; return d * t + a;
}

static inline HSD_GObj* spawn(void* ev)
{
    Vec3 l0;
    Vec3 l1;
    EmSpawnDesc p;
    GrEventMeteorParam* src;
    s32 base;
    f32 t;
    HSD_GObj* r;

    r = NULL;
    if (ev != NULL) {
        src = CityEvent_GetCurrentParam(ev);
        p.kind = EMKIND_METEO;
        base = CityEvent_GetCurrentEventposStart(ev) + src->locs[grEventMeteorWork->a8[grEventMeteorWork->wave]].loc;
        grGetEventpos(base, &l0, &p.dir, &p.up);
        grGetEventpos(base + 1, &l1, &p.dir, &p.up);
        p.pos.x = lerp(l0.x, l1.x, HSD_Randf());
        p.pos.z = lerp(l0.z, l1.z, HSD_Randf());
        p.pos.y = l0.y;
        p.dir = var_emFwdVec;
        p.up = var_emUpVec;
        p.scale = src->vecs[grEventMeteorWork->a38[grEventMeteorWork->wave]].z;
        p.spawn_index = -1;
        p.spawn_slot = -1;
        p.spawn_tag = 0;
        p.lifetime = 2000000000;
        p.spawn_param = (grEventMeteorWork->a38[grEventMeteorWork->wave] & 0xFF) | ((u8)grEventMeteorWork->a8[grEventMeteorWork->wave] << 8) | ((grEventMeteorWork->a68[grEventMeteorWork->wave] & 0x3F) << 16) | (grEventMeteorWork->aF8[grEventMeteorWork->wave] << 22);
        p.ground_or_air = 1;
        p.bound_radius = -1.0f;
        r = Enemy_Create(&p);
    }
    return r;
}

void grEventMeteor_Active(struct EvState* gep)
{
    HSD_GObj* g;
    s32 found;
    s32 i;
    GrEventMeteorWork* gp;

    if (grEventMeteorWork != NULL) {
    if (grEventMeteorWork->done == 0) {
    CityEvent_GetCurrentParam(gep);
    found = 0;
    while (grEventMeteorWork->wave < grEventMeteorWork->wave_num &&
           grEventMeteorWork->spawn_timer == 0)
    {
        grEventMeteorWork->a158[grEventMeteorWork->wave] = spawn(gep);
        grEventMeteorWork->spawn_timer = grEventMeteorWork->a98[grEventMeteorWork->wave];
        grEventMeteorWork->wave++;
    }
    gp = grEventMeteorWork;
    for (g = HSD_GObjPLinkHead[12]; g != NULL; g = g->next) {
        for (i = 0; i < gp->wave_num; i++) {
            if (g == gp->a158[i]) {
                found = 1;
                break;
            }
        }
    }
    if (gp->spawn_timer > 0) {
        gp->spawn_timer--;
    }
    if (found == 0) {
        if (grEventMeteorWork->wave == grEventMeteorWork->wave_num) {
            grEventMeteorWork->done = 1;
        } else if (grEventMeteorWork->spawn_timer == -1) {
            grEventMeteorWork->spawn_timer = 0;
        }
    }
    if (grEventMeteorWork->done != 0) {
        CityEvent_EnterFinishState(gep);
    }
    }
    } else if (grEventMeteorDone == 0) {
        CityEvent_EnterFinishState(gep);
        grEventMeteorDone = 1;
    }
}

void grEventMeteor_Update(void) {
}

void grEventMeteor_End(void)
{
    if (grEventMeteorWork != NULL) {
        HSD_ObjFree(&grEventMeteorWork_alloc_data, grEventMeteorWork);
    }
    grEventMeteorWork = NULL;
    grEventMeteorParam = NULL;
    grEventMeteorDone = 0;
    itEndMeteorEvent();
    CityEvent_ResetItemFallDesc(2);
}
