/*
 * The dash panels and their container (game/a2d_dashbord.h). The names, records and tables of both classes come from the
 * compiler. The two helpers that read 0.0f, 1.0f, 3600, 1000 and 1/60 stand in front of DashBord_Start: the pool has
 * those five ahead of its own three.
 */
#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/kar_cpp.h"
#include "game/kar_vec.h"
#include "msl/string.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/fl_jobj.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_base.h"
#include "game/a2d_kirby.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_dashbord.h"
#include "game/a2d_unit.h"

inline DashBordContainer* GetDashBordContainer() { return dynamic_cast<DashBordContainer*>(Singleton<DashBordContainer>::instance); }

static const char* getName(GroundQuery* b)
{
    const char* s = b->part->ref->src[-1];
    if (s) {
        return s;
    }
    return "";
}

/* restart the panel joint's animation */
static void restartAnim(HSD_JObj* jobj) { HSD_JObjReqAnimAll(jobj, 0.0f); }

/* the frame speed of a panel's boost, given in km/h */
static f32 boostPerFrame(f32 speed)
{
    f32 v = speed * unitKmPerHour();
    return v / unitMPerFrame();
}

/* The constructor stands here, ahead of Reset: the linker drops it (its only call is inlined below), but it makes the compiler write
 * ~GimmickHandle in front of Reset, and that copy is the one the game keeps. */
DashBord::DashBord(char* h, HSD_JObj* j, s32 k, f32* v) : name(h)
{
    jobj = j;
    kind = k;
    boostSpeed = v;
    Reset();
}

/* a dash panel's reset (run over every panel by DashBordContainer::Reset / DashBordContainer::SetActiveNum): kind 2 panels are shown and
 * animated (DashBord_Start), the others hidden; the panel is active again and its cooldowns cleared */
void DashBord::Reset()
{
    if (kind == 2) {
        HSD_JObjClearFlags(jobj, 0x10);
        DashBord_Start(this);
        state = 1;
    } else {
        HSD_JObjSetFlags(jobj, 0x10);
        state = 0;
    }
    active = 1;
    cooldown[0] = 0;
    cooldown[1] = 0;
    cooldown[2] = 0;
    cooldown[3] = 0;
}

/* starts a dash panel: its animation and its CPU obstacle (DashBord::Reset for kind 2; DashBord::Update's show request
 * inlines the same): the CPU obstacle for kinds 0 / 2, then the joint animation restarted up to the kind's end frame */
extern "C" void DashBord_Start(DashBord* obj)
{
    f32 f;
    switch (obj->kind) {
    case 0:
        f = 20.0f;
        break;
    case 1:
        f = 32.0f;
        break;
    case 2:
        f = 32.0f;
        break;
    default:
        f = 1.0f;
        break;
    }
    switch (obj->kind) {
    case 0:
    case 2:
        CpuObstacleHandle_SetJObj(&obj->cpuObstacle.item, 6, obj->jobj, 2.0f);
        break;
    case 1:
        break;
    }
    FL_JObj_SetAllAObjLoopRangeByFlags(obj->jobj, 0xffff, 1.0f, f);
    FL_JObj_SetAllAObjRateByFlags(obj->jobj, 0xffff, 1.0f);
    restartAnim(obj->jobj);
}

/* a dash panel's frame: count the per-kart cooldowns down, then carry out a show (3) / hide (4) request */
void DashBord::Update() {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (cooldown[i] != 0) {
            cooldown[i]--;
        }
    }
    if (state == 3) {
        HSD_JObjClearFlags(jobj, 0x10);
        DashBord_Start(this);
        state = 1;
    } else if (state == 4) {
        HSD_JObjSetFlags(jobj, 0x10);
        state = 0;
    }
}

/* the panels' activation (BG0000::Update passes BG0000's dashPanelCount parameter): nothing while the active count is
 * 0; a changed count reactivates the first n panels (DashBordContainer::SetActiveNum), then every panel runs its
 * frame */
void DashBordContainer::Update(s32 activeCount)
{
    if (this->activeCount == 0) {
        return;
    }
    if (activeCount != this->activeCount) {
        SetActiveNum(activeCount);
        this->activeCount = activeCount;
    }
    kar::for_each(panels.data, panels.data + panels.size, kar::mem_fun(&DashBord::Update));
}

extern char* DashBord_JointNames[4];

/* the panels' reset (BG0000 slot 9, BG0000::Reset): DashBord::Reset for every panel, then the
 * per-player boost counts cleared (DashBordContainer::SetActiveNum without the activation) */
void DashBordContainer::Reset()
{
    kar::for_each(panels.data, panels.data + panels.size, kar::mem_fun(&DashBord::Reset));
    boosts[0] = 0;
    boosts[1] = 0;
    boosts[2] = 0;
    boosts[3] = 0;
}

/* a panel of kind `kind` with that kind's speed */
static DashBord* makeDashBord(char* name, HSD_JObj* joint, s32 kind, f32** speeds) { return new DashBord(name, joint, kind, speeds[kind]); }

/* the panels' joint names by kind (the number goes into the last two characters) and the buffer for one */
char* DashBord_JointNames[4] = { "DASHA01", "DASHB01", "DASHC01", "-------" };

inline HSD_JObj* findJ(FL_JObj* arc, s32 k, s32 v)
{
    char* buf = DashBord_JointNames[3];
    s32 len = strlen(DashBord_JointNames[k]);
    strcpy(buf, DashBord_JointNames[k]);
    if (v >= 10) buf[len - 2] += (s8)((v % 100) / 10);
    buf[len - 1] += (s8)(v % 10);
    return FL_JObj_FindJoint(arc, buf);
}

DashBordContainer::DashBordContainer(u8 flag, FL_JObj* arc, s32 n, s32 max, f32* a, f32* b, f32* c, u32 opts)
    : count(0), activeCount(0)
{
    s32 k1, k2, i;
    if (!flag) {
        FL_JObj_HideJoints(arc, "*DASH*");
        return;
    }
    f32* vals[3] = {a, b, c};
    { if (opts & 2) {
        k1 = 2;
        k2 = 2;
    } else {
        k1 = HSD_Randi(2) == 0 ? 1 : 0;
        k2 = 1;
    }
    FL_RandPickIndices(n, max, ids);
    FL_JObj_HideJoints(arc, "*DASH*");
    for (i = 0; i < n; i++) {
        HSD_JObj* j1 = findJ(arc, k1, ids[i]);
        HSD_JObj* j2 = findJ(arc, k2, ids[i]);
        if (j1 != NULL && j2 != NULL) {
            char* h = FL_JObj_FindDObjNameUnder(arc, j2, "*DASH*");
            if (h != NULL) {
                panels.push_back(makeDashBord(h, j1, k1, vals));
                if (!(opts & 2)) {
                    s32 t;
                    if (k1 == 3) {
                        if (HSD_Randi(2) != 0) t = 0;
                        else t = 1;
                    } else if (k1 == 0) {
                        t = 1;
                    } else {
                        t = 0;
                    }
                    k1 = t;
                }
                count++;
            }
        }
    } }
    activeCount = count;
}

static inline DashBord* panelAt(DashBordContainer* self, u32 i) { return self->panels.data[i]; }
void DashBordContainer::OnGroundHit(GroundQuery* b)
{
    s32 idx;
    DashBord* e;
    const char* name;
    KirbyHandle* k;
    u32 i;
    DashBordContainer* st;

    for (i = 0; i < panels.size; i++) {
        e = panelAt(this, i);
        if (e->active) {
            name = getName(b);
            if (strcmp(e->name, name) == 0) {
                k = b->kirby;
                if (k != NULL && k->GetGroundDist() < 1.0f) {
                    if (e->state != 1) {
                        e->state = 3;
                    }
                    if (k->IsPushing() && e->cooldown[k->GetPlayer()] == 0) {
                        if (e->kind != 1) {
                            k->SetDir(Vec(e->jobj->mtx[0][2], e->jobj->mtx[1][2], e->jobj->mtx[2][2]));
                        }
                        {
                            Vec s(k->GetDir());
                            PSVECScale(&s, &s, boostPerFrame(*e->boostSpeed));
                            Vec t(s);
                            k->SetDashBordVel(t);
                        }
                        e->cooldown[k->GetPlayer()] = 0x14;
                        idx = k->GetPlayer();
                        st = GetDashBordContainer();
                        if (st->boosts[idx] < 0xFFFFFFFF) {
                            st->boosts[idx]++;
                        }
                    }
                }
            }
        }
    }
}

void DashBordContainer::SetActiveNum(s32 n)
{
    u32 i;
    if (n > count) {
        n = count;
    } else if (n < 0) {
        n = 0;
    }
    Reset();
    for (i = 0; i < panels.size; i++) {
        panels.data[i]->active = 0;
    }
    for (i = 0; i < n; i++) {
        panels.data[i]->active = 1;
    }
}

