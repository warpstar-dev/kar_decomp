#include "types.h"
#include "game/a2d_vec3.h"
#include "game/kar_vec.h"
#include "msl/trig_inline.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/objcollect.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_game_lib.h"
#include "game/kar_cpp.h"
#include "game/a2d_kirby.h"
#include "game/fl_texture.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/a2d_base.h"
#include "game/a2d_raceinfo.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbaudio.h"
#include "game/fl_cobj.h"
#include "game/fl_cobj_inl.h"
#include "game/fl_scene.h"
#include "game/fl_jobj.h"
#include "game/heap.h"
#include "game/a2d_unit.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/a2d_sound.h"
#include "game/singleton.h"
#include "msl/MWRTTI.h"

inline FreeRunResult* AsFreeRunResult(PauseBase* pause) { return dynamic_cast<FreeRunResult*>(pause); }

u8 PauseBase::update()
{
    if (paused) {
        if (HSD_PadCopyStatus[(u8)player].repeat & 0x20004) {
            if (cursor < 2) {
                cursor = cursor + 1;
            } else {
                cursor = 0;
            }
            lbaudio_PlayCursorSFX();
        } else if (HSD_PadCopyStatus[(u8)player].repeat & 0x10008) {
            if (cursor > 0) {
                cursor = cursor - 1;
            } else {
                cursor = 2;
            }
            lbaudio_PlayCursorSFX();
        }
        if (HSD_PadCopyStatus[(u8)player].trigger & 0x160) {
            switch (cursor) {
            case 1: retry = 1; break;
            case 2: quit = 1; break;
            }
            cursor = 0;
            paused = 0;
            lbaudio_PlayKetteiSFX();
            lbaudio_ResumeAllSFX();
            lbaudio_ResumePrimaryBGM();
        } else if (HSD_PadCopyStatus[(u8)player].trigger & 0x1200) {
            paused = 0;
            cursor = 0;
            lbaudio_PlayKetteiSFX();
            lbaudio_ResumeAllSFX();
            lbaudio_ResumePrimaryBGM();
        }
    } else if (!pauseOff) {
        u32 i;
        for (i = 0; i < 4; i++) {
            if (cfg->setting.players[i].kind == 0) {
                if (HSD_PadCopyStatus[(u8)i].trigger & 0x1000) {
                    paused = 1;
                    player = i;
                    lbaudio_PlayPauseSFX();
                    lbaudio_PausePrimaryBGM();
                    lbaudio_PauseAllSFX();
                    break;
                }
            }
        }
    }
    return paused;
}

inline FL_JObjAnimSubTreeFind::~FL_JObjAnimSubTreeFind() {}

/* the hundredths a time display shows for the frames of the last second, 0..99 */
static u32 centiseconds(u32 frames) { return 99.0f * (f32)(frames % 60) / 59.0f; }

inline PauseBase::PauseBase(const RaceInfo* cfg) : cfg(cfg), player(0), cursor(0), pauseOff(1), paused(0), retry(0), quit(0) {}

static inline FL_JObj* newModel(SceneDesc* a, u32 k) { return new FL_JObj(FL_GetSceneModel(a, k)); }
/* the material frame of each player colour */
static const u8 colorFrame[8] = { 0, 1, 2, 7, 3, 5, 6, 4 };

NormalPause::NormalPause(ArcHdr* arg, const RaceInfo* cfg) : PauseBase(cfg), model()
{
    SceneDesc* arc;
    arc = FL_LoadScene(FL_ArchiveFindData(arg, "ScInfPause.tm"));
    model = kar::auto_ptr<FL_JObj>(newModel(arc, 0));
    FL_JObj_AddAnimByIndex(model.ptr, 0, 1);
    HSD_ForeachAnim(model.ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(model.ptr, 0), 0x28000000);
}

static inline void setTreeFrame(FL_JObjAnimSubTreeFind* r, u16* frame)
{
    f32 f;
    HSD_JObjAddAnimAll(r->jobj, r->ajoint, r->mjoint, r->sjoint);
    HSD_JObjReqAnimAll((HSD_JObj*)r->jobj, 0.0f);
    HSD_ForeachAnim(r->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(r->jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
    f = *frame;
    HSD_ForeachAnim(r->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, f);
}

u8 NormalPause::update()
{

    PauseBase::update();
    if (paused != 0) {
        FL_JObjAnimSubTreeFind a(model.get(), "cursor", 0L);
        setTreeFrame(&a, &cursor);
        FL_JObjAnimSubTreeFind b(model.get(), "plynum", 0L);
        setTreeFrame(&b, &player);
    }
    model->anim();
    return paused;
}

/* FL_JObj's vtable +0x0C (804F4E38 slot 1): FL_JObj::anim */
extern "C" void anim__7FL_JObjFv(struct FL_JObj* fl) {
    HSD_JObjAnimAll(fl->jobj);
}

/* FreeRunResult's load: with FL_LoadScene its result is copied through a second register (3 instructions more) */
static inline SceneDesc* loadSceneDesc(ArcHdr* arg, char* name)
{
    SceneDesc* t = (SceneDesc*)FL_LoadSceneData(0x14, FL_ArchiveFindData(arg, name));
    if (t != 0) {
        if (SkipAddress_56) {
            FL_PrintSceneInfo(t);
        }
        return t;
    }
    return t;
}

FreeRunResult::FreeRunResult(ArcHdr* arg, const RaceInfo* cfg) : PauseBase(cfg), model(), time(-1)
{
    SceneDesc* arc;
    u32 i;
    static char* digits[6] = { "num0", "num1", "num2", "num3", "num4", "num5" };
    arc = loadSceneDesc(arg, "ScInfResultFreeM2d.tm");
    model = kar::auto_ptr<FL_JObj>(newModel(arc, 0));
    FL_JObj_AddAnimByIndex(model.ptr, 0, 1);
    HSD_ForeachAnim(model.ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
    for (i = 0; i < 6; i++) {
        HSD_ForeachAnim(FL_JObj_FindJoint(model.ptr, digits[i]), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 9.0);
    }
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(model.ptr, 0), 0x28000000);
}

u8 FreeRunResult::update() {
    PauseBase::update();
    if (paused != 0) {
        f32 f;
        FL_JObjAnimSubTreeFind a(model.get(), "cursor", 0L);
        HSD_JObjAddAnimAll(a.jobj, a.ajoint, a.mjoint, a.sjoint);
        HSD_JObjReqAnimAll((HSD_JObj*)a.jobj, 0.0f);
        HSD_ForeachAnim(a.jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
        HSD_ForeachAnim(a.jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
        f = cursor;
        HSD_ForeachAnim(a.jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, f);
    } else {
        f32 f;
        FL_JObjAnimSubTreeFind a(model.get(), "plynum", 0L);
        HSD_JObjAddAnimAll(a.jobj, a.ajoint, a.mjoint, a.sjoint);
        HSD_JObjReqAnimAll((HSD_JObj*)a.jobj, 0.0f);
        HSD_ForeachAnim(a.jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
        HSD_ForeachAnim(a.jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
        f = player;
        HSD_ForeachAnim(a.jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, f);
    }
    model->anim();
    return paused;
}

ReadyGoInfo::ReadyGoInfo(ArcHdr* arg) : model(), active(0), frame(0)
{
    SceneDesc* arc;
    arc = FL_LoadScene(FL_ArchiveFindData(arg, "ScInfGo2D.tm"));
    model = kar::auto_ptr<FL_JObj>(newModel(arc, 0));
    FL_JObj_AddAnimByIndex(model.ptr, 0, 1);
    HSD_ForeachAnim(model.ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(model.ptr, 0), 0x28000000);
}

const f32 var_finishSlideX[4] = { -23.0f, -9.5f, 4.0f, 17.5f };
static inline void jobjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub((HSD_JObj*)jobj);
    }
}
static inline f32* passPointer(f32* p) { f32* r = p; return r; }
PlayerPanel::PlayerPanel(void* data, const RaceInfo* info) : info(info)
{
    SceneDesc* arcA;
    SceneDesc* arcB;
    f32* xs;
    u32 i;
    void* j;
    ArcHdr* arc;
    arc = (ArcHdr*)data;
    arcA = FL_LoadScene(FL_ArchiveFindData(arc, "ScInfGpanel2D.tm"));
    arcB = FL_LoadScene(FL_ArchiveFindData(arc, "ScInfCenter2D.tm"));
    xs = passPointer((f32*)var_finishSlideX);
    for (i = 0; i < 4; i++) {
        winModel[i] = kar::auto_ptr<FL_JObj>(newModel(arcB, 1));
        HSD_ForeachAnim(winModel[i]->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)i);
        FL_JObj_AddAnimByIndex(winModel[i].get(), 0, 1);
        HSD_ForeachAnim(winModel[i]->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
        plynm_jobj[i] = FL_JObj_FindJoint(winModel[i].get(), "plynm");
        FL_JObj_FindJoint(winModel[i].get(), "obj48");
        j = FL_JObj_FindJoint(winModel[i].get(), "plynm");
        if (info->setting.players[i].kind == 0) {
            HSD_ForeachAnim(j, 6, 0x400, HSD_AObjSetCurrentFrame, 1, 1.0f + (f32)i);
            HSD_ForeachAnim(j, 6, 0x80, HSD_AObjSetCurrentFrame, 1, (f32)(s8)colorFrame[info->setting.players[i].color]);
        } else {
            HSD_ForeachAnim(j, 6, 0x400, HSD_AObjSetCurrentFrame, 1, 5.0);
            HSD_ForeachAnim(j, 6, 0x80, HSD_AObjSetCurrentFrame, 1, 8.0);
        }
        loseModel[i] = kar::auto_ptr<FL_JObj>(newModel(arcB, 0));
        FL_JObj_AddAnimByIndex(loseModel[i].get(), 0, 1);
        HSD_ForeachAnim(loseModel[i]->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
        HSD_ForeachAnim(FL_JObj_FindJoint(loseModel[i].get(), 0), 6, 0xFFFF, HSD_AObjClearFlags, 3, 0x20000000);
        HSD_JObjSetTranslate(FL_JObj_FindJoint(loseModel[i].get(), 0), &Vec(xs[i], -18.0f, 0.0f));
        finish_timer[i] = 0;
        FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(winModel[i].get(), 0), 0x28000000);
        FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(loseModel[i].get(), 0), 0x28000000);
    }
    for (i = 0; i < 4; i++) {
        if (info->setting.players[i].kind < 2) {
            finalLapModel[i] = kar::auto_ptr<FL_JObj>(newModel(arcA, 5));
            HSD_JObjSetTranslate(FL_JObj_FindJoint(finalLapModel[i].get(), 0), &Vec(xs[i], -18.0f, 0.0f));
            final_lap_timer[i] = 0;
            FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(finalLapModel[i].get(), 0), 0x28000000);
        }
    }
    model = kar::auto_ptr<FL_JObj>(newModel(arcA, 2));
    FL_JObj_AddAnimByIndex(model.get(), 0, 1);
    HSD_ForeachAnim(model->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(model.get(), 0), 0x28000000);
    for (i = 0; i < 4; i++) {
        if (info->setting.players[i].kind < 2) {
            f32 f;
            char* ja[4] = { "ply1", "ply2", "ply3", "ply4" };
            char* jb[4] = { "rankp1", "rankp2", "rankp3", "rankp4" };
            char* jc[4] = { "lap1p1", "lap1p2", "lap1p3", "lap1p4" };
            char* jd[4] = { "lap2p1", "lap2p2", "lap2p3", "lap2p4" };
            char* je[4] = { "abasep1", "abasep2", "abasep3", "abasep4" };
            char* jf[4] = { "basep1", "basep2", "basep3", "basep4" };
            ply_jobj[i] = FL_JObj_FindJoint(model.get(), ja[i]);
            rank_jobj[i] = FL_JObj_FindJoint(model.get(), jb[i]);
            if (info->setting.mode == 2) {
                HSD_JObjSetFlagsAll(rank_jobj[i], 0x10);
            }
            lap_jobj[i][0] = FL_JObj_FindJoint(model.get(), jc[i]);
            lap_jobj[i][1] = FL_JObj_FindJoint(model.get(), jd[i]);
            base_jobj[i] = FL_JObj_FindJoint(model.get(), jf[i]);
            FL_JObjAnimSubTreeFind r(model.get(), je[i], 0L);
            HSD_JObjAddAnimAll(r.jobj, r.ajoint, r.mjoint, r.sjoint);
            HSD_JObjReqAnimAll((HSD_JObj*)r.jobj, 0.0f);
            HSD_ForeachAnim(r.jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
            HSD_ForeachAnim(r.jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
            f = (s8)colorFrame[info->setting.players[i].color];
            HSD_ForeachAnim(r.jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, f);
        }
        char* jg[4] = { "ply1", "ply2", "ply3", "ply4" };
        HSD_JObjSetFlagsAll(FL_JObj_FindJoint(model.get(), jg[i]), 0x10);
        resultRank[i] = -1;
        rank[i] = -1;
        rank_anim[i] = 0;
        lap[i] = 0;
        charge[i] = 0.0f;
    }
    if (info->setting.mode != 2) {
        u32 n = info->setting.lapNum;
        if (n < 10) {
            HSD_JObjSetFlagsAll(FL_JObj_FindJoint(model.get(), "lapallnm1"), 0x10);
            HSD_JObjSetFlagsAll(FL_JObj_FindJoint(model.get(), "lapallnm2"), 0x10);
            HSD_ForeachAnim(FL_JObj_FindJoint(model.get(), "lapallnm3"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)n);
        } else {
            u32 k;
            HSD_JObjSetFlagsAll(FL_JObj_FindJoint(model.get(), "lapallnm3"), 0x10);
            for (k = 0; k < 2; k++) {
                char* nm[2] = { "lapallnm1", "lapallnm2" };
                HSD_ForeachAnim(FL_JObj_FindJoint(model.get(), nm[k]), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(n % 10));
                n /= 10;
            }
        }
    } else {
        HSD_JObjSetFlagsAll(FL_JObj_FindJoint(model.get(), "lapall"), 0x10);
    }
}

static inline const u32& minU32(const u32& a, const u32& b)
{
    if (b < a) {
        return b;
    }
    return a;
}

extern "C" void PlayerPanel_Update(PlayerPanel* self, u8 flag) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (self->info->setting.players[i].kind < 2 && self->finish_timer[i] != 0) {
            if (self->finish_timer[i] >= 60 && self->finish_timer[i] <= 70) {
                f32 x = ((f32)self->finish_timer[i] - 60.0f) * var_finishSlideX[i] / 10.0f;
                HSD_JObjSetTranslateX(FL_JObj_FindJoint(self->winModel[i].get(), "finish"), x);
            }
            if (self->finish_timer[i] <= 80) {
                self->winModel[i]->anim();
            }
            self->loseModel[i]->anim();
            self->finish_timer[i]++;
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->info->setting.players[i].kind < 2) {
            if (self->rank_anim[i] != 0) {
                self->rank_anim[i]--;
            }
            if (self->final_lap_timer[i] > 1) {
                self->final_lap_timer[i]--;
            }
            if (self->final_lap_timer[i] == 0 || !((self->final_lap_timer[i] / 30) & 1)) {
                if (flag) {
                    HSD_JObjClearFlagsAll(self->ply_jobj[i], 0x10);
                }
                HSD_JObjSetFlagsAll(FL_JObj_FindJoint(self->finalLapModel[i].get(), 0), 0x10);
                if (self->info->setting.mode != 2) {
                    HSD_ForeachAnim(self->rank_jobj[i], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(self->rank[i] * 10 + 9 - self->rank_anim[i]));
                }
                if (1.0f == self->charge[i]) {
                    HSD_ForeachAnim(self->base_jobj[i], 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
                } else {
                    HSD_ForeachAnim(self->base_jobj[i], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
                    HSD_ForeachAnim(self->base_jobj[i], 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
                }
            } else {
                HSD_JObjSetFlagsAll(self->ply_jobj[i], 0x10);
                HSD_JObjClearFlagsAll(FL_JObj_FindJoint(self->finalLapModel[i].get(), 0), 0x10);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->info->setting.players[i].kind < 2) {
            u32 n;
            u32 v;
            if (self->info->setting.mode != 2) {
                u32 lim = self->info->setting.lapNum - 1;
                n = minU32(self->lap[i], lim);
            } else {
                n = self->lap[i];
            }
            v = (n + 1) % 100;
            HSD_ForeachAnim(self->lap_jobj[i][0], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(v % 10));
            if (v / 10 != 0) {
                HSD_ForeachAnim(self->lap_jobj[i][1], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(v / 10 % 10));
            } else {
                HSD_ForeachAnim(self->lap_jobj[i][1], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
            }
        }
    }
    self->model->anim();
    if (self->info->setting.mode == 2 || self->info->setting.mode == 1) {
        for (i = 0; i < 4; i++) {
            if (self->info->setting.players[i].kind < 2) {
                HSD_JObjSetFlagsAll(self->rank_jobj[i], 0x10);
                break;
            }
        }
        for (i++; i < 4; i++) {
            if (self->info->setting.players[i].kind < 2) {
                HSD_JObjSetFlagsAll(self->ply_jobj[i], 0x10);
            }
        }
    }
}

/* a player's new rank; a change restarts the rank digit's 10-frame roll (PlayerPanel_Update) */
void PlayerPanel_SetRank(struct PlayerPanel* self, s32 i, u32 rank)
{
    if (self->rank[i] != rank) {
        self->rank[i] = rank;
        self->rank_anim[i] = 10;
    }
}

/* starts player i's finish display */
void PlayerPanel_StartFinish(struct PlayerPanel* self, s32 i)
{
    if (self->finish_timer[i] == 0) {
        HSD_ForeachAnim(self->winModel[i].ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
        HSD_ForeachAnim(self->plynm_jobj[i], 6, 0x400, HSD_AObjSetRate, 1, 0.0);
        HSD_ForeachAnim(self->plynm_jobj[i], 6, 0x80, HSD_AObjSetRate, 1, 0.0);
        self->finish_timer[i] = 1;
    }
}

/* GameModeCameraMove's ctor passes &logo.panel */
void PlayerPanel_HidePlayers(struct PlayerPanel* self, s32 flag)
{
    u32 i;
    for (i = 0; i < 4; i++) {
        char* ids[4] = { "ply1", "ply2", "ply3", "ply4" };
        if (self->info->setting.players[i].kind < 2 && !(u8)flag) {
            HSD_JObjClearFlagsAll(FL_JObj_FindJoint(self->model.ptr, ids[i]), 0x10);
        } else {
            HSD_JObjSetFlagsAll(FL_JObj_FindJoint(self->model.ptr, ids[i]), 0x10);
        }
    }
}

/* one cursor model per active player entry */
PlayerCursor::PlayerCursor(ArcHdr* arc, const RaceInfo* info) : info(info)
{
    SceneDesc* t;
    u32 i;
    f32 f1;
    f32 f2;

    t = FL_LoadScene(FL_ArchiveFindData(arc, "ScInfGpanel2D.tm"));
    for (i = 0; i < 4; i++) {
        if (info->setting.players[i].kind < 2) {
            visible[i] = 0;
            model[i] = kar::auto_ptr<FL_JObj>(newModel(t, 3));
            pos_x[i] = 0x140;
            pos_y[i] = 0xF0;
            angle[i].v = UnitDeg(0.0f).v;
            FL_JObj_AddAnimByIndex(model[i].get(), 0, 1);
            HSD_ForeachAnim(model[i]->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
            if (info->setting.players[i].kind == 0) {
                f1 = i + 1;
                f2 = (s8)colorFrame[info->setting.players[i].color];
            } else {
                f1 = 0.0f;
                f2 = 8.0f;
            }
            HSD_ForeachAnim(FL_JObj_FindJoint(model[i].get(), 0), 6, 0x400, HSD_AObjSetCurrentFrame, 1, f1);
            HSD_ForeachAnim(FL_JObj_FindJoint(model[i].get(), 0), 6, 0x80, HSD_AObjSetCurrentFrame, 1, f2);
            model[i]->anim();
            if (info->setting.mode == 1 || info->setting.mode == 2) {
                break;
            }
        }
    }
}

extern "C" void PlayerCursor_Update(PlayerCursor* self)
{
    u32 i;
    for (i = 0; i < 4; i++) {
        if (self->info->setting.players[i].kind < 2) {
            f32 qx;
            f32 qy;
            f32 t = self->angle[i].v;
            f32 a;
            f32 ang;
            f32 c;
            f32 s;
            f32 x;
            f32 y;
            ang = -(t / unitScalar());
            c = 5.0f * -PlayerCursor_sin(ang);
            s = 5.0f * PlayerCursor_cos(ang) - 3.0f;
            x = c + ((f32)self->pos_x[i] - 320.0f) / 10.0f;
            qx = ((f32)self->pos_x[i] - 320.0f) / 10.0f;
            x = qx + c;
            HSD_JObjSetTranslateX(FL_JObj_FindJoint(self->model[i].get(), 0), x);
            qy = -((f32)self->pos_y[i] - 240.0f) / 10.0f;
            x = qy + s;
            y = s + -((f32)self->pos_y[i] - 240.0f) / 10.0f;
            HSD_JObjSetTranslateY(FL_JObj_FindJoint(self->model[i].get(), 0), x);
            HSD_JObjSetTranslateZ(FL_JObj_FindJoint(self->model[i].get(), 0), 0.0f);
            HSD_JObjSetRotationZ(FL_JObj_FindJoint(self->model[i].get(), 0)->child, ang);
            self->model[i]->anim();
            if (self->info->setting.mode == 1 || self->info->setting.mode == 2) {
                break;
            }
        }
    }
}

f32 PlayerCursor_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 PlayerCursor_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

TimeCountInfo::TimeCountInfo(ArcHdr* arg) : model()
{
    SceneDesc* arc;
    arc = FL_LoadScene(FL_ArchiveFindData(arg, "ScInfGpanel2D.tm"));
    model = kar::auto_ptr<FL_JObj>(newModel(arc, 1));
    digits[0] = FL_JObj_FindJoint(model.ptr, "num0");
    digits[1] = FL_JObj_FindJoint(model.ptr, "num1");
    digits[2] = FL_JObj_FindJoint(model.ptr, "num2");
    digits[3] = FL_JObj_FindJoint(model.ptr, "num3");
    digits[4] = FL_JObj_FindJoint(model.ptr, "num4");
    digits[5] = FL_JObj_FindJoint(model.ptr, "num5");
    FL_JObj_AddAnimByIndex(model.ptr, 0, 1);
    HSD_ForeachAnim(model.ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(model.ptr, 0), 0x28000000);
}

ReplayInfo::ReplayInfo(ArcHdr* arg) : model()
{
    SceneDesc* arc;
    arc = FL_LoadScene(FL_ArchiveFindData(arg, "ScInfReplay.tm"));
    model = kar::auto_ptr<FL_JObj>(newModel(arc, 0));
    FL_JObj_AddAnimByIndex(model.ptr, 0, 1);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(model.ptr, 0), 0x28000000);
}

TimeAttackResult::TimeAttackResult(ArcHdr* arg) : time(-1), frames(0), newRecord(0)
{
    SceneDesc* arc;
    arc = FL_LoadScene(FL_ArchiveFindData(arg, "ScInfResultTimeM2d.tm"));
    timeModel = kar::auto_ptr<FL_JObj>(newModel(arc, 0));
    FL_JObj_AddAnimByIndex(timeModel.ptr, 0, 1);
    HSD_ForeachAnim(timeModel.ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    HSD_ForeachAnim(FL_JObj_FindJoint(timeModel.ptr, 0), 6, 0xFFFF, HSD_AObjClearFlags, 3, 0x20000000);
    timeModel.ptr->anim();
    HSD_ForeachAnim(timeModel.ptr->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(timeModel.ptr, 0), 0x28000000);
    newRecordModel = kar::auto_ptr<FL_JObj>(newModel(arc, 1));
    FL_JObj_AddAnimByIndex(newRecordModel.ptr, 0, 1);
    HSD_ForeachAnim(newRecordModel.ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    HSD_ForeachAnim(FL_JObj_FindJoint(newRecordModel.ptr, 0), 6, 0xFFFF, HSD_AObjClearFlags, 3, 0x20000000);
    newRecordModel.ptr->anim();
    HSD_ForeachAnim(newRecordModel.ptr->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(newRecordModel.ptr, 0), 0x28000000);
}

/* the time attack result (GameModeCountDown::GameModeCountDown passes &logo.timeAttack) */
extern "C" void TimeAttackResult_SetTime(TimeAttackResult* self, u32 time) {
    u32 min;
    u32 sec;
    u32 frac;

    u32 v;
    self->time = time;
    v = time;
    if (v > 359999) {
        v = 359999;
    }
    min = v / 3600 % 100;
    sec = v / 60 % 60;
    frac = centiseconds(v);
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num5"), 6, 0x400, HSD_AObjSetCurrentFrame, 1, (f32)(min / 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num5"), 6, 0x400, HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num4"), 6, 0x400, HSD_AObjSetCurrentFrame, 1, (f32)(min % 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num4"), 6, 0x400, HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num3"), 6, 0x400, HSD_AObjSetCurrentFrame, 1, (f32)(sec / 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num3"), 6, 0x400, HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num2"), 6, 0x400, HSD_AObjSetCurrentFrame, 1, (f32)(sec % 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num2"), 6, 0x400, HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num1"), 6, 0x400, HSD_AObjSetCurrentFrame, 1, (f32)(frac / 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num1"), 6, 0x400, HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num0"), 6, 0x400, HSD_AObjSetCurrentFrame, 1, (f32)(frac % 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(self->timeModel.ptr, "num0"), 6, 0x400, HSD_AObjSetRate, 1, 0.0);
    self->timeModel.ptr->anim();
}

static inline void* findScene(ArcHdr* arc, char* name) { return FL_ArchiveFindData(arc, name); }
static inline void* readScene(ArcHdr* arc, char* name) { return FL_LoadSceneData(0x14, findScene(arc, name)); }
/* LapTime's load: with FL_LoadScene the address of its Vec3 v takes another saved register (9 instructions) */
static inline SceneDesc* loadScene(ArcHdr* arc, char* name, SceneDesc*& scene)
{
    SceneDesc* t = (SceneDesc*)readScene(arc, name);
    if (t) {
        scene = t;
        if (SkipAddress_56) FL_PrintSceneInfo(scene);
        t = scene;
    }
    return t;
}
LapTime::LapTime(ArcHdr* arg) : lap(0), time(0), best_time(-1)
{
    SceneDesc* o;
    SceneDesc* arc;
    Vec3* pv;
    Vec3 v;
    u32 i;

    arc = loadScene(arg, "ScInfGpanel2D.tm", o);
    pv = &v;
    for (i = 0; i < 5; i++) {
        lapModel[i] = kar::auto_ptr<FL_JObj>(newModel(arc, 4));
        pv->x = 13.0f;
        pv->y = 19.2f - 2.1f * (f32)i;
        pv->z = 0.0f;
        HSD_JObjSetTranslate(FL_JObj_FindJoint(lapModel[i].ptr, 0), pv);
        FL_JObj_AddAnimByIndex(lapModel[i].ptr, 0, 1);
        HSD_ForeachAnim(lapModel[i].ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
        HSD_ForeachAnim(lapModel[i].ptr->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 10.0);
        HSD_ForeachAnim(FL_JObj_FindJoint(lapModel[i].ptr, 0), 6, 0x80, HSD_AObjSetRate, 1, 0.0);
        HSD_ForeachAnim(FL_JObj_FindJoint(lapModel[i].ptr, 0), 6, 0x80, HSD_AObjClearFlags, 3, 0x20000000);
        FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(lapModel[i].ptr, 0), 0x28000000);
    }
    {
        Vec3 v;
        bestLapModel = kar::auto_ptr<FL_JObj>(newModel(arc, 4));
        pv = &v;
        pv->x = -28.2f;
        pv->y = 19.2f;
        pv->z = 0.0f;
        HSD_JObjSetTranslate(FL_JObj_FindJoint(bestLapModel.ptr, 0), pv);
        FL_JObj_AddAnimByIndex(bestLapModel.ptr, 0, 1);
        HSD_ForeachAnim(bestLapModel.ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
        HSD_ForeachAnim(bestLapModel.ptr->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 10.0);
        HSD_ForeachAnim(FL_JObj_FindJoint(bestLapModel.ptr, 0), 6, 0x80, HSD_AObjSetRate, 1, 0.0);
        HSD_ForeachAnim(FL_JObj_FindJoint(bestLapModel.ptr, 0), 6, 0x80, HSD_AObjClearFlags, 3, 0x20000000);
        FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(bestLapModel.ptr, 0), 0x28000000);
    }
}

extern "C" void LapTime_SetRow(struct LapTime*, struct FL_JObj*, u32, u32, s32);

static inline struct FL_JObj* lapRow(struct LapTime* s, u32 i)
{
    kar::auto_ptr<FL_JObj>& row = s->lapModel[i % 5];
    return row.get();
}

/* the lap display (Update__12GameModeRaceFv passes &logo.lapTime) */
void LapTime_FinishLap(struct LapTime* s)
{
    u32 i;

    s->lap++;
    if (s->time <= s->best_time) {
        s->best_time = s->time;
        LapTime_SetRow(s, s->bestLapModel.ptr, s->lap, s->time, 1);
        LapTime_SetRow(s, lapRow(s, s->lap - 1), s->lap, s->time, 1);
        for (i = 0; i < 4; i++) {
            HSD_ForeachAnim(FL_JObj_FindJoint(lapRow(s, s->lap + i), 0), 6, 0x80, HSD_AObjSetRate, 1, 0.0);
            HSD_ForeachAnim(FL_JObj_FindJoint(lapRow(s, s->lap + i), 0), 6, 0x80, HSD_AObjSetCurrentFrame, 1, 0.0);
            HSD_ForeachAnim(FL_JObj_FindJoint(lapRow(s, s->lap + i), 0), 6, 0x80, HSD_AObjReqAnim, 1, 0.0);
        }
    } else {
        LapTime_SetRow(s, lapRow(s, s->lap - 1), s->lap, s->time, 0);
    }
    s->time = 0;
}

extern "C" void LapTime_SetRow(struct LapTime* s, FL_JObj* obj, u32 n, u32 t, s32 flag) {
    u32 i;
    u32 v;
    u32 min;
    u32 sec;
    u32 frac;

    n %= 100;
    for (i = 0; i < 2; i++) {
        char* names[2] = { "cnt0", "cnt1" };
        HSD_ForeachAnim(FL_JObj_FindJoint(obj, names[i]), 6, 0x400, HSD_AObjSetCurrentFrame, 1, (f32)(n % 10));
        n /= 10;
    }
    v = t;
    if (v > 359999) {
        v = 359999;
    }
    min = v / 3600 % 100;
    sec = v / 60 % 60;
    frac = centiseconds(v);
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, "num5"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(min / 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, "num4"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(min % 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, "num3"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(sec / 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, "num2"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(sec % 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, "num1"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(frac / 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, "num0"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(frac % 10));
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, 0), 6, 0x80, HSD_AObjSetCurrentFrame, 1, 0.0);
    if ((u8)flag) {
        HSD_ForeachAnim(FL_JObj_FindJoint(obj, 0), 6, 0x80, HSD_AObjSetRate, 1, 1.0);
    } else {
        HSD_ForeachAnim(FL_JObj_FindJoint(obj, 0), 6, 0x80, HSD_AObjSetRate, 1, 0.0);
    }
    HSD_ForeachAnim(FL_JObj_FindJoint(obj, 0), 6, 0x80, HSD_AObjReqAnim, 1, 0.0);
    obj->anim();
}

static inline FL_JObj* newResultJObj(SceneDesc* a, u32* tab, s32 idx)
{
    FL_JObj* r = (FL_JObj*)operator new(0xC);
    if (r != 0) {
        r = (FL_JObj*)__ct__7FL_JObjFPv(r, FL_GetSceneModel(a, tab[idx]));
    }
    return r;
}

LoadingInfo::LoadingInfo(ArcHdr* arg, s32 idx) : frame(0)
{
    SceneDesc* arc;

    u32 tab[7] = { 5, 1, 2, 6, 3, 0, 4 };
    arc = FL_LoadScene(FL_ArchiveFindData(arg, "ScMenLoadingM2d.tm"));
    models[0] = kar::auto_ptr<FL_JObj>(newModel(arc, 7));
    models[1] = kar::auto_ptr<FL_JObj>(newResultJObj(arc, tab, idx));
    FL_JObj_AddAnimByIndex(models[0].ptr, 2, 1);
    HSD_ForeachAnim(models[0].ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    FL_JObj_AddAnimByIndex(models[1].ptr, 2, 1);
    HSD_ForeachAnim(models[1].ptr->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    models[0].ptr->anim();
    models[1].ptr->anim();
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(models[0].ptr, 0), 0x28000000);
    FL_JObj_SetAllMObjFlags(FL_JObj_FindJoint(models[1].ptr, 0), 0x28000000);
}

static inline SceneCameraDesc* getCamera(SceneDesc* a)
{
    if (a->cameras == 0) {
        return 0;
    }
    return a->cameras;
}

GameLogo::GameLogo(ArcHdr* arg, const RaceInfo* cfg)
    : info(cfg), drawTimeCount(0), timeRunning(1), drawPanel(0), drawCursor(1), drawReplay(0), drawLapTime(0),
      drawTimeAttack(0), drawLoading(0), time(1), camera(0), pause(0),
      readyGo(arg), panel(arg, cfg), cursor(arg, cfg), timeCount(arg),
      replay(arg), timeAttack(arg), lapTime(arg), loading(arg, cfg->setting.course)
{
    {
        SceneDesc* a2 = FL_LoadScene(FL_ArchiveFindData(arg, "ScInfGpanel2D.tm"));
        camera = kar::auto_ptr<FL_CObj>(new FL_CObj(getCamera(a2)));
    }
    if (cfg->setting.mode == 2) {
        pause = kar::auto_ptr<PauseBase>(new FreeRunResult(arg, cfg));
    } else {
        pause = kar::auto_ptr<PauseBase>(new NormalPause(arg, cfg));
    }
}

static inline PauseBase* pauseScreen(GameLogo* self) { return self->pause.get(); }

static inline void __ir1_o1(u32 v, u32* pc) { *pc = v; }
static inline void showDigits(FreeRunResult* scn, u32 t)
{
    u32 min;
    u32 frac;
    u32 sec;
                if (t > 359999) {
                    t = 359999;
                }
                min = t / 3600 % 100;
                __ir1_o1(t / 60 % 60, &sec);
                frac = centiseconds(t);
                HSD_ForeachAnim(FL_JObj_FindJoint(scn->model.get(), "num5"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(min / 10));
                HSD_ForeachAnim(FL_JObj_FindJoint(scn->model.get(), "num4"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(min % 10));
                HSD_ForeachAnim(FL_JObj_FindJoint(scn->model.get(), "num3"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(sec / 10));
                HSD_ForeachAnim(FL_JObj_FindJoint(scn->model.get(), "num2"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(sec % 10));
                HSD_ForeachAnim(FL_JObj_FindJoint(scn->model.get(), "num1"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(frac / 10));
                HSD_ForeachAnim(FL_JObj_FindJoint(scn->model.get(), "num0"), 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(frac % 10));
                scn->model->anim();
}
static inline void showTime(GameLogo* self)
{
    s32 t;
            t = self->lapTime.best_time;
            if (t != (u32)-1) {
                FreeRunResult* scn = AsFreeRunResult(self->pause.get());
                scn->time = t;
                showDigits(scn, t);
            }
}
static inline void layoutRows(GameLogo* self, Vec3* pp)
{
    u32 i;
        for (i = 0; i < 5; i++) {
        u32 idx;
        if (self->lapTime.lap > 5) {
            idx = (self->lapTime.lap + i) % 5;
        } else {
            idx = i;
        }
        pp->x = 13.0f;
        pp->y = 19.2f - 2.1f * (f32)i;
        pp->z = 0.0f;
        HSD_JObjSetTranslate(FL_JObj_FindJoint(self->lapTime.lapModel[idx].ptr, 0), pp);
        self->lapTime.lapModel[idx].ptr->anim();
    }
}
extern "C" void GameLogo_Update(GameLogo* self)
{
    Vec3* pp;
    u32 sec;
    u32 t;
    u32 min;
    u32 frac;
    Vec3 p;

    if (self->drawLapTime != 0) {
        pp = &p;
        layoutRows(self, pp);
        self->lapTime.bestLapModel.ptr->anim();
        self->lapTime.time++;
        if (self->info->setting.mode == 2) {
            showTime(self);
        }
    }
    if (self->drawReplay == 0) {
        self->pause->update();
    }
    if (pauseScreen(self)->paused == 0 && self->readyGo.active != 0 && self->readyGo.frame < 130) {
        self->readyGo.model->anim();
        self->readyGo.frame++;
    }
    if ((self->info->setting.mode != 0 || pauseScreen(self)->paused == 0) && self->drawTimeCount != 0 && self->timeRunning != 0) {
        self->time++;
    }
    t = self->time;
    if (t > 359999) {
        t = 359999;
    }
    min = t / 3600 % 100;
    sec = t / 60 % 60;
    frac = centiseconds(t);
    HSD_ForeachAnim(self->timeCount.digits[5], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(min / 10));
    HSD_ForeachAnim(self->timeCount.digits[4], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(min % 10));
    HSD_ForeachAnim(self->timeCount.digits[3], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(sec / 10));
    HSD_ForeachAnim(self->timeCount.digits[2], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(sec % 10));
    HSD_ForeachAnim(self->timeCount.digits[1], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(frac / 10));
    HSD_ForeachAnim(self->timeCount.digits[0], 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(frac % 10));
    self->timeCount.model->anim();
    PlayerPanel_Update(&self->panel, self->readyGo.frame >= 70);
    PlayerCursor_Update(&self->cursor);
    if (self->drawLoading != 0 && self->loading.frame < 60) {
        self->loading.frame++;
        self->loading.models[0].ptr->anim();
        self->loading.models[1].ptr->anim();
    }
    if (self->drawTimeAttack != 0) {
        if (self->timeAttack.frames++ > 60) {
            self->timeAttack.timeModel.ptr->anim();
            if (self->timeAttack.newRecord != 0) {
                self->timeAttack.newRecordModel.ptr->anim();
            }
        }
    } else if (self->drawReplay != 0) {
        self->replay.model->anim();
    }
}

/* the race HUD's player cursors: each taking player's cursor model is drawn (only the first in modes 1 / 2) */
inline void drawCursorModels(GameLogo* self) {
            for (u32 i = 0; i < 4; i++) {
                if (self->cursor.info->setting.players[i].kind < 2) {
                    if (self->cursor.visible[i]) {
                        self->cursor.model[i].get()->disp();
                    }
                    if (self->cursor.info->setting.mode == 1 || self->cursor.info->setting.mode == 2) {
                        break;
                    }
                }
            }
        }
extern "C" void GameLogo_DrawCursors(GameLogo* self)
{
    u32 i;
    if (self->camera->setCurrent()) {
        if (self->pause->paused == 0 && self->drawCursor != 0 && self->drawReplay == 0) {
            drawCursorModels(self);
}
        self->camera->endCurrent();
    }
}

/* the player panel: each finished player's frame model (winModel / loseModel by rank) and, while final_lap_timer, its finalLapModel */
inline void drawPanels(GameLogo* s) { for (u32 i = 0; i < 4; i++) { if (s->panel.info->setting.players[i].kind < 2) { if (s->panel.finish_timer[i] != 0) { if (s->panel.rank[i] == 0) s->panel.winModel[i].get()->disp(); else s->panel.loseModel[i].get()->disp(); } if (s->panel.final_lap_timer[i] != 0) s->panel.finalLapModel[i].get()->disp(); } } }
inline void drawLapModels(GameLogo* s) { for (u32 i = 0; i < 5; i++) s->lapTime.lapModel[i].get()->disp(); }
extern "C" void GameLogo_Draw(GameLogo *self)
{
    u32 i;
    s32 j;
    GameLogo *q;
    if (self->camera->setCurrent() != 0) {
        if (self->info->setting.mode != 0 || self->pause->paused == 0) {
            if (self->drawTimeCount != 0) {
                self->timeCount.model.get()->disp();
            }
        }
        if (self->pause->paused == 0) {
            if (self->drawReplay == 0) {
                if (self->drawPanel != 0) {
                    self->panel.model.get()->disp();
                    
                    drawPanels(self);
}
                if (self->readyGo.active != 0 && self->readyGo.frame < 0x5A) {
                    self->readyGo.model.get()->disp();
                }
            }
            if (self->drawLapTime != 0) {
                drawLapModels(self);
                self->lapTime.bestLapModel.get()->disp();
            }
            if (self->drawTimeAttack != 0) {
                self->timeAttack.timeModel.get()->disp();
                if (self->timeAttack.newRecord != 0) {
                    self->timeAttack.newRecordModel.get()->disp();
                }
            } else if (self->drawReplay != 0) {
                self->replay.model.get()->disp();
            }
            if (self->drawLoading != 0 && self->loading.frame < 0x3C) {
                self->loading.models[0].get()->disp();
                self->loading.models[1].get()->disp();
            }
        } else {
            self->pause->draw();
        }
        self->camera->endCurrent();
    }
}
