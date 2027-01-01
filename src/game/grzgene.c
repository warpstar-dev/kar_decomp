/* The clearchecker enemy generator (grZGene*) */
#include "types.h"
#include "dolphin/mtx.h"
#include "game/gmglobal.h"
#include "game/grlib.h"
#include "game/plclearchecker.h"
#include "game/grzgene.h"
#include "game/plwork.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "sysdolphin/baselib/random.h"
#include "game/grglobal.h"
#include "game/grcommon.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/wnlib.h"
#include "game/enemy.h"
#include "msl/runtime.h"
#include "game/lbdvd.h"
#include "game/efdata.h"
#include "game/mnmenu.h"
#include "dolphin/gxcolor.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/stage.h"
#include "game/lbvector.h"

/* rider bits by player index / by race rank (grZGeneUpdateSlotRiders, grZGeneUpdateSlotBlock) */
u16 var_grZGeneRiderBits[4] = { 1, 2, 4, 8 };
u16 var_grZGeneRankBits[4] = { 1, 2, 4, 8 };

GrZGeneWork* grZGeneWork;
GrZGeneData* grZGeneData;
GrZGeneChecker* grZGeneCheckers;
u16 var_grZGeneProcStop[2]; /* [0]: the procs do nothing while it is set; [1]: no generator is made while it is set. Nothing sets either */
u32 grZGeneRandSeed;
u32* grZGeneRandSeedPtr;

static HSD_ObjAllocData grZGeneWork_alloc_data;
static HSD_ObjAllocData var_grZGeneSlot_alloc_data;
static HSD_ObjAllocData var_grZGeneChecker_alloc_data;
static HSD_ObjAllocData var_grZGeneHist_alloc_data;
static Vec3 var_grZGeneZero = { 0.0f, 0.0f, 0.0f };
static Vec3 var_grZGeneFront = { 0.0f, 0.0f, 1.0f };
static Vec3 var_grZGeneUp = { 0.0f, 1.0f, 0.0f };

/* reset one checker (both branches of grZGeneInit). A plain static compiled here: its 0.0f opens the file's .sdata2
 * pool, and it references .data before .bss as grZGeneInit's base registers need. */
static void initChecker(s32 i) {
    grZGeneCheckers[i].rider_gobj = NULL;
    grZGeneCheckers[i].pos = var_grZGeneZero;
    grZGeneCheckers[i].tgt = var_grZGeneZero;
    grZGeneCheckers[i].dir = var_grZGeneFront;
    grZGeneCheckers[i].up = var_grZGeneUp;
    grZGeneCheckers[i].course_pos.id = -1;
    grZGeneCheckers[i].course_pos.rate = 0.0f;
    grZGeneCheckers[i].course_pos.t = 0.0f;
    grZGeneCheckers[i].rank = 0;
    grZGeneCheckers[i].laps_done = 0;
    grZGeneCheckers[i].has_mic = 0;
    grZGeneCheckers[i].bomb_blasting = 0;
    grZGeneCheckers[i].active = 0;
}

/* refresh one active clearchecker from its player (grZGeneCreateGObj, grZGeneProc,
 * grZGeneCheckerProc); plain static: its -80.0f takes the second pool slot. */
static void updatePlayer(s32 i) {
    GrZGeneChecker* e;
    f32 d = -80.0f;
    if (grZGeneCheckers[i].active == 1) {
        plGetPosition(i, &grZGeneCheckers[i].pos);
        plGetForwardAndUpVector(i, &grZGeneCheckers[i].dir, &grZGeneCheckers[i].up);
        plGetCoursePos(i, &grZGeneCheckers[i].course_pos);
        grZGeneCheckers[i].rank = gmGetRaceRank(i);
        grZGeneCheckers[i].laps_done = gmGetRaceLapsDone(i);
        grZGeneCheckers[i].has_mic = (plGetCopyKind(i) == 7);
        grZGeneCheckers[i].bomb_blasting = 0;
        e = &grZGeneCheckers[i];
        e->tgt.x = e->dir.x * d + e->pos.x;
        e->tgt.y = e->dir.y * d + e->pos.y;
        e->tgt.z = e->dir.z * d + e->pos.z;
    }
}

static inline s32 __ir1(s32 v) { return v; }
void grZGeneUpdateSlotRiders(s32 s, s32 a)
{
    s32 i;
    u16 m;
    u16 m2;
    f32 v;
    s32 lo;
    s32 hi;
    s32 c;
    s16 md;
    s16 st;
    s16 k;

    grZGeneWork->ents[s].rank_riders = 0;
    grZGeneWork->ents[s].lap_riders = 0;
    grZGeneWork->ents[s].range_riders = 0;
    for (i = 0; i < 4; i++) {
        if (grZGeneCheckers[i].active == 1 && plIsKO(i) == 0) {
            m = 0;
            if (grZGeneData->items[a].var_rank_mask != 0) {
                k = grZGeneCheckers[i].rank;
                if (k >= 0 && k < 4 && (grZGeneData->items[a].var_rank_mask & var_grZGeneRankBits[k])) {
                    m = var_grZGeneRiderBits[i];
                }
            }
            grZGeneWork->ents[s].rank_riders |= m;
            m2 = 0;
            lo = __ir1(grZGeneData->items[a].weights[0] - 1);
            if (lo < 0) {
                m2 = var_grZGeneRiderBits[i];
            } else {
                hi = grZGeneData->items[a].weights[1] - 1;
                c = grZGeneCheckers[i].laps_done;
                if (hi < 0) {
                    hi = 0x7FFF;
                }
                md = grZGeneData->items[a].weights[3];
                if (md > 0) {
                    c = c % md;
                }
                if (lo <= c && c <= hi) {
                    st = grZGeneData->items[a].weights[2];
                    if (st == 1) {
                        m2 = var_grZGeneRiderBits[i];
                    } else if ((c - lo) % st == 0) {
                        m2 = var_grZGeneRiderBits[i];
                    }
                }
            }
            v = 3.4028235e+38f;
            grZGeneWork->ents[s].lap_riders |= m2;
            switch (gmGetIntroState()) {
            case 0:
            case 3:
                if (grZGeneWork->ents[s].course_pos.id != -1) {
                    if (grZGeneCheckers[i].course_pos.id != -1) {
                        if (plIsWrongWay(i) != 0) {
                            v = grGetForwardCourseDistance(grZGeneWork->ents[s].course_pos.id, grZGeneWork->ents[s].course_pos.t, grZGeneCheckers[i].course_pos.id, grZGeneCheckers[i].course_pos.t);
                        } else {
                            v = grGetForwardCourseDistance(grZGeneCheckers[i].course_pos.id, grZGeneCheckers[i].course_pos.t, grZGeneWork->ents[s].course_pos.id, grZGeneWork->ents[s].course_pos.t);
                        }
                        if (-1.0f == v) {
                            v = 3.4028235e+38f;
                        }
                    } else {
                        v = PSVECDistance(&grZGeneCheckers[i].pos, &grZGeneWork->ents[s].pos);
                    }
                } else {
                    v = PSVECDistance(&grZGeneCheckers[i].pos, &grZGeneWork->ents[s].pos);
                }
                break;
            case 4:
                break;
            }
            if (3.4028235e+38f != v) {
                if (v < 0.0f) {
                    v = -v;
                }
                if (v <= grZGeneData->items[a].rider_radius && v > grZGeneData->info->rider_radius) {
                    grZGeneWork->ents[s].range_riders |= var_grZGeneRiderBits[i];
                }
            }
        }
    }
    if (grZGeneWork->ents[s].rank_riders != 0) {
        grZGeneWork->ents[s].block.b.rank = 0;
    } else {
        grZGeneWork->ents[s].block.b.rank = 1;
    }
    if (grZGeneWork->ents[s].lap_riders != 0) {
        grZGeneWork->ents[s].block.b.lap = 0;
    } else {
        grZGeneWork->ents[s].block.b.lap = 1;
    }
    if (grZGeneWork->ents[s].range_riders != 0) {
        grZGeneWork->ents[s].block.b.range = 0;
    } else {
        grZGeneWork->ents[s].block.b.range = 1;
    }
}

void grZGeneCombineRankLapBlock(s32 s, s32 a) {
    switch (grZGeneData->items[a].var_block_rule) {
    case 0:
        grZGeneWork->ents[s].block.b.rank = 0;
        grZGeneWork->ents[s].block.b.lap = 0;
        break;
    case 1:
        grZGeneWork->ents[s].block.b.rank = grZGeneWork->ents[s].block.b.rank ^ 1;
        grZGeneWork->ents[s].block.b.lap = grZGeneWork->ents[s].block.b.lap ^ 1;
        break;
    case 2:
        if (!grZGeneWork->ents[s].block.b.rank || !grZGeneWork->ents[s].block.b.lap) {
            grZGeneWork->ents[s].block.b.rank = 0;
            grZGeneWork->ents[s].block.b.lap = 0;
        } else {
            grZGeneWork->ents[s].block.b.rank = 1;
            grZGeneWork->ents[s].block.b.lap = 1;
        }
        break;
    case 3:
        if (grZGeneWork->ents[s].block.b.rank || grZGeneWork->ents[s].block.b.lap) {
            grZGeneWork->ents[s].block.b.rank = 1;
            grZGeneWork->ents[s].block.b.lap = 1;
        }
        break;
    case 4:
        if (grZGeneWork->ents[s].block.b.rank == 0 && grZGeneWork->ents[s].block.b.lap == 1) {
            grZGeneWork->ents[s].block.b.rank = 0;
            grZGeneWork->ents[s].block.b.lap = 0;
        } else if (grZGeneWork->ents[s].block.b.rank == 1 && grZGeneWork->ents[s].block.b.lap == 0) {
            grZGeneWork->ents[s].block.b.rank = 0;
            grZGeneWork->ents[s].block.b.lap = 0;
        } else {
            grZGeneWork->ents[s].block.b.rank = 1;
            grZGeneWork->ents[s].block.b.lap = 1;
        }
        break;
    }
}

#pragma inline_max_size(10000)

#define KV 0.0f
#define ABS(x) ((x) < 0.0f ? -(x) : (x))

static inline s32 noneNear(Vec3* pos, f32 r)
{
    s32 i;
    s32 ok = 1;
    f32 d;
    for (i = 0; i < 4; i++) {
        if (grZGeneCheckers[i].active == 1) {
            d = pos->x - grZGeneCheckers[i].pos.x;
            if (d < KV) {
                d = -d;
            }
            if (d < r) {
                d = pos->z - grZGeneCheckers[i].pos.z;
                if (d < KV) {
                    d = -d;
                }
                if (d < r) {
                    d = pos->y - grZGeneCheckers[i].pos.y;
                    if (d < KV) {
                        d = -d;
                    }
                    if (d < r) {
                        if (ABS(PSVECDistance(pos, &grZGeneCheckers[i].pos)) < r) {
                            ok = 0;
                        }
                    }
                }
            }
        }
    }
    return ok;
}

#define ST (grZGeneWork->ents[s])
#define AR (grZGeneData->items[a])
#define CFG (grZGeneData->info)

static inline void checkOccupied(s32 s)
{
    if (ST.id == NULL) {
        ST.block.b.occupied = 0;
    } else {
        ST.block.b.occupied = 1;
    }
}

static inline void checkFull(s32 s)
{
    if (grZGeneWork->alive_num < CFG->alive_max[grZGeneWork->player_num - 1]) {
        ST.block.b.full = 0;
    } else {
        ST.block.b.full = 1;
    }
}

static inline void checkInterval(s32 s, s32 a)
{
    ST.block.b.interval = 1;
    if (AR.interval > 0 && grZGeneWork->frame % AR.interval == 0) {
        ST.block.b.interval = 0;
    }
}

static inline void checkDelay(s32 s)
{
    if (ST.respawn_delay == 0) {
        ST.block.b.delay = 0;
    } else {
        ST.block.b.delay = 1;
    }
}

static inline void mode1(s32 s, s32 a)
{
    Vec3 vec1;
    s32 i;

    checkOccupied(s);
    if (ST.block.b.occupied != 1) {
        if (!noneNear(&ST.pos, AR.rider_radius)) {
            if (noneNear(&ST.pos, CFG->rider_radius)) {
                checkFull(s);
                if (ST.block.b.full != 1) {
                    if (AR.spawn_limit == 0) {
                        ST.block.b.limit = 0;
                    } else if (ST.spawn_count < AR.spawn_limit) {
                        ST.block.b.limit = 0;
                    } else {
                        ST.block.b.limit = 1;
                    }
                    if (ST.block.b.limit != 1) {
                        checkInterval(s, a);
                        if (ST.block.b.interval != 1) {
                            checkDelay(s);
                            if (ST.block.b.delay != 1) {
                                grZGeneUpdateSlotRiders(s, a);
                                grZGeneCombineRankLapBlock(s, a);
                            }
                        }
                    }
                }
            }
        }
    } else {
        ST.var_far_riders = 0;
        Enemy_GetPos(ST.id, &vec1);
        for (i = 0; i < 4; i++) {
            if (grZGeneCheckers[i].active == 1) {
                if (noneNear(&vec1, AR.near_radius)) {
                    ST.var_far_riders |= var_grZGeneRiderBits[i];
                }
            }
        }
        if (ST.var_far_riders) {
            ST.block.b.var_no_rider_near = 1;
        } else {
            ST.block.b.var_no_rider_near = 0;
        }
    }
}

static inline void mode2(s32 s, s32 a)
{
    checkOccupied(s);
    if (ST.block.b.occupied != 1) {
        checkFull(s);
        if (ST.block.b.full != 1) {
            checkInterval(s, a);
            if (ST.block.b.interval != 1) {
                checkDelay(s);
                if (ST.block.b.delay != 1) {
                    if (noneNear(&ST.pos, CFG->rider_radius)) {
                        if (!noneNear(&ST.pos, AR.var_far_radius)) {
                            ST.block.b.range = 0;
                        }
                    }
                }
            }
        }
    }
}

static inline void mode3(s32 s, s32 a)
{
    Vec3 vec3;
    s32 i;

    switch (AR.var_alive_group) {
    case 1:
    case 2:
        checkOccupied(s);
        if (ST.block.b.occupied != 1) {
            if (AR.var_alive_group == 1) {
                checkFull(s);
            } else {
                if (grZGeneWork->st_alive_num < CFG->st_alive_max[grZGeneWork->player_num - 1]) {
                    ST.block.b.full = 0;
                } else {
                    ST.block.b.full = 1;
                }
            }
            if (ST.block.b.full != 1) {
                checkInterval(s, a);
                if (ST.block.b.interval != 1) {
                    checkDelay(s);
                    if (ST.block.b.delay != 1) {
                        if (noneNear(&ST.pos, CFG->rider_radius)) {
                            if (!noneNear(&ST.pos, AR.var_spawn_radius)) {
                                ST.block.b.range = 0;
                            }
                        }
                    }
                }
            }
        } else {
            ST.var_far_riders = 0;
            Enemy_GetPos(ST.id, &vec3);
            for (i = 0; i < 4; i++) {
                if (grZGeneCheckers[i].active == 1) {
                    if (noneNear(&vec3, AR.var_far_radius)) {
                        ST.var_far_riders |= var_grZGeneRiderBits[i];
                    }
                }
            }
            if (ST.var_far_riders) {
                ST.block.b.var_no_rider_near = 1;
            } else {
                ST.block.b.var_no_rider_near = 0;
            }
        }
        break;
    }
}

void grZGeneUpdateSlotBlock(s32 s, s32 a)
{
    switch (CFG->mode) {
    case 1:
        mode1(s, a);
        break;
    case 2:
        mode2(s, a);
        break;
    case 3:
        mode3(s, a);
        break;
    }
}

/* remaining share of the timed mode (grZGeneCreateGObj, grZGeneProc). A plain static, compiled here: its
 * int-to-float magic takes its .sdata2 slot ahead of grZGenePickEnemyKind's 1.0f. */
static f32 getTimeRate(void) {
    return (f32)grZGeneWork->time_left / (f32)grZGeneWork->time_total;
}

/* pick a kind to spawn: group 0's list (GrZGeneData.groups[0]) picks the weight column, then a weighted roll over the
 * kinds' weights[column]; returns the kind's kind and stores its index in *out (-1 / -1 if nothing is picked) */
s32 grZGenePickEnemyKind(s32* out)
{
    GrZGeneData* data;
    GrZGenePair* list;
    GrZGenePair* pairs;
    s32 total;
    s32 i;
    s32 col;
    s32 roll;
    s32 result;
    s16 w;
    GrZGeneKindData** items;

    *out = -1;
    result = -1;
    total = 0;
    col = 0;
    data = grZGeneData;
    list = *data->groups;
    pairs = *data->groups;
    for (i = 0; list[i].kind != -1 && (*data->groups)[i].weight != -1; i++) {
        total += (*data->groups)->weight;
    }
    if (total > 0) {
        total = (f32)total * (1.0f - grZGeneWork->time_rate);
        for (i = 0; list[i].kind != -1 && (*data->groups)[i].weight != -1; i++) {
            if (total < (*data->groups)[i].weight) {
                col = pairs[i].kind - 0x50;
                break;
            }
        }
        total = 0;
        for (i = 0; i < data->item_num; i++) {
            w = data->items[i].weights[col];
            if (w > 0) {
                total += w;
            }
        }
        if (total > 0) {
            HSD_RandSeedPtr = grZGeneRandSeedPtr;
            roll = HSD_Randi(total);
            HSD_RandSeedPtr = &HSD_RandDefaultSeed;
            data = grZGeneData;
            items = &data->items;
            for (i = 0, total = 0; i < data->item_num; i++) {
                w = data->items[i].weights[col];
                if (w > 0) {
                    total += w;
                    if (roll < total) {
                        result = (*items)[i].kind;
                        *out = i;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

s32 grZGeneIsMicUsed(void) {
    GrZGeneChecker* g = grZGeneCheckers;
    return (g[0].has_mic | g[1].has_mic | g[2].has_mic | g[3].has_mic) != 0;
}

s32 grZGeneIsBombBlasting(void) {
    GrZGeneChecker* g = grZGeneCheckers;
    return (g[0].bomb_blasting | g[1].bomb_blasting | g[2].bomb_blasting | g[3].bomb_blasting) != 0;
}

static HSD_GObj* grZGeneCreateEnemy(s32 spawn_slot, s32 id, s32 a) {
    HSD_GObj* ret = NULL;
    EmSpawnDesc desc;
    f32 f;
    s32 var;
    s32 r;

    if (grZGeneIsMicUsed()) {
        id = -1;
    }
    if (id > -1 && id < 0x4F) {
        desc.kind = id;
        desc.pos = grZGeneWork->ents[spawn_slot].pos;
        desc.dir = grZGeneWork->ents[spawn_slot].dir;
        desc.up = grZGeneWork->ents[spawn_slot].up;
        f = grZGeneData->items[a].scale;
        if (0.0f != f) {
            if (f < 0.0f) {
                f = -f;
            }
            desc.scale = f;
        } else {
            desc.scale = 1.0f;
        }
        desc.spawn_index = grZGeneWork->spawn_count;
        desc.spawn_slot = spawn_slot;
        desc.spawn_tag = 0;
        desc.lifetime = grZGeneData->items[a].lifetime < 0 ? -grZGeneData->items[a].lifetime : grZGeneData->items[a].lifetime;
        if (desc.lifetime > 1) {
            var = grZGeneData->items[a].lifetime_var < 0 ? -grZGeneData->items[a].lifetime_var : grZGeneData->items[a].lifetime_var;
            if (var != 0) {
                if (var >= desc.lifetime) {
                    var = desc.lifetime - 1;
                }
                HSD_RandSeedPtr = grZGeneRandSeedPtr;
                r = HSD_Randi(var * 2);
                HSD_RandSeedPtr = &HSD_RandDefaultSeed;
                desc.lifetime += r - var;
            }
        }
        desc.spawn_param = grZGeneData->items[a].spawn_param;
        desc.ground_or_air = 1;
        if (grZGeneData->items[a].var_alive_group == 1) {
            desc.bound_radius = -1.0f;
        } else {
            desc.bound_radius = grZGeneData->items[a].bound_radius;
        }
        desc.bound_center = grZGeneWork->ents[spawn_slot].pos;
        desc.course_pos = grZGeneWork->ents[spawn_slot].course_pos;
        ret = Enemy_Create(&desc);
    }
    return ret;
}

#undef ABS
#define ABS(x) ((x) < 0 ? -(x) : (x))

static inline s32 myRand(s32 n) {
    s32 r;
    HSD_RandSeedPtr = grZGeneRandSeedPtr;
    r = HSD_Randi(n);
    HSD_RandSeedPtr = &HSD_RandDefaultSeed;
    return r;
}

static void grZGeneSpawnEnemy(s32 idx, s32 kind, s32 item) {
    EmSpawnDesc arg;
    HSD_GObj* ret;
    s32 hi;
    s32 r;
    s32 t;
    f32 f;
    GrZGeneSlot* e;

    if (kind > -1) {
        hi = kind & 0xFF00;
        if (hi != 0) {
            kind &= ~0xFF00;
            hi = (hi >> 8) - 1;
            grZGeneWork->hist[hi].vals[grZGeneWork->hist[hi].idx] = kind;
            grZGeneWork->hist[hi].idx = (grZGeneWork->hist[hi].idx + 1) % 5;
        } else {
            kind &= ~0xFF00;
        }
    }
    ret = NULL;
    if (kind > -1 && kind < 0x4F) {
        arg.kind = kind;
        arg.pos = grZGeneWork->ents[idx].pos;
        arg.dir = grZGeneWork->ents[idx].dir;
        arg.up = grZGeneWork->ents[idx].up;
        f = grZGeneData->items[item].scale;
        if (0.0f != f) {
            if (f < 0.0f) {
                f = -f;
            }
            arg.scale = f;
        } else {
            arg.scale = 1.0f;
        }
        arg.spawn_index = grZGeneWork->spawn_count;
        arg.spawn_slot = idx;
        arg.spawn_tag = 0;
        arg.lifetime = ABS(grZGeneData->items[item].var_slot_lifetime);
        if (arg.lifetime > 1) {
            r = grZGeneData->items[item].var_lifetime_jitter; if ((s16)r < 0) { r = -r; } if (r != 0) {
                if (r >= arg.lifetime) {
                    r = arg.lifetime - 1;
                }
                arg.lifetime += myRand(r * 2) - r;
            }
        }
        arg.spawn_param = grZGeneData->items[item].spawn_param;
        arg.ground_or_air = 1;
        arg.bound_radius = -1.0f;
        arg.course_pos = grZGeneWork->ents[idx].course_pos;
        ret = Enemy_Create(&arg);
    }
    grZGeneWork->ents[idx].id = ret;
    e = &grZGeneWork->ents[idx];
    if (e->id != NULL) {
        e->spawn_count++;
        grZGeneWork->ents[idx].kind = kind;
        grZGeneWork->ents[idx].spawn_index = grZGeneWork->spawn_count;
        grZGeneWork->ents[idx].slot_idx = idx;
        grZGeneWork->ents[idx].active = 1;
        grZGeneWork->ents[idx].item = item;
        grZGeneWork->spawn_count++;
        grZGeneWork->alive_num++;
        grZGeneWork->last_slot = idx;
    } else {
        e->respawn_delay += grZGeneData->info->respawn_delay;
    }
}

static inline s32 filterKind(s32 kind) {
    if (grZGeneIsMicUsed()) {
        kind = -1;
    }
    if (grZGeneIsBombBlasting()) {
        kind = -1;
    }
    return kind;
}

static void grZGeneSpawnChainEnemy(s32 idx, s32 kind, s32 item) {
    EmSpawnDesc arg;
    s32 k;
    HSD_GObj* ret = NULL;
    f32 f;
    GrZGeneSlot* e;
    s32 i;

    k = filterKind(kind);
    if (k > -1 && k < 0x4F) {
        arg.kind = k;
        arg.pos = grZGeneWork->ents[idx].pos;
        arg.dir = grZGeneWork->ents[idx].dir;
        arg.up = grZGeneWork->ents[idx].up;
        f = grZGeneData->items[item].scale;
        if (0.0f != f) {
            if (f < 0.0f) {
                f = -f;
            }
            arg.scale = f;
        } else {
            arg.scale = 1.0f;
        }
        arg.spawn_index = grZGeneWork->spawn_count;
        arg.spawn_slot = idx;
        arg.spawn_tag = 0;
        arg.lifetime = ABS(grZGeneData->items[item].var_chain_lifetime);
        arg.spawn_param = grZGeneData->items[item].spawn_param;
        arg.ground_or_air = 1;
        arg.bound_radius = -1.0f;
        if (grIsCourseOneWay() == 0 && grGetEnemyZonePos(&arg.bound_center, &arg.bound_radius) != 0) {
            arg.bound_radius -= 4.0f;
        } else {
            arg.bound_radius = -1.0f;
        }
        arg.course_pos = grZGeneWork->ents[idx].course_pos;
        ret = Enemy_Create(&arg);
    }
    grZGeneWork->ents[idx].id = ret;
    e = &grZGeneWork->ents[idx];
    if (e->id != NULL) {
        e->spawn_count++;
        grZGeneWork->ents[idx].kind = kind;
        grZGeneWork->ents[idx].spawn_index = grZGeneWork->spawn_count;
        grZGeneWork->ents[idx].slot_idx = idx;
        grZGeneWork->ents[idx].active = 1;
        grZGeneWork->ents[idx].item = item;
        grZGeneWork->spawn_count++;
        grZGeneWork->alive_num++;
        grZGeneWork->last_slot = idx;
        for (i = 0; i < grGetEnemyposNum(); i++) {
            grZGeneWork->ents[i].respawn_delay += 2;
        }
    } else {
        grZGeneWork->ents[idx].respawn_delay += myRand(grZGeneData->info->respawn_random) + grZGeneData->info->respawn_delay;
    }
}

/* grZGeneUpdateSlot is five inline levels deep and too large for the default inline limits */

/* weight of entry i of group k (kinds 0x50..0x5E name a group, GrZGeneData.groups[k - 0x50]): its weight, scaled by
 * GrZGeneParam.var_recent_weight_scale[j] when the entry's kind is the j-th most recent pick in the group's history ring */
static inline s32 groupWeight(s32 k, s32 i) {
    GrZGenePair* p = &grZGeneData->groups[k - 0x50][i];
    s32 w = p->weight;
    s32 a;
    s32 j;
    s32 h = grZGeneWork->hist[k - 0x50].idx;
    a = p->kind;
    for (j = 0; j < 5; j++) {
        if (a == grZGeneWork->hist[k - 0x50].vals[h]) {
            w = w * grZGeneData->info->var_recent_weight_scale[j];
            break;
        }
        h = (h + 1) % 5;
    }
    return w;
}

/* weighted roll over group k's entries; -1 if there are no groups or no weight */
static inline s32 pickGroup(s32 k) {
    s32 res = -1;
    s32 total;
    s32 r;
    s32 sum;
    s32 i;
    s32 w;
    if (grZGeneData->groups != NULL) {
        total = 0;
        for (i = 0; grZGeneData->groups[k - 0x50][i].weight != -1; i++) {
            w = groupWeight(k, i);
            if (w > 0) {
                total += w;
            }
        }
        if (total > 0) {
            r = myRand(total);
            sum = 0;
            for (i = 0; grZGeneData->groups[k - 0x50][i].weight != -1; i++) {
                w = groupWeight(k, i);
                if (w > 0) {
                    sum += w;
                    if (r < sum) {
                        res = grZGeneData->groups[k - 0x50][i].kind;
                        break;
                    }
                }
            }
        }
    }
    return res;
}

/* while *pk names a group, replace it by a roll of that group; the final kind carries the last group's
 * number (1-based) in bits 8..15 so that the caller can record it in the group's history */
static inline void resolveGroup(s32* pk, s32* pgrp) {
    s32 res;
    if (*pk != -1 && *pk >= 0x50 && *pk < 0x5F) {
        do {
            *pgrp = *pk - 0x4F;
            res = pickGroup(*pk);
            *pk = res;
        } while (res >= 0x50 && res < 0x5F);
        if (res > -1) {
            *pk |= *pgrp << 8;
        }
    }
}

/* generator mode 1: weighted roll over the row's kinds1 / w1 */
static inline s32 pickKind1(s32 item) {
    s32 total;
    s32 kind;
    s32 i;
    s32 r;
    s32 sum;
    total = 0;
    kind = -1;
    for (i = 0; grZGeneData->picks[item].w1[i] != -1 && i < 4; i++) {
        total += grZGeneData->picks[item].w1[i];
    }
    if (total > 0) {
        sum = 0;
        r = myRand(total);
        for (i = 0; grZGeneData->picks[item].w1[i] != -1 && i < 4; i++) {
            sum += grZGeneData->picks[item].w1[i];
            if (r < sum) {
                kind = grZGeneData->picks[item].kinds1[i];
                break;
            }
        }
    }
    return kind;
}

/* generator mode 3: weighted roll over the row's kinds3 / w3 */
static inline s32 pickKind3(s32 item) {
    s32 total;
    s32 kind;
    s32 i;
    s32 r;
    s32 sum;
    total = 0;
    kind = -1;
    for (i = 0; grZGeneData->picks[item].w3[i] != -1 && i < 5; i++) {
        total += grZGeneData->picks[item].w3[i];
    }
    if (total > 0) {
        sum = 0;
        r = myRand(total);
        for (i = 0; grZGeneData->picks[item].w3[i] != -1 && i < 5; i++) {
            sum += grZGeneData->picks[item].w3[i];
            if (r < sum) {
                kind = grZGeneData->picks[item].kinds3[i];
                break;
            }
        }
    }
    return kind;
}

/* spawn an enemy for slot idx from kind row item, by generator mode (GrZGeneParam.mode) */
void grZGeneUpdateSlot(s32 idx, s32 item) {
    s32 kind;
    s32 hi;
    s32 grp;
    s32 out;
    GrZGeneSlot* e;

    switch (grZGeneData->info->mode) {
    case 1:
        e = &grZGeneWork->ents[idx];
        if (!e->block.b.occupied) {
            if (!e->block.b.full && !e->block.b.limit && !e->block.b.interval && !e->block.b.delay && !e->block.b.rank && !e->block.b.lap &&
                !e->block.b.range) {
                kind = pickKind1(item);
                resolveGroup(&kind, &grp);
                grZGeneSpawnEnemy(idx, kind, item);
            }
        } else if (!e->block.b.var_no_rider_near && 0.0f != Enemy_CanDespawn(e->id) &&
                grZGeneWork->ents[idx].id != NULL && idx == Enemy_GetSpawnSlot(grZGeneWork->ents[idx].id)) {
            EventActor_Destroy(grZGeneWork->ents[idx].id);
        }
        break;
    case 2:
        if (!grZGeneWork->ents[idx].block.b.occupied && !grZGeneWork->ents[idx].block.b.full &&
            !grZGeneWork->ents[idx].block.b.interval && !grZGeneWork->ents[idx].block.b.delay &&
            !grZGeneWork->ents[idx].block.b.range && (kind = grZGenePickEnemyKind(&out)) != -1) {
            grZGeneSpawnChainEnemy(idx, kind, out);
        }
        break;
    case 3:
        switch (grZGeneData->items[item].var_alive_group) {
        case 1:
        case 2:
            e = &grZGeneWork->ents[idx];
            if (!e->block.b.occupied) {
                if (!e->block.b.full && !e->block.b.interval && !e->block.b.delay && !e->block.b.range) {
                    kind = pickKind3(item);
                    resolveGroup(&kind, &grp);
                    if (kind > -1) {
                        hi = kind & 0xFF00;
                        if (hi != 0) {
                            kind &= ~0xFF00;
                            hi = (hi >> 8) - 1;
                            grZGeneWork->hist[hi].vals[grZGeneWork->hist[hi].idx] = kind;
                            grZGeneWork->hist[hi].idx = (grZGeneWork->hist[hi].idx + 1) % 5;
                        } else {
                            kind &= ~0xFF00;
                        }
                    }
                    grZGeneWork->ents[idx].id = grZGeneCreateEnemy(idx, kind, item);
                    e = &grZGeneWork->ents[idx];
                    if (e->id != NULL) {
                        e->spawn_count++;
                        grZGeneWork->ents[idx].kind = kind;
                        grZGeneWork->ents[idx].spawn_index = grZGeneWork->spawn_count;
                        grZGeneWork->ents[idx].slot_idx = idx;
                        grZGeneWork->ents[idx].active = 1;
                        grZGeneWork->ents[idx].item = item;
                        grZGeneWork->spawn_count++;
                        if (kind < 0x18) {
                            grZGeneWork->alive_num++;
                        } else {
                            grZGeneWork->st_alive_num++;
                        }
                    } else {
                        e->respawn_delay += grZGeneData->info->respawn_delay;
                    }
                }
            } else if (!e->block.b.var_no_rider_near && 0.0f != Enemy_CanDespawn(e->id) &&
                grZGeneWork->ents[idx].id != NULL && idx == Enemy_GetSpawnSlot(grZGeneWork->ents[idx].id)) {
                EventActor_Destroy(grZGeneWork->ents[idx].id);
            }
            break;
        }
        break;
    }
}

void grZGenePreloadEnemies(s32 kind) {
    s16* p;
    s32 flags;
    s16* arr;
    s16 id;
    char* r;

    flags = 0;
    arr = (s16*)stGetEnemyKinds(kind);
    if (arr != NULL) {
        for (p = arr; (id = *p) != -1; p++) {
            r = fn_Enemy_GetKindFilename(id);
            if (r != NULL) {
                flags |= (id < 0x4C) ? 1 : 2;
                lbDvd_CreatePreloadEntry(2, r, 4, 4, 0, 1, 7, 8, 0);
            }
        }
        if (flags & 1) {
            efPreloadEnemy();
        }
    }
}

void grZGeneResetGlobals(void) {
    s32 flag = 0;

    if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 1) {
        flag = 1;
    }
    if (flag != 0) {
        HSD_RandSeedPtr = grZGeneRandSeedPtr = &grZGeneRandSeed;
        *grZGeneRandSeedPtr = 1;
        HSD_RandSeedPtr = &HSD_RandDefaultSeed;
    } else {
        grZGeneRandSeedPtr = HSD_RandSeedPtr;
    }
    grZGeneData = NULL;
    grZGeneWork = NULL;
    grZGeneCheckers = NULL;
}

void grLoadStageEnemies(GrGlobal* gp) {
    s32 flag = 0;
    s16* p;
    s16* arr;

    if (gmGetCurrentMajor() == 6 && gmGetCityMode() == 2) {
        flag = 1;
    }
    if (flag == 0) {
        arr = (s16*)stGetEnemyKinds(stGetCurrentStageKind());
        if (arr != NULL) {
            for (p = arr; *p != -1; p++) {
                Enemy_CheckAndLoad(*p);
            }
        }
    }
}

static inline void allocWork(void) {
    grZGeneWork = HSD_ObjAlloc(&grZGeneWork_alloc_data);
    memset(grZGeneWork, 0, 0x3C);
    grZGeneWork->gobj = 0;
    grZGeneWork->ents = NULL;
    grZGeneWork->frame = 0;
    grZGeneWork->spawn_count = 0;
    grZGeneWork->alive_num = 0;
    grZGeneWork->st_alive_num = 0;
    grZGeneWork->x18 = 0;
    grZGeneWork->player_num = 0;
    grZGeneWork->last_slot = 0;
    grZGeneWork->minutes = 0;
    grZGeneWork->seconds = 0;
    grZGeneWork->centiseconds = 0;
    grZGeneWork->time_total = 0;
    grZGeneWork->time_left = 0;
    grZGeneWork->time_rate = 0.0f;
    grZGeneWork->next_slot = 0;
}

static inline void allocCheckers(void) {
    s32 i;

    grZGeneCheckers = HSD_ObjAlloc(&var_grZGeneChecker_alloc_data);
    memset(grZGeneCheckers, 0, 0x120);
    for (i = 0; i < 4; i++) {
        initChecker(i);
    }
}

static inline void grZGeneAdd(s32 i) {
    grZGeneWork->ents[i].pos = var_grZGeneZero;
    grZGeneWork->ents[i].dir = var_grZGeneFront;
    grZGeneWork->ents[i].up = var_grZGeneUp;
    grZGeneWork->ents[i].course_pos.id = -1;
    grZGeneWork->ents[i].course_pos.rate = 0.0f;
    grZGeneWork->ents[i].course_pos.t = 0.0f;
    grZGeneWork->ents[i].spawn_count = 0;
    grZGeneWork->ents[i].respawn_delay = 0;
    grZGeneWork->ents[i].rank_riders = 0;
    grZGeneWork->ents[i].lap_riders = 0;
    grZGeneWork->ents[i].range_riders = 0;
    grZGeneWork->ents[i].var_far_riders = 0;
    grZGeneWork->ents[i].x3E = 0;
    grZGeneWork->ents[i].x40 = -1;
    grZGeneWork->ents[i].x42 = -1;
    grZGeneWork->ents[i].x44 = -1;
    grZGeneWork->ents[i].x46 = -1;
    grZGeneWork->ents[i].x48 = -1;
    grZGeneWork->ents[i].block.h = 0xFFFF;
    grZGeneWork->ents[i].block.b.low = 0;
    grZGeneWork->ents[i].kind = -1;
    grZGeneWork->ents[i].spawn_index = 0;
    grZGeneWork->ents[i].slot_idx = 0;
    grZGeneWork->ents[i].active = 0;
    grZGeneWork->ents[i].b6 = 0;
    grZGeneWork->ents[i].id = NULL;
    grZGeneWork->ents[i].item = -1;
    switch (grZGeneData->info->mode) {
    case 1:
        grGetEnemypos(grZGeneData->items[i].point,
            &grZGeneWork->ents[i].pos, &grZGeneWork->ents[i].dir,
            &grZGeneWork->ents[i].up);
        if (grIsCourse() != 0) {
            if (grFindCoursePosition(&grZGeneWork->ents[i].pos, &grZGeneWork->ents[i].course_pos) == 0) {
                OSReport("grZGeneAdd    this point is unknown course    point:%d\n", i);
            }
        }
        break;
    case 2:
        grGetEnemypos(i,
            &grZGeneWork->ents[i].pos, &grZGeneWork->ents[i].dir,
            &grZGeneWork->ents[i].up);
        break;
    case 3:
        grGetEnemypos(grZGeneData->items[i].point,
            &grZGeneWork->ents[i].pos, &grZGeneWork->ents[i].dir,
            &grZGeneWork->ents[i].up);
        break;
    }
}

void grZGeneInit(GrGlobal* gp) {
    GrZGeneData* cfg;
    s32 i;

    if (gmGetEnemyReq() != 0) {
        cfg = grGetZGeneData(gp);
    } else {
        cfg = NULL;
    }
    grZGeneData = cfg;
    if (cfg != NULL && cfg->info != NULL && cfg->item_num != 0 && cfg->items != NULL) {
        HSD_ObjAllocInit(&grZGeneWork_alloc_data, 0x3C, 4);
        HSD_ObjAllocInit(&var_grZGeneSlot_alloc_data, grGetEnemyposNum() * 0x5C, 4);
        HSD_ObjAllocInit(&var_grZGeneChecker_alloc_data, 0x120, 4);
        HSD_ObjAllocInit(&var_grZGeneHist_alloc_data, grZGeneData->group_num * 0xC, 4);
        allocWork();
        grZGeneWork->ents = HSD_ObjAlloc(&var_grZGeneSlot_alloc_data);
        memset(grZGeneWork->ents, 0, grGetEnemyposNum() * 0x5C);
        for (i = 0; i < grGetEnemyposNum(); i++) {
            grZGeneAdd(i);
        }
        allocCheckers();
        grZGeneWork->hist = HSD_ObjAlloc(&var_grZGeneHist_alloc_data);
        memset(grZGeneWork->hist, 0, grZGeneData->group_num * 0xC);
        for (i = 0; i < grZGeneData->group_num; i++) {
            grZGeneWork->hist[i].idx = 0;
            grZGeneWork->hist[i].vals[0] = -1;
            grZGeneWork->hist[i].vals[1] = -1;
            grZGeneWork->hist[i].vals[2] = -1;
            grZGeneWork->hist[i].vals[3] = -1;
            grZGeneWork->hist[i].vals[4] = -1;
        }
        return;
    }
    HSD_ObjAllocInit(&grZGeneWork_alloc_data, 0x3C, 4);
    HSD_ObjAllocInit(&var_grZGeneChecker_alloc_data, 0x120, 4);
    allocWork();
    allocCheckers();
}

static inline void updateAll(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        updatePlayer(i);
    }
}

static inline void resetEnt(s32 i) {
    if (grZGeneWork->ents[i].respawn_delay > 0) {
        grZGeneWork->ents[i].respawn_delay--;
    }
    grZGeneWork->ents[i].block.h = 0xFFFF;
    grZGeneWork->ents[i].block.b.low = 0;
}

static inline void checkNodes(void) {
    HSD_GObj* n;
    s32 idx;
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        if (WeaponGObj_GetKind(n) == 4 && wnBomb_IsBlast(n) != 0) {
            idx = WeaponGObj_GetOwnerPly(n);
            if (idx != 5) {
                grZGeneCheckers[idx].bomb_blasting = (grZGeneCheckers[idx].active == 1);
            }
        }
    }
}

static inline void setupPlayer(s32 i) {
    s32 k;
    if (grZGeneCheckers[i].active != 0) return;
    switch (plGetPKind(i)) {
    case 0:
    case 1:
    if ((grZGeneCheckers[i].rider_gobj = plGetRiderGObj(i)) != NULL) {
        grZGeneCheckers[i].active = 1;
        updatePlayer(i);
        grZGeneWork->player_num++;
    }
        break;
    case 2:
    case 3:
        break;
    }

}

void grZGeneCreateGObj(void) {
    void (*cb)(HSD_GObj*);
    s32 i;
    GrZGeneData* data = grZGeneData;

    if (data != NULL && data->info != NULL && data->item_num != 0 && data->items != NULL) {
        if (var_grZGeneProcStop[1] == 0) {
            cb = NULL;
            switch (data->info->mode) {
            case 1:
            case 3:
                cb = grZGeneProc;
                break;
            case 2:
                cb = grZGeneProc;
                City_GetMinSecMs(&grZGeneWork->minutes, &grZGeneWork->seconds, &grZGeneWork->centiseconds);
                grZGeneWork->time_left = (s32)(0.6f * grZGeneWork->centiseconds) +
                    (grZGeneWork->seconds + grZGeneWork->minutes * 60) * 60;
                grZGeneWork->time_total = grZGeneWork->time_left;
                grZGeneWork->time_rate = getTimeRate();
                break;
            }
            if (cb != NULL) {
                grZGeneWork->gobj = GObj_Create(9, 3, 0);
                if (grZGeneWork->gobj != NULL) {
                    HSD_GObj_SetupProc(grZGeneWork->gobj, cb, 0);
                    Enemy_InitSounds(grZGeneWork->gobj);
                }
            }
            for (i = 0; i < 4; i++) {
                setupPlayer(i);
            }
            var_grZGeneProcStop[0] = 0;
        }
    } else {
        grZGeneWork->gobj = GObj_Create(9, 3, 0);
        if (grZGeneWork->gobj != NULL) {
            HSD_GObj_SetupProc(grZGeneWork->gobj, grZGeneCheckerProc, 0);
        }
        for (i = 0; i < 4; i++) {
                setupPlayer(i);
            }
            var_grZGeneProcStop[0] = 0;
    }
}

void grZGeneProc(HSD_GObj* gobj) {
    s32 j;
    s32 i;
    s32 m;
    s32 k;

    if (var_grZGeneProcStop[0] == 0) {
        switch (grZGeneData->info->mode) {
        case 2:
            City_GetMinSecMs(&grZGeneWork->minutes, &grZGeneWork->seconds, &grZGeneWork->centiseconds);
            grZGeneWork->time_left = (s32)(0.6f * grZGeneWork->centiseconds) +
                (grZGeneWork->seconds + grZGeneWork->minutes * 60) * 60;
            if (grZGeneWork->time_left <= 0) {
                grZGeneWork->time_left = 0;
                grZGeneWork->time_rate = 0.0f;
            } else {
                grZGeneWork->time_rate = getTimeRate();
            }
            break;
        case 1:
        case 3:
            break;
        }
        updateAll();
        checkNodes();
        switch (grZGeneData->info->mode) {
        case 1:
            i = grZGeneWork->last_slot;
            for (j = 0; j < grZGeneData->item_num; j++) {
                resetEnt(i);
                grZGeneUpdateSlotBlock(i, i);
                grZGeneUpdateSlot(i, i);
                i = (i + 1) % grZGeneData->item_num;
            }
            break;
        case 3:
            m = 0;
            k = myRand(grZGeneData->item_num);
            for (; m < grZGeneData->item_num; m++) {
                resetEnt(k);
                grZGeneUpdateSlotBlock(k, k);
                grZGeneUpdateSlot(k, k);
                k = (k + 1) % grZGeneData->item_num;
            }
            break;
        case 2:
            for (i = 0; i < grGetEnemyposNum(); i++) {
                resetEnt(i);
            }
            for (i = 0; i < grGetEnemyposNum(); i++) {
                if (grZGeneWork->alive_num >= grZGeneData->info->alive_max[grZGeneWork->player_num - 1]) {
                    break;
                }
                grZGeneUpdateSlotBlock(grZGeneWork->next_slot, 0);
                grZGeneUpdateSlot(grZGeneWork->next_slot, 0);
                grZGeneWork->next_slot = (grZGeneWork->next_slot + 1) % grGetEnemyposNum();
            }
            break;
        }
    }
    grZGeneWork->frame++;
}

void grZGeneCheckerProc(HSD_GObj* gobj) {
    HSD_GObj* n;
    s32 idx;

    if (var_grZGeneProcStop[0] == 0) {
        updateAll();
        for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
            if (WeaponGObj_GetKind(n) == 4 && wnBomb_IsBlast(n) != 0) {
                idx = WeaponGObj_GetOwnerPly(n);
                if (idx != 5) {
                    grZGeneCheckers[idx].bomb_blasting = (grZGeneCheckers[idx].active == 1);
                }
            }
        }
    }
    grZGeneWork->frame++;
}

void grZGeneDeactivateSlot(HSD_GObj* id) {
    s32 idx;

    if (id != NULL) {
        idx = Enemy_GetSpawnSlot(id);
        if (idx >= 0) {
            if (grZGeneWork->ents[idx].id == id) {
                grZGeneWork->ents[idx].active = 0;
            }
        }
    }
}

s32 grZGeneReleaseSlot(HSD_GObj* id) {
    s32 ret = 0;
    s32 idx;
    s16 old;
    s32 r;

    if (id != NULL) {
        idx = Enemy_GetSpawnSlot(id);
        if (idx >= 0) {
            if (grZGeneWork->ents[idx].id == id) {
                old = grZGeneWork->ents[idx].kind;
                grZGeneWork->ents[idx].kind = -1;
                grZGeneWork->ents[idx].spawn_index = 0;
                grZGeneWork->ents[idx].slot_idx = 0;
                grZGeneWork->ents[idx].active = 0;
                grZGeneWork->ents[idx].b6 = 0;
                grZGeneWork->ents[idx].id = NULL;
                grZGeneWork->ents[idx].item = -1;
                switch (grZGeneData->info->mode) {
                case 1:
                case 2:
                    grZGeneWork->alive_num--;
                    break;
                case 3:
                    if (old < 0x18) {
                        grZGeneWork->alive_num--;
                    } else {
                        grZGeneWork->st_alive_num--;
                    }
                    break;
                }
                r = grZGeneData->info->respawn_random;
                HSD_RandSeedPtr = grZGeneRandSeedPtr;
                r = HSD_Randi(r);
                HSD_RandSeedPtr = &HSD_RandDefaultSeed;
                ret = 1;
                grZGeneWork->ents[idx].respawn_delay += r;
            }
        }
    }
    return ret;
}

static inline s32 isClearOfCheckers(Vec3* pos, f32 threshold) {
    s32 i;
    s32 result;
    f32 delta;
    f32 distance;
    result = 1;
    for (i = 0; i < 4; i++) {
        if (grZGeneCheckers[i].active == 1) {
            delta = pos->x - grZGeneCheckers[i].pos.x;
            if (delta < 0.0f) {
                delta = -delta;
            }
            if (delta < threshold) {
                delta = pos->z - grZGeneCheckers[i].pos.z;
                if (delta < 0.0f) {
                    delta = -delta;
                }
                if (delta < threshold) {
                    delta = pos->y - grZGeneCheckers[i].pos.y;
                    if (delta < 0.0f) {
                        delta = -delta;
                    }
                    if (delta < threshold) {
                        distance = PSVECDistance(pos, &grZGeneCheckers[i].pos);
                        if (distance < 0.0f) {
                            distance = -PSVECDistance(pos, &grZGeneCheckers[i].pos);
                        } else {
                            distance = PSVECDistance(pos, &grZGeneCheckers[i].pos);
                        }
                        if (distance < threshold) {
                            result = 0;
                        }
                    }
                }
            }
        }
    }
    return result;
}
s32 grZGeneIsPosClearOfCheckers(Vec3* pos, f32 threshold)
{
    s32 result;

    result = isClearOfCheckers(pos, threshold);
    return result;
}

s32 grZGeneIsPosOutOfView(Vec3* pos) {
    s32 result;
    s32 i;
    GrZGeneChecker* e;
    Vec3 v;

    result = 1;
    for (i = 0; i < 4; i++) {
        e = &grZGeneCheckers[i];
        if (e->active == 1) {
            v.x = pos->x - e->tgt.x;
            v.y = pos->y - e->tgt.y;
            v.z = pos->z - e->tgt.z;
            if (Enemy_VecIsZero(&v) == 0) {
                lbvector_NormalizeWithAxisFallback(&v, &v);
                if (lbvector_AngleBetween(&grZGeneCheckers[i].dir, &v) < 0.87266463f) {
                    result = 0;
                    break;
                }
            }
        }
    }
    return result;
}

s32 grZGeneIsChainMode(void) {
    s32 r = 0;
    if (grZGeneData != NULL) {
        GrZGeneParam* o = grZGeneData->info;
        if (o != NULL && o->mode == 3) {
            r = 1;
        }
    }
    return r;
}

BOOL grZGeneIsSlotSpawned(s32 i) {
    return grZGeneWork->ents[i].id != NULL;
}

s32 grZGeneGetSlotEnemyKind(s32 i) {
    return grZGeneWork->ents[i].kind;
}

void grZGeneGetSlotEnemyPos(s32 i, Vec3* out) {
    HSD_GObj* obj = grZGeneWork->ents[i].id;
    if (obj != NULL) {
        Enemy_GetPos(obj, out);
    } else {
        out->x = out->y = out->z = 3.4028235e+38f;
    }
}
