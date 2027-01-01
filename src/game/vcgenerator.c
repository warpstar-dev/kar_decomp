#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/grlib.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gmglobal.h"
#include "game/vcgenerator.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/plclearchecker.h"
#include "game/vcdata.h"
#include "game/machine.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "game/vcwork.h"
#include "game/flagbits.h"

extern s32 vcMachineNum;
extern HSD_ObjAllocData vcgenerator_alloc_data;

static f32* getWeights(void)
{
    f32* w = (f32*)stc_vcDataCommon->star_generator->weights;
    gmGetCurrentCityMode();
    return w;
}

static s32 totalWeight(void)
{
    s32 sum;
    int i;
    f32* w = getWeights();

    sum = 0;
    for (i = 0; i < 11; i++) {
        sum += w[i];
    }
    return sum;
}

static s32 pickKind(f32* w, f32 r)
{
    f32 acc = 0.0f;
    int i;

    for (i = 0; i < 11; i++) {
        acc += w[i];
        if (r < acc) {
            return i;
        }
    }
    return 11;
}

static inline void clear8(s8* p)
{
    s32 j;

    for (j = 0; j < 8; j++) {
        p[j] = 0;
    }
}

static void CityMachineSpawn_Init(HSD_GObj* gobj)
{
    VcGenerator* vg = gobj->user_data;
    s32 base;
    int i;

    base = gmGetPlayerNum();
    vg->gobj = gobj;
    vg->total_match_frames = gmGetRaceTimeLeft();
    vg->timer = 0;
    if (gmGetCurrentCityMode() == 0) {
        s32 sum = totalWeight();
        f32* w = getWeights();
        vg->vehicle_max = base + pickKind(w, sum * HSD_Randf());
    } else {
        vg->vehicle_max = vg->vehicle_max + (base + 0x12);
    }
    vg->fill_left = vg->vehicle_max - base;
    vg->untimed_max = base + vg->fill_left / 2;
    vg->untimed_num = 0;
    vg->formation_start.x = vg->formation_start.y = vg->formation_start.z = 0.0f;
    vg->formation_end.x = vg->formation_end.y = vg->formation_end.z = 0.0f;
    vg->var_formation_pos.x = vg->var_formation_pos.y = vg->var_formation_pos.z = 0.0f;
    vg->formation_axis.x = vg->formation_axis.y = vg->formation_axis.z = 0.0f;
    vg->prev_machine_kind[0] = -1;
    vg->prev_machine_kind[1] = -1;
    vg->prev_machine_kind[2] = -1;
    vg->prev_machine_kind[3] = -1;
    vg->prev_machine_index = 0;
    vg->last_picks[0].a = -1;
    vg->last_picks[0].b = -1;
    vg->last_picks[1].a = -1;
    vg->last_picks[1].b = -1;
    vg->last_pick_index = 0;
    for (i = 0; i < 64; i += 8) {
        clear8(&vg->position_exist[i]);
    }
    for (i = 0; i < 26; i++) {
        vg->kind_count[i] = 0;
    }
    for (i = 0; i < 5; i++) {
        s32 kind = plGetPKind(i);
        if (kind == 0 || kind == 1) {
            vg->kind_count[plGetVcKind(i)]++;
        }
    }
    vg->vehicle_pos_num = grGetVehicleposNum();
    vg->vehicle_area_pos_num = grGetVehicleAreaposNum();
    vg->state.filling = 1;
    vg->state.formation = 0;
    vg->state.formation_spawn = 0;
}

HSD_GObj* var_vcGeneratorGObj;
HSD_ObjAllocData vcgenerator_alloc_data; 

void CityTrial_VehicleSpawnCreate(void) {
    HSD_GObj* g;

    if (gmGetVehicleReq() != 0) {
        g = GObj_Create(0xC, 5, 0);
        var_vcGeneratorGObj = g;
        HSD_ObjAllocInit(&vcgenerator_alloc_data, 0xC8, 4);
        if (g != NULL) {
            HSD_GObj_SetupProc(g, vcGeneratorThink, 0);
            GObj_InitUserData(g, 0xC, vcGeneratorFree, HSD_ObjAlloc(&vcgenerator_alloc_data));
            CityMachineSpawn_Init(g);
        }
    } else {
        var_vcGeneratorGObj = NULL;
    }
}

void vcGeneratorPickKind(VcGenerator* vg, s32* kind, s32* id) {
    u8 used[26];
    s32* tbl;
    u8* p;
    s32 i;
    s32 count;
    s32 r;
    int j;
    s32 k;
    u8* q;
    s32 sum;

    tbl = stc_vcDataCommon->star_generator->weights;
    for (j = 0; j < 26; j++) {
        used[j] = 0;
    }
    *kind = -1;
    p = used;
    count = 0;
    i = 0;
    *id = -1;
    for (; i < 26; i++, p++) {
        if (tbl[i + 0xB] != -1) {
            if (vg->kind_count[i] != 0) {
                *p = 1;
            } else if (i == 4 || i == 8) {
                if (CityTrial_CheckLegendaryMachineUnlocked(i) != 0) {
                    count++;
                } else {
                    *p = 1;
                }
            } else {
                count++;
            }
        } else {
            *p = 1;
        }
    }
    if (count != 0) {
        r = HSD_Randi(count);
        sum = 0;
        q = used;
        for (k = 0; k < 26; k++) {
            if (*q++ == 0) {
                sum++;
            }
            if (sum > r) {
                break;
            }
        }
        if (k < 26) {
            *id = tbl[k + 0xB];
            *kind = k;
        }
    }
}

void vcGeneratorPickAreaPos(VcGenerator* vg, s32* arg1, s32* id) {
    u8 used[64];
    s32 k;
    u8* q;
    VcGenPick* tbl;
    s32 total;
    s32 i;
    s32 r;
    s32 sum;
    u32 j;
    u8* p;

    p = used;
    tbl = stc_vcDataCommon->star_generator->area_picks;
    for (j = 0; j < 64; j++) {
        used[j] = 0;
    }
    *arg1 = -1;
    total = 0;
    *id = -1;
    for (i = 0; i < vg->vehicle_area_pos_num; p++, i++) {
        if (vg->position_exist[i] != 0) {
            *p = 1;
        }
        if (*p == 0) {
            total += tbl[i].weight;
        }
    }
    if (total != 0) {
        r = HSD_Randi(total);
        sum = 0;
        q = used;
        for (k = 0; k < vg->vehicle_area_pos_num; k++) {
            if (*q++ == 0) {
                sum += tbl[k].weight;
            }
            if (sum > r) {
                break;
            }
        }
        if (k < vg->vehicle_area_pos_num) {
            *arg1 = 1;
            *id = tbl[k].id;
        }
    }
}

static inline s32 usedMask(VcGenerator* p) {
    s32 m = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (p->prev_machine_kind[i] != -1) {
            m |= 1 << p->prev_machine_kind[i];
        }
    }
    return m;
}

static VcGenWeights* findEntry(f32 f) {
    VcGenWeights* tbl = stc_vcDataCommon->star_generator->kind_weights;
    s32 i = 0;
    if (1.0f != f) {
        for (;;) {
            if (f <= tbl[i].key) {
                break;
            }
            i++;
        }
    }
    return &tbl[i];
}

/* vcGeneratorLoadAreaPos .. vcGeneratorThink (shares the int->float magic). */

static inline f32 randSigned(f32* d)
{
    f32 f;
    f32 v;
    if (HSD_Randi(2) != 0) {
        f = HSD_Randf();
        if (*d < 0.0f) {
            *d = -*d;
        }
        v = (f32)(HSD_Randi((s32)*d) - 1);
        v += f;
        return v;
    } else {
        f = HSD_Randf();
        if (*d < 0.0f) {
            *d = -*d;
        }
        v = (f32)(-(HSD_Randi((s32)*d) - 1));
        v += f;
        return v;
    }
}

static inline void scaleVec(Vec3* v, f32 s)
{
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

static inline void randomOffset(f32* out, f32* range)
{
    if (*range) {
        *out = randSigned(range);
    } else {
        *out = 0.0f;
    }
}

static void vcGeneratorLoadAreaPos(s32 i, Vec3* pos, Vec3* dir, Vec3* axis)
{
    Vec3 tgt;
    Vec3 r;
    Vec3 up = { 0.0f, 0.0f, -1.0f };
    Vec3 v2 = { -1.0f, 0.0f, 0.0f };
    f32 dx, dy, dz;
    f32 nx, ny, nz;
    f32 s;
    f32 m;
    f32 px, py, pz;

    grGetVehicleAreapos(i, pos, &tgt, dir, axis);
    dx = tgt.x - (px = pos->x);
    dy = tgt.y - (py = pos->y);
    dz = tgt.z - (pz = pos->z);
    dx *= 0.5f;
    dy *= 0.5f;
    dz *= 0.5f;
    nx = px + dx;
    ny = py + dy;
    nz = pz + dz;
    randomOffset(&r.x, &dx);
    randomOffset(&r.y, &dy);
    randomOffset(&r.z, &dz);
    s = lbvector_AngleBetween(&up, dir);
    if (v2.x * dir->x + v2.y * dir->y + v2.z * dir->z < 0.0f) {
        s *= -1.0f;
    }
    if (s) {
        m = PSVECMag(&r);
        if (m) {
            lbvector_RotateAboutAxis(&r, axis, s);
            lbvector_NormalizeWithAxisFallback(&r, &r);
            scaleVec(&r, m);
        }
    }
    pos->x = nx + r.x;
    pos->y = ny + r.y;
    pos->z = nz + r.z;
    *dir = up;
}

static void CityTrial_GetVehicleAreaPos(s32 arg0, s32 id, Vec3* pos, Vec3* dir, Vec3* axis) {
    switch (arg0) {
    case 0:
        grGetVehiclepos(id, pos, dir, axis);
        break;
    case 1:
        vcGeneratorLoadAreaPos(id, pos, dir, axis);
        break;
    default:
        __assert("vcgenerator.c", 0x22D, "0");
        break;
    }
}

void vcGeneratorAddExist(s32 kind, s32 index, s32 timed_vanish) {
    VcGenerator* vgp;

    if (var_vcGeneratorGObj != NULL) {
        vgp = var_vcGeneratorGObj->user_data;
        if (gmGetCurrentCityMode() == 2) {
            vgp->kind_count[kind]++;
            return;
        }
        if (index != -1) {
            if (vgp->position_exist[index] >= Vc_Gene_NullPos_Max) {
                __assert("vcgenerator.c", 0x263, "vgp->position_exist[index] < Vc_Gene_NullPos_Max");
            }
            vgp->position_exist[index]++;
            if (timed_vanish == 0) {
                vgp->untimed_num++;
            }
        }
    }
}

void vcGeneratorRemoveExist(s32 kind, s32 index, s32 timed_vanish) {
    VcGenerator* vgp;

    if (var_vcGeneratorGObj != NULL) {
        vgp = var_vcGeneratorGObj->user_data;
        if (gmGetCurrentCityMode() == 2) {
            vgp->kind_count[kind]--;
            return;
        }
        if (index != -1) {
            if (vgp->position_exist[index] == 0) {
                __assert("vcgenerator.c", 0x285, "vgp->position_exist[index]");
            }
            vgp->position_exist[index]--;
            if (timed_vanish == 0) {
                vgp->untimed_num--;
            }
        }
    }
}

static void vcGeneratorSpawnByKind(VcGenerator* vg) {
    s32 kind;
    s32 id;
    Vec3 b;
    Vec3 c;
    Vec3 a;

    if (vg->vehicle_pos_num != 0) {
        vcGeneratorPickKind(vg, &kind, &id);
        if (id != -1) {
            CityTrial_GetVehicleAreaPos(0, id, &a, &b, &c);
            vcGeneratorCreateMachine(kind, &a, &b, &c, 0, id, 0, 1.0f);
            vcGeneratorAddExist(kind, id, 0);
            if (vg->fill_left != 0) {
                vg->fill_left--;
                if (vg->fill_left == 0) {
                    vg->state.filling = 0;
                }
            }
        }
    }
}

#define __ir1 __ir1_SS

static inline s32 choose(VcGenerator* p, f32 f, s32* pk) {
    f32 w;
    f32 acc;
    s32 mask;
    f32 r;
    f32 sum;
    VcGenWeights* e;
    s32 j;

    sum = 0.0f;
    mask = usedMask(p);
    e = findEntry(f);
    for (*pk = 0; *pk < 26; (*pk)++) {
        if (!(mask & (1 << *pk))) {
            sum += e->w[*pk];
        }
    }
    acc = 0.0f;
    mask = usedMask(p);
    r = sum * HSD_Randf();
    e = findEntry(f);
    for (j = 0; j < 26; j++) {
        if (!(mask & (1 << j)) && (w = e->w[j])) {
            acc += w;
            if (r < acc) {
                return j;
            }
        }
    }
    return 26;
}

static inline VcGenerator* getGenerator(void) { return var_vcGeneratorGObj->user_data; }

static inline s32 __ir1(s32 v) { return v; }

static void vcGeneratorSpawn(VcGenerator* p, f32 f) {
    f32 sum;
    s32 j;
    s32 k1;
    Vec3 v2;
    f32 w;
    VcGenerator* vgp;
    s32 index;
    f32 scale;
    s32 flag;
    VcGenWeights* e;
    s32 b;
    f32 acc;
    Vec3 v3;
    s32 a;
    s32 mask;
    Vec3 v1;
    f32 r;

    if (p->vehicle_area_pos_num == 0) {
        return;
    }
    scale = 1.0f;
    j = choose(p, f, &k1);
    p->prev_machine_kind[p->prev_machine_index] = j;
    { s32 x = p->prev_machine_index; p->prev_machine_index = (x == 3) ? 0 : x + 1; }
    vcGeneratorPickAreaPos(p, &a, &b);
    if (a == -1) {
        return;
    }
    CityTrial_GetVehicleAreaPos(a, b, &v1, &v2, &v3);
    flag = p->untimed_max <= p->untimed_num;
    if (HSD_Randi(100) > 80) {
        scale = 0.1f;
    }
    vcGeneratorCreateMachine(j, &v1, &v2, &v3, a, b, flag, scale);
    index = __ir1(b);
    if (var_vcGeneratorGObj != NULL) {
        vgp = getGenerator();
        if (gmGetCurrentCityMode() == 2) {
            vgp->kind_count[j]++;
        } else if (index != -1) {
            if (vgp->position_exist[index] >= Vc_Gene_NullPos_Max) {
                __assert("vcgenerator.c", 0x263, "vgp->position_exist[index] < Vc_Gene_NullPos_Max");
            }
            vgp->position_exist[index]++;
            if (!flag) {
                vgp->untimed_num++;
            }
        }
    }
    p->last_picks[p->last_pick_index].a = a;
    p->last_picks[p->last_pick_index].b = b;
    { s32 x = p->last_pick_index; p->last_pick_index = (x == 1) ? 0 : x + 1; }
    if (p->fill_left != 0) {
        p->fill_left--;
        if (p->fill_left == 0) {
            p->state.filling = 0;
        }
    }
}

#undef __ir1

#define pickKind pickKind_FS

static inline u32 getMask(VcGenerator* s)
{
    u32 mask = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->prev_machine_kind[i] != -1) {
            mask |= 1 << s->prev_machine_kind[i];
        }
    }
    return mask;
}

static inline VcGenWeights* __ir1(VcGenWeights* v) { return v; }

static inline VcGenWeights* getKindWeights(void) { return stc_vcDataCommon->star_generator->kind_weights; }

static inline VcGenWeights* findVcGenWeights(f32 f)
{
    VcGenWeights* tbl = getKindWeights();
    s32 i = 0;
    if (1.0f != f) {
        VcGenWeights* e = tbl;
        while (1) {
            if (f <= e->key) {
                break;
            }
            e++;
            i++;
        }
    }
    return &tbl[i];
}

static inline f32 sumWeights(VcGenerator* s, f32 f, s32* pk)
{
    f32 sum = 0.0f;
    u32 mask = getMask(s);
    VcGenWeights* e = findVcGenWeights(f);
    for (*pk = 0; *pk < 19; (*pk)++) {
        if (!(mask & (1 << *pk))) {
            sum += e->w[*pk];
        }
    }
    return sum;
}

static inline s32 pickKind(VcGenerator* s, f32 f, f32 total)
{
    f32 w;
    f32 acc = 0.0f;
    u32 mask = getMask(s);
    f32 r = total * HSD_Randf();
    VcGenWeights* e = findVcGenWeights(f);
    s32 k;
    for (k = 0; k < 19; k++) {
        if (!(mask & (1 << k)) && (w = e->w[k])) {
            acc += w;
            if (r < acc) {
                return k;
            }
        }
    }
    return 26;
}

static void vcGeneratorSpawnFormation(VcGenerator* s, f32 f)
{
    s32 kind;
    s32 sk;

    if (vcFormationNum >= 5) {
        return;
    }
    kind = pickKind(s, f, sumWeights(s, f, &sk));
    s->prev_machine_kind[s->prev_machine_index] = kind;
    { s32 x = s->prev_machine_index; s->prev_machine_index = (x == 3) ? 0 : x + 1; }
    {
    f32 ang;
    f32 len;
    Vec3 dir;
    Vec3 pos;
    Vec3 b;
    Vec3 a = { 0.0f, 0.0f, -1.0f };
    Vec3 v;
    b = (Vec3){ -1.0f, 0.0f, 0.0f };
    dir.x = s->formation_end.x - s->formation_start.x;
    dir.y = s->formation_end.y - s->formation_start.y;
    dir.z = s->formation_end.z - s->formation_start.z;
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    v.x = stc_vcCommonParam->formation_offset[vcFormationNum].x;
    v.y = stc_vcCommonParam->formation_offset[vcFormationNum].y;
    v.z = stc_vcCommonParam->formation_offset[vcFormationNum].z;
    ang = lbvector_AngleBetween(&a, &dir);
    if (b.x * dir.x + b.y * dir.y + b.z * dir.z < 0.0f) {
        ang *= -1.0f;
    }
    if (ang) {
        len = PSVECMag(&v);
        if (len) {
            lbvector_RotateAboutAxis(&v, &s->formation_axis, ang);
            lbvector_NormalizeWithAxisFallback(&v, &v);
            v.x *= len;
            v.y *= len;
            v.z *= len;
        }
    }
    pos.x = s->formation_start.x + v.x;
    pos.y = s->formation_start.y + v.y;
    pos.z = s->formation_start.z + v.z;
    vcFormationCreateMachine(kind, &pos, &dir, &s->formation_axis);
    }
    if (vcFormationNum >= 5) {
        s->state.formation_spawn = 0;
    }
}

void vcGeneratorThink(HSD_GObj* gobj)
{
    s32 spawn;
    VcGenerator* data = gobj->user_data;
    f32 r;
    s32 n;
    s8 mode;
    s32 idx;
    VcGenRate* tbl;
    VcGenRate* e;
    s32 d;
    s32 t;

    n = gmGetRaceTimeLeft();
    if (n <= 0) {
        r = 1.0f;
    } else {
        r = 1.0f - (f32)n / (f32)data->total_match_frames;
    }
    spawn = 0;
    if (--data->timer <= 0) {
        mode = gmGetCurrentCityMode();
        idx = 0;
        if (mode == 2) {
            tbl = stc_vcDataCommon->star_generator->mode2;
            switch (data->state.filling) {
            case 0:
                idx = 1;
                break;
            }
        } else {
            tbl = stc_vcDataCommon->star_generator->normal;
            if (data->state.filling || data->state.formation_spawn) {
                idx = 0;
            } else {
                VcGenRate* p = tbl;
                while (1) {
                    if (r <= p->progress_max) {
                        break;
                    }
                    p++;
                    idx++;
                }
            }
        }
        e = &tbl[idx];
        { s32 dd; if ((dd = e->max - e->min) >= 0) { } else { dd = -dd; } t = e->min + HSD_Randi(dd); }
        if (t < 4) {
            t = 4;
        }
        data->timer = t;
        mode = gmGetCurrentCityMode();
        if (data->state.formation_spawn) {
            if (vcMachineNum - gmGetPlayerNum() < 10) {
                spawn = 1;
            }
        } else if (mode == 2) {
            if (vcMachineNum < 0x17) {
                spawn = 1;
            }
        } else {
            if (vcMachineNum - gmGetPlayerNum() < 10 &&
                vcMachineNum - vcFormationNum < data->vehicle_max)
            {
                spawn = 1;
            }
        }
    }
    if (spawn) {
        if (gmGetCurrentCityMode() == 2) {
            vcGeneratorSpawnByKind(data);
        } else if (data->state.formation_spawn) {
            vcGeneratorSpawnFormation(data, r);
        } else {
            vcGeneratorSpawn(data, r);
        }
    }
}

/* the generator GObj's user-data free callback (GObj_InitUserData): back to its pool */
void vcGeneratorFree(void* user_data)
{
    HSD_ObjFree(&vcgenerator_alloc_data, user_data);
}

void vcGeneratorVanishSurplus(void) {
    s32 count;
    u32 mask;
    HSD_GObj* g;
    s32 i;
    if (var_vcGeneratorGObj != NULL) {
        mask = 0;
        count = 0;
        for (i = 0; i < 10; i++) {
            g = vcGetSlotGObj(i);
            if (g != NULL && MachineGObj_GetRiderGObj(g) == 0 && MachineGObj_GetBoardingRider(g) == 0 &&
                MachineGObj_IsDamaged(g) == 0 && MachineGObj_IsKnockedAway(g) == 0 && MachineGObj_IsVanishing(g) == 0) {
                count++;
                mask |= 1 << i;
            }
        }
        count -= 5;
        for (i = 0; i < 10; i++) {
            if (count <= 0) {
                break;
            }
            if (mask & (1 << i)) {
                g = vcGetSlotGObj(i);
                if (g != NULL) {
                    vcWaitVanish_Enter(g->user_data);
                    count--;
                }
            }
        }
    }
}

s32 vcGeneratorStartFormation(Vec3* a, Vec3* b, Vec3* c, Vec3* d) {
    s32 r = 0;
    VcGenerator* p;
    if (var_vcGeneratorGObj != NULL) {
        p = var_vcGeneratorGObj->user_data;
        if (!p->state.formation) {
            p->state.formation = 1;
            p->state.formation_spawn = 1;
            p->formation_start = *a;
            p->formation_end = *b;
            p->var_formation_pos = *c;
            p->formation_axis = *d;
        }
        if (vcFormationNum == 5) {
            r = 1;
        }
    }
    return r;
}

void vcGeneratorLaunchFormation(f32 s0, f32 s1, f32 t) {
    Vec3 d;
    Vec3 v1;
    Vec3 v0;
    VcGenerator* p;
    s32 i;
    s32 b;
    s32 a;
    f32 len;
    if (var_vcGeneratorGObj != NULL) {
        p = var_vcGeneratorGObj->user_data;
        d.x = p->formation_end.x - p->formation_start.x;
        d.y = p->formation_end.y - p->formation_start.y;
        d.z = p->formation_end.z - p->formation_start.z;
        lbvector_NormalizeWithAxisFallback(&d, &v1);
        lbvector_NormalizeWithAxisFallback(&d, &v0);
        v1.x *= s1;
        v1.y *= s1;
        v1.z *= s1;
        v0.x *= s0;
        v0.y *= s0;
        v0.z *= s0;
        len = PSVECMag(&d);
        a = len * t / s0;
        b = len * (1.0 - 2.0f * t) / s1;
        for (i = 0; i < 5; i++) {
            MachineGObj_EnterBlueImpulseMove(vcGetFormationMachine(i), &v0, &v1, a, b);
        }
        p->state.formation = 0;
    }
}

s32 vcGetFreeFormationMachinePos(struct Vec3* a) {
    struct HSD_GObj* g;
    s32 i;
    for (i = 0; i < 5; i++) {
        g = vcGetFormationMachine(i);
        if (g != NULL && MachineGObj_GetRiderGObj(g) == 0 && MachineGObj_GetBoardingRider(g) == 0) {
            MachineGObj_GetPos(g, a);
            return 1;
        }
    }
    return 0;
}

s32 vcFormationIsEmpty(void) {
    return vcFormationNum == 0;
}
