#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/vcwork.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/flagbits.h"
#include "game/vcdata.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobj.h"
#include "msl/runtime.h"
#include "game/machine.h"
#include "game/grairflow.h"
#include "game/mpcoll.h"
#include "game/vecinline.h"

/* The 1.0f and the int->float magic are literals of vcAirflowTrailThink, shared by every function. The other three are
   declared here and defined at the bottom so mwcc does not fold their values. */
#define K00 1.0f

void vcAirflowTrailThink(HSD_GObj* g) {
    AirflowData* p = g->user_data;
    f32 t;
    VcWork* ud;
    t = K00 / (f32)p->fade_timer;
    p->dist = p->dist + p->dist_step;
    p->min = p->min - t * (p->min - p->min_end);
    p->max = p->max - t * (p->max - p->max_end);
    p->fade_timer--;
    if (p->fade_timer == 0) {
        ud = p->owner->user_data;
        if (p->in_trail != 0) {
            vcRemoveAirflowTrail(ud, g);
        } else {
            HSD_GObjFree(g);
        }
    }
}

inline AirflowData* vcAirflowTrail_GetData(HSD_GObj* gobj) {
    return gobj->user_data;
}

/* opt_propagation off keeps the copy n -> i and a trip count computed at run time */
static void vcAddAirflowTrailRow(VcAirflowRow* rows, HSD_GObj* h, s32 depth)
{
    s32 d = depth;
    if (h != NULL) {
        if (rows->n >= 3) {
            HSD_GObj* ev;
            s32 i;
            vcMergeAirflowTrail(rows->gobj[0], rows->gobj[1]);
            ev = rows->gobj[1];
            i = 0;
            rows->gobj[i] = rows->gobj[2];
            i++;
            rows->n = i;
            for (; i < 3; i++) {
                rows->gobj[i] = NULL;
            }
            if (d - 1 != 0) {
                vcAddAirflowTrailRow(rows + 1, ev, d - 1);
            } else if (ev != NULL) {
                AirflowData* t = vcAirflowTrail_GetData(ev);
                t->in_trail = 0;
            }
        }
        rows->gobj[rows->n] = h;
        rows->n++;
    }
}

void vcSpawnAirflowTrail(VcWork* p) {
    Vec3 d;
    Vec3 a;
    Vec3 b;
    f32 len;
    f32 k;
    f32 w;
    f32 inv;
    f32 m;
    f32 sx;
    f32 sy;
    f32 sz;
    s32 n;
    HSD_GObj* g;
    AirflowData* t;
    if (!p->wait_stop && !p->no_airflow && !p->no_trail) {
        d.x = p->pos.x - p->prev_pos.x;
        d.y = p->pos.y - p->prev_pos.y;
        d.z = p->pos.z - p->prev_pos.z;
        len = PSVECMag(&d);
        if (len >= stc_vcCommonParam->trail_min_speed) {
            g = grairflow_CreateExternalGobj(p->gobj);
            HSD_GObj_SetupProc(g, vcAirflowTrailThink, 6);
            t = g->user_data;
            k = -p->param.trail_back / len;
            sx = d.x * k;
            sy = d.y * k;
            sz = d.z * k;
            a.x = p->center.x + sx;
            a.y = p->center.y + sy;
            a.z = p->center.z + sz;
            b.x = p->prev_center.x + sx;
            b.y = p->prev_center.y + sy;
            b.z = p->prev_center.z + sz;
            m = PSVECMag((Vec3*)&p->pos_delta.x);
            len = len * p->param.trail_strength_scale;
            m = m * p->param.trail_strength_scale;
            if (len < stc_vcCommonParam->trail_min_strength) {
                len = stc_vcCommonParam->trail_min_strength;
            }
            grairflow_SetExternalStarSlip(g, &b, &a);
            grairflow_SetStarSlipStrengthRange(g, m, len);
            grairflow_SetStarSlipRadius(g, p->param.trail_radius);
            n = p->param.trail_fade_time;
            inv = K00 / (f32)p->param.trail_fade_time;
            t->fade_timer = n;
            t->dist_step = stc_vcCommonParam->trail_fade_dist * inv;
            t->min_end = stc_vcCommonParam->trail_min_strength;
            t->max_end = stc_vcCommonParam->trail_min_strength;
            t->in_trail = 1;
        } else {
            g = NULL;
        }
        vcAddAirflowTrailRow(p->airflow_trail, g, 5);
    }
}
void vcMergeAirflowTrail(HSD_GObj* g0, HSD_GObj* g1) {
    AirflowData* a = g0->user_data;
    AirflowData* b = g1->user_data;
    b->v0 = a->v0;
    b->dist = a->dist;
    b->min = a->min;
    b->min_end = a->min_end;
    HSD_GObjFree(g0);
}

static inline s32 removeTrail(VcAirflowRow* r, HSD_GObj* h) {
    s32 j;
    if (r->n != 0) {
        for (j = 0; j < r->n; j++) {
            if (r->gobj[j] == h) {
                for (; j < r->n - 1; j++) {
                    r->gobj[j] = r->gobj[j + 1];
                }
                r->gobj[j] = NULL;
                r->n--;
                HSD_GObjFree(h);
                return 1;
            }
        }
    }
    return 0;
}
void vcRemoveAirflowTrail(VcWork* p, HSD_GObj* h) {
    s32 i;
    for (i = 4, p = (VcWork*)((VcAirflowRow*)p + 4); i >= 0; i--, p = (VcWork*)((VcAirflowRow*)p - 1)) {
        if (removeTrail(p->airflow_trail, h)) {
            break;
        }
    }
}

/* walks the rows with byte pointers off the VcWork base, as the original did */
void vcFreeAirflowTrail(VcWork* w) {
    u8* p = (u8*)w;
    s32 j;
    u8* q;
    u8* r;
    s32 i;
    i = 0;
    r = p;
    do {
        j = 0;
        q = r;
        do {
            if (((VcWork*)q)->airflow_trail[0].gobj[0] != NULL) {
                HSD_GObjFree(((VcWork*)q)->airflow_trail[0].gobj[0]);
            }
            j++;
            q += sizeof(HSD_GObj*);
        } while (j < 3);
        i++;
        r += sizeof(VcAirflowRow);
    } while (i < 5);
}

void vcInitAirflowTrail(VcWork* p) {
    p->airflow_trail[0].n = 0;
    p->airflow_trail[0].gobj[0] = 0;
    p->airflow_trail[0].gobj[1] = 0;
    p->airflow_trail[0].gobj[2] = 0;
    p->airflow_trail[1].n = 0;
    p->airflow_trail[1].gobj[0] = 0;
    p->airflow_trail[1].gobj[1] = 0;
    p->airflow_trail[1].gobj[2] = 0;
    p->airflow_trail[2].n = 0;
    p->airflow_trail[2].gobj[0] = 0;
    p->airflow_trail[2].gobj[1] = 0;
    p->airflow_trail[2].gobj[2] = 0;
    p->airflow_trail[3].n = 0;
    p->airflow_trail[3].gobj[0] = 0;
    p->airflow_trail[3].gobj[1] = 0;
    p->airflow_trail[3].gobj[2] = 0;
    p->airflow_trail[4].n = 0;
    p->airflow_trail[4].gobj[0] = 0;
    p->airflow_trail[4].gobj[1] = 0;
    p->airflow_trail[4].gobj[2] = 0;
}

void vcUpdateTrailForce(VcWork* p)
{
    Vec3 v;
    f32 r;
    f32 res;

    if (p->no_airflow) {
        return;
    }
    r = fn_mpGetBestStarSlipForce(p->gobj, p->env_sphere, &v);
    res = 0.0f;
    if (r != res) {
        f32 len = PSVECMag((Vec3*)&p->pos_delta.x);
        if (len >= 0.00001f) {
            Vec3 n;
            vecScale(&n, (Vec3*)(&p->pos_delta.x), 1.0f / len);
            res = stc_vcCommonParam->trail_force_scale * (r * (0.5f * (1.0f + vlInner(&n, &v))));
        }
    }
    if (res) {
        if (!p->trail_force) {
            vcApplyColAnim(p, 0x19, 0);
        }
    } else {
        vcEndColAnim(p, 0x19);
    }
    p->trail_force = res;
}

