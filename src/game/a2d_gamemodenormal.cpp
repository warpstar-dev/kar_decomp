#include "types.h"
#include "dolphin/os.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "msl/string.h"
#include "msl/MWRTTI.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "game/gmmain.h"
#include "game/sfxid.h"
#include "game/lbaudio.h"
#include "game/heap.h"
#include "game/kar_vec.h"
#include "game/colldobjdesc.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_kirbydisp.h"
#include "game/a2d_base.h"
#include "game/a2d_stardust.h"
#include "game/a2d_gameeffect.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_ghostplayer.h"
#include "game/a2d_courseperform.h"
#include "game/a2d_route.h"
#include "game/a2d_sound.h"
#include "game/a2d_rumble.h"
extern "C" {
#include "sysdolphin/baselib/initialize.h"
}

/* the records of the classes these inlines cast to follow each other here in this order */
inline CommicSign* FirstCommicSign() { return dynamic_cast<CommicSign*>(ObjCollect<CommicSign>::head); }
inline GameScript* FirstGameScript() { return dynamic_cast<GameScript*>(ObjCollect<GameScript>::head); }
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_stardustloops.h"
#include "game/a2d_kirbymgr.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kirbyfull.h"
inline ItemMgr* GetItemMgr() { return dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance); }

template <class T> inline const T& max(const T& a, const T& b) { return (a < b) ? b : a; }
/* the getters of the Kirby the game modes are the first to use */
inline const Vec& Kirby::GetDir() { return work.dir; }
inline void Kirby::GetScreenPos(s32* __restrict x, s32* y)
{
    *x = screenX;
    *y = screenY;
}
inline s32 Kirby::GetLap() const
{
    s32 n = lap;
    return max<s32>(n, 0);
}
/* the records of the Route cast, written out: Singleton<Route>'s stands in front of the name "Route", behind it with a dynamic_cast */
extern "C" {
extern void* Singleton_Route_RTTI_805D7D3C[];
char String__Singleton_Template_Route__5[17] = "Singleton<Route>";
void* Route_RttiBases_804BF6A0[3] = { Singleton_Route_RTTI_805D7D3C, 0, 0 };
void* Singleton_Route_RTTI_805D7D3C[2] = { String__Singleton_Template_Route__5, 0 };
void* __RTTI__5Route_805D7D4C[2] = { "Route", Route_RttiBases_804BF6A0 };
}
inline Route* GetRoute() { return (Route*)__dynamic_cast(Singleton<Route>::instance, 0, __RTTI__5Route_805D7D4C, Singleton_Route_RTTI_805D7D3C, 0); }
inline KirbyMgr* GetKirbyMgr() { return dynamic_cast<KirbyMgr*>(Singleton<KirbyMgr>::instance); }
#include "game/a2d_rumblemgr.h"
#include "game/a2d_gameobj.h"
#include "game/a2d_controlpolicy.h"
inline KirbyScalar Kirby::GetCharge()
{
    KirbyScalar r;
    r.v = work.charge.v;
    return r;
}
inline bool Kirby::IsHumanControlled() const
{
    bool r = false;

    if (policy != NULL && policy->IsHumanControlled())
        r = true;
    return r;
}
inline s32 Kirby::GetRank() { return rank; }
inline u32 Kirby::GetRaceFrames() { return raceFrames; }
inline u32 Kirby::GetResultRank() { return resultRank; }
inline u32 Kirby::GetLastLapFrames() { return lastLapFrames; }
inline u8 Kirby::IsFinished() { return finished; }
#include "game/a2d_wipeeffect.h"
#include "game/a2d_postdraw.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_blur.h"
#include "game/a2d_grindrail.h"
#include "game/a2d_hermitcurve.h"
#include "game/a2d_topride.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"

extern "C" {
extern void* FL_CObj_current;
}

static inline void UpdateGameScripts()
{
    GameScript* g;
    for (g = FirstGameScript(); g != NULL; g = g->nextT()) {
        GameScript_Update(g);
    }
}
static inline void set(GameModeOperate_Component* w, u32 j, s32 x, s32 y)
{
    w->logo.cursor.pos_x[j] = x;
    w->logo.cursor.pos_y[j] = y;
}

static inline void rumbleFreeAll()
{
    s32 i;
    for (i = 0; (u8)i < 4; i++) {
        HSD_PadRumbleOffN((u8)i);
    }
}
static inline void countPause()
{
    u32 j;
    GetKirbyMgr()->frame++;
    for (j = 0; j < 4; j++) {
        if (GetKirbyMgr()->players[j].get() != NULL) {
            GetKirbyMgr()->players[j]->lapFrames++;
        }
    }
}

static inline void lapCheck(GameModeNormal* self, int cnt, s32 idx)
{
    Kirby* b;
    Kirby* a;
    a = GetKirbyMgr()->player(idx);
    b = GetKirbyMgr()->player(idx);
    GhostPlayer_Update(&self->game->ghostPlayer, &b->GetPos(), &a->GetDir());
    if (GetKirbyMgr()->player(idx)->GetLap() > cnt) {
        GhostPlayer_FinishLap(&self->game->ghostPlayer);
    }
}
static inline void updateKirbys(GameModeNormal* self)
{
    KirbyMgr* mgr = dynamic_cast<KirbyMgr*>(Singleton<KirbyMgr>::instance);
    KirbyMgr_Update(mgr, self->IsReplay());
}

bool GameModeNormal::Update()
{
    u8 dbg;
    int cnt;
    u32 j;
    s32 idx;

    game->logo.pause.ptr->pauseOff = IsPauseOff();
    GameLogo_Update(&game->logo);
    if (DbLevel >= 4) {
        dbg = (HSD_PadCopyStatus[0].trigger >> 4) & 1;
    } else {
        dbg = 0;
    }
    if (IsFieldActive() && game->arg->info->setting.mode == 2 && GetKirbyMgr()->phase == 2) {
        cnt = GetKirbyMgr()->player(game->arg->info->setting.humanPlayer)->GetLap();
    }
    if (IsReplay() || game->logo.pause.ptr->paused == 0 || dbg) {
        f32 f;
        if (IsFieldActive() && game->arg->info->setting.mode == 2 && GetKirbyMgr()->phase == 2) {
            cnt = GetKirbyMgr()->player(game->arg->info->setting.humanPlayer)->GetLap();
        }
        updateKirbys(this);
        if (IsFieldActive()) {
            getInstance<Stardust>()->Update();
            game->collSphereMgr.Update();
            game->shadowMgr.Update();
            UpdateGameScripts();
        }
        game->soundPlayer.Update();
        game->colorFade.Update();
        if (IsFieldActive()) {
            Course_Update(getInstance<Course>());
        }
        getInstance<GameCamera>()->anim();
        for (j = 0; j < 4; j++) {
            if (GetKirbyMgr()->players[j].get() != NULL) {
                s32 x;
                s32 y;
                GetKirbyMgr();
                GetKirbyMgr()->players[j]->GetScreenPos(&x, &y);
                set(game, j, x, y);
                game->logo.cursor.visible[j] = GetKirbyMgr()->players[j]->state->IsCursorVisible();
            }
        }
        if (IsFieldActive()) game->gameEffect.UpdateAllEffects();
        if (game->session.get() != 0) {
            for (j = 0; j < 4; j++) {
                if (GetKirbyMgr()->players[j].get() != NULL) {
                    GameSession_Kirby_Update(game->sessionKirbys[j].get());
                }
            }
            GameSession_Update(game->session.get());
        }
        if (game->arg->info->setting.mode != 1) {
            f32 a = GameModeOperate_Component_GetRaceProgress(game);
            HermitCurve r;
            r.key = TopRideItem_GetDataBase()->common.progressCurve;
            r.n = 5;
            f = r.Eval(a);
        } else {
            f = TopRideItem_GetDataBase()->common.courseOptionTA[game->arg->info->setting.course];
        }
        (getInstance<ItemMgr>())->probScale = f;
        frame++;
        {
            bool b = !IsReplay();
            game->rumbleMgr.enabled = b;
            if (b == 0) {
                rumbleFreeAll();
            }
        }
    } else {
        s8 mode;
        game->rumbleMgr.enabled = 0;
        rumbleFreeAll();
        mode = game->arg->info->setting.mode;
        if (mode == 1 || mode == 2) {
            countPause();
        }
    }
    if (IsFieldActive() && game->arg->info->setting.mode == 2 && GetKirbyMgr()->phase == 2) {
        idx = game->arg->info->setting.humanPlayer;
        lapCheck(this, cnt, idx);
    }
    RumbleMgr_Update(&game->rumbleMgr);
    if (game->logo.pause.ptr->retry != 0) {
        game->arg->seed = OSGetTime();
        game->mgr->Restart();
        return 1;
    }
    if (game->logo.pause.ptr->quit) {
        game->mgr->Finish(0x200);
        return 1;
    }
    return 0;
}

static inline void worldCheck(GameModeOperate_Component* w) {
    GhostPlayer* g = &w->ghostPlayer;
    if (w->arg->info->setting.mode == 2 && g->best.size != 0 && g->cursor != g->best.data && g->cursor != g->best.data + g->best.size) {
        g->model->disp();
    }
}

static inline void renderCams(GameEffect* r) {
    CommicSignContainer* cam = r->commicSign.get();
    CommicSignInfo* info = CommicSign_GetParam();
    if (!info->disable && (s32)HSD_CObjSetCurrent(cam->cobj)) {
        CommicSign* o;
        for (o = FirstCommicSign(); o != NULL; o = o->nextT()) {
            if (o->visible) {
                HSD_JObjDispAll(o->jobj_, (MtxPtr)0, 1, 0);
                HSD_JObjDispAll(o->jobj_, (MtxPtr)0, 4, 0);
                HSD_JObjDispAll(o->jobj_, (MtxPtr)0, 2, 0);
            }
        }
        HSD_CObjEndCurrent();
    }
}

/* GameModeNormal slot 2 */
void GameModeNormal::Draw()
{
    Kirby* p;

    HSD_SetZSortMode(1, 0);
    HSD_StartRender(3);
    getInstance<GameEffect>()->lantern->RenderImage();
    HSD_EndRender();
    HSD_StartRender(0);
    if (getInstance<GameCamera>()->setCurrent()) {
        Course_Draw(GetCourse());
        getInstance<GameCamera>()->endCurrent();
    }
    {
        GameEffect* r = getInstance<GameEffect>();
        r->lantern->Draw();
        PostDrawEffectContainer_Draw(r->postDraw.get(), 1);
        r->mapFade->DrawAll();
    }
    if (getInstance<GameCamera>()->setCurrent()) {
        EffectSlideBlurMgr_RenderAllObjects(getInstance<GameEffect>()->slideBlur.get());
        getInstance<GameCamera>()->endCurrent();
    }
    Course_SetupKirbyLights(GetCourse());
    GetKirbyMgr()->display_mgr.CaptureScreen();
    for (s32 i = 0; i < 4; i++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            p = GetKirbyMgr()->players[i].ptr;
            if (p != NULL) {
                KirbyDisplay_SetupDrawAnimModel(&p->work.display);
                p->state->DrawAnimModel();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            p = GetKirbyMgr()->players[i].ptr;
            if (p != NULL) {
                KirbyDisplay_SetupDraw(&p->work.display);
                p->state->Draw();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            p = GetKirbyMgr()->players[i].ptr;
            if (p != NULL && !p->state->IsArrowOff()) {
                KirbyDisplay_SetupDrawArrow(&p->work.display);
                p->state->DrawArrow();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    KirbyDisplayMgr_ResetRefract(&GetKirbyMgr()->display_mgr);
    if (getInstance<GameCamera>()->setCurrent()) {
        KirbyMgr_Draw(GetKirbyMgr());
        SimpleShadowMgr_Draw(&game->shadowMgr);
        worldCheck(game);
        getInstance<GameCamera>()->endCurrent();
    }
    if (getInstance<GameCamera>()->setCurrent()) {
        getInstance<Stardust>()->Draw();
        getInstance<GameCamera>()->endCurrent();
    }
    if (IsFieldActive()) {
        GameEffect_Draw(&game->gameEffect);
    }
    GameLogo_DrawCursors(&game->logo);
    {
        bool b = IsReplay();
        GameEffect* r = getInstance<GameEffect>();
        if (!b) {
            renderCams(r);
        }
    }
    {
        bool b = IsReplay();
        GameEffect* r = getInstance<GameEffect>();
        if (b) {
            WipeEffectContainer_DrawLetterbox(r->wipe.get());
        }
    }
    GameLogo_Draw(&game->logo);
    game->colorFade.Draw();
    WipeEffectContainer_Draw(getInstance<GameEffect>()->wipe.get());
    HSD_EndRender();
}

extern "C" {
void endCurrent__10GameCameraFv(void) { HSD_CObjEndCurrent(); FL_CObj_current = 0; }

s32 setCurrent__10GameCameraFv(GameCamera* p)
{
    s32 r = (s32)HSD_CObjSetCurrent(p->cobj);
    FL_CObj_current = p;
    return r ? 1 : 0; /* C++ parse: `r != 0` is a bool and compiles differently; this gives C's neg / or / srwi */
}
}

inline f32 rate(f32 k) { return k * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); }

static inline void setCameraSpeedH(F32Value t)
{
    GameCameraStd* c = getInstance<GameCameraStd>();
    f32 unit = rate(0.01f);
    c->followSpeedH = (t.v / unit) * rate(0.01f);
}

static inline void setCameraSpeedV(F32Value t)
{
    GameCameraStd* c = getInstance<GameCameraStd>();
    f32 unit = rate(0.01f);
    c->followSpeedV = (t.v / unit) * rate(0.01f);
}

static inline void setCameraPitch(F32Value t)
{
    GameCameraStd* c = getInstance<GameCameraStd>();
    f32 unit = rate(0.017453292f);
    c->pitch = (t.v / unit) * rate(0.017453292f);
}

inline void setXY(GameModeOperate_Component* g, u32 i, s32 x, s32 y) { g->logo.cursor.pos_x[i] = x; g->logo.cursor.pos_y[i] = y; }

inline void stopRumble() {
    u32 i;
    RumbleMgr* r = GetRumbleMgr();
    for (i = 0; i < 4; i++) {
        HSD_PadRumbleOffN(i);
    }
    r->var_ready = 1;
}
inline void resetRumble() { stopRumble(); }
inline GameModeNormal::GameModeNormal(GameModeOperate_Component* game) : GameModeOperate(game)
{
    GetRumbleMgr()->enabled = 1;
    resetRumble();
}
/* the course's ambient loop and its music (the second one where the race asks for it) */
static inline void playCourseSounds(GameModeNormal* self)
{
    s32 id = CourseFactory_GetAmbientSound(getInstance<CourseFactory>());
    if (id != -1) {
        SoundHandle_Play(&self->game->ambientSound, id, 0);
    }
    if (self->game->arg->info->setting.altBgm == 0) {
        SoundPlayer_PlayBgm(&self->game->soundPlayer, CourseFactory_GetBgm(getInstance<CourseFactory>()));
    } else {
        SoundPlayer_PlayBgm(&self->game->soundPlayer, CourseFactory_GetBgmAlt(getInstance<CourseFactory>()));
    }
}

GameModeCameraMove::GameModeCameraMove(GameModeOperate_Component* g) : GameModeNormal(g)
{
    u32 i;

    GetKirbyMgr()->phase = 0;
    game->logo.drawCursor = 1;
    PlayerPanel_HidePlayers(&game->logo.panel, 1);
    game->logo.drawPanel = 1;
    for (i = 0; i < 4; i++) {
        if (GetKirbyMgr()->players[i].get() != NULL) {
            s32 x, y;
            GetKirbyMgr()->players[i]->GetScreenPos(&x, &y);
            setXY(game, i, x, y);
        }
    }
    Vec sum(0.0f, 0.0f, 0.0f);
    Vec a;
    Vec b;
    for (i = 0; i < 4; i++) {
        Route_GetStartPos(GetRoute(), i, &a, &b);
        PSVECAdd((Vec3*)&sum, (Vec3*)&a, (Vec3*)&sum);
    }
    PSVECScale((Vec3*)&sum, (Vec3*)&sum, 0.25f);
    for (i = 0; i < 4; i++) {
        if (GetKirbyMgr()->players[i].get() != NULL) {
            Vec d = GetKirbyMgr()->players[i]->GetPos();
            f32 ang;
            PSVECSubtract((Vec3*)&d, (Vec3*)&sum, (Vec3*)&d);
            ang = atan2(d.x, -d.z);
            F32Value r;
            r.v = ang * rate(1.0f);
            game->logo.cursor.angle[i] = r;
        }
    }
    playCourseSounds(this);
    AudienceHandle_Play(&game->audience, 0, 2);
    switch (game->arg->info->setting.cameraAngle) {
    case 0:
        setCameraPitch(UnitDeg(60.0f));
        break;
    case 1:
        setCameraPitch(UnitDeg(45.0f));
        break;
    case 2:
        setCameraPitch(UnitDeg(30.0f));
        break;
    }
}

/* the camera angle the intro starts and ends with, for the diagonal and the side view [deg] */
f32 var_cameraMoveDiagonalStartPitch = 60.0f;
f32 var_cameraMoveDiagonalEndPitch = 45.0f;
f32 var_cameraMoveSideStartPitch = 60.0f;
f32 var_cameraMoveSideEndPitch = 30.0f;

bool GameModeCameraMove::Update()
{
    RaceInfo* rule = game->arg->info;
    if (rule->setting.cameraKind == 0) {
        f32 t = (f32)frame / 80.0f;
        t = t * (t * t);
        switch (rule->setting.cameraAngle) {
        case 0:
            break;
        case 1:
            setCameraPitch(UnitDeg(FL_Lerp(var_cameraMoveDiagonalStartPitch, var_cameraMoveDiagonalEndPitch, t)));
            break;
        case 2:
            setCameraPitch(UnitDeg(FL_Lerp(var_cameraMoveSideStartPitch, var_cameraMoveSideEndPitch, t)));
            break;
        }
        getInstance<GameCameraStd>()->followBlend = t;
        setCameraSpeedH(UnitPercent(100.0f));
        setCameraSpeedV(UnitPercent(100.0f));
    } else {
        getInstance<GameCameraStd>()->followBlend = 0.0f;
    }
    if (GameModeNormal::Update()) {
        return 1;
    }
    if (frame > 0x50) {
        game->mgr->StartCountDown(0);
        return 1;
    }
    return 0;
}

static inline void setTimeAttack(bool on) { getInstance<GameLogo>()->drawTimeAttack = on; }

GameModeCountDown::GameModeCountDown(GameModeOperate_Component* g, bool c) : GameModeNormal(g)
{
    u32 j;

    replay = c;
    if (!c) {
        if (game->arg->info->setting.cameraKind == 0) {
            getInstance<GameCameraStd>()->followBlend = 1.0f;
        } else {
            getInstance<GameCameraStd>()->followBlend = 0.0f;
        }
        setCameraSpeedH(UnitPercent(5.0f));
        setCameraSpeedV(UnitPercent(5.0f));
    } else {
        GetKirbyMgr()->showArrow = 0;
        setCameraPitch(UnitDeg(30.0f));
        getInstance<GameLogo>()->drawReplay = 1;
        setTimeAttack(game->arg->info->setting.mode == 1);
        WipeEffect_Request(&game->wipe, 1);
        for (j = 0; j < 4; j++) {
            if (GetKirbyMgr()->players[j].get() != NULL) {
                game->logo.panel.resultRank[j] = game->mgr->GetResultRank(j);
            }
        }
        playCourseSounds(this);
        if ((s32)game->arg->info->setting.mode == 1) {
            TimeAttackResult_SetTime(&game->logo.timeAttack, game->mgr->GetFinishTime());
            game->logo.drawTimeCount = 0;
        }
    }
    /* who drives each Kirby: the pad or, in the replay, its recorded keys; the CPU riders are the same in both */
    for (j = 0; j < 4; j++) {
        if (GetKirbyMgr()->players[j].get() != NULL) {
            if (game->arg->info->setting.players[j].kind == 0) {
                if (!c) {
                    game->controlPolicy[j] = kar::auto_ptr<Kirby::ControlPolicy>(new Kirby::PlayerControlPolicy(&game->arg->keys[j], GetKirbyMgr()->players[j].get()));
                } else {
                    game->controlPolicy[j] = auto_ptr_to_base<Kirby::KeyPlayControlPolicy>(new Kirby::KeyPlayControlPolicy(&game->arg->keys[j], GetKirbyMgr()->players[j].get()));
                }
                SoundPlayer_SetChannelMode(&game->soundPlayer, j, 1);
                {
                    KeyRecord* record = &game->arg->keys[j];
                    record->pos = record->keys.data;
                }
            } else {
                game->controlPolicy[j] = kar::auto_ptr<Kirby::ControlPolicy>(new CpuControl(GetKirbyMgr()->players[j].get(), g->arg->info->setting.players[j].cpu_level));
                SoundPlayer_SetChannelMode(&game->soundPlayer, j, 2);
            }
            GetKirbyMgr()->players[j]->policy = game->controlPolicy[j].get();
        }
    }
    GetKirbyMgr()->phase = 1;
    game->logo.readyGo.active = 1;
    GameModeNormal::Update();
}

bool GameModeCountDown::Update()
{
    if (frame == 10 || frame == 30 || frame == 50) {
        SoundHandle_Start(&game->timeCountSound, SFX_a2d_time_count1, 0);
    }
    if (GameModeNormal::Update()) {
        return 1;
    }
    if (frame > 0x46) {
        game->mgr->StartRace(replay);
        return 1;
    }
    return 0;
}

/* the cursor angle `deg` converted to radians (times the UnitPow<0> chain, 1); a parameter, since a literal 0.0f folds the
 * multiplications away (the calls stay) */
static inline F32Value getScale(f32 deg)
{
    F32Value r;
    r.v = deg * unitDeg();
    return r;
}

GameModeRace::GameModeRace(GameModeOperate_Component* g, bool c) : GameModeNormal(g)
{
    u32 i;

    replay = c;
    ending = 0;
    end_frame = 0;
    x14 = 0;
    camera = 0;
    for (i = 0; i < 4; i++) {
        if (GetKirbyMgr()->players[i].get() != NULL) {
            F32Value t = getScale(0.0f);
            game->logo.cursor.angle[i] = t;
        }
    }
    game->logo.drawPanel = 1;
    game->logo.drawTimeCount = !c;
    if (game->arg->info->setting.mode == 2) {
        game->logo.drawLapTime = 1;
    } else if (game->arg->info->setting.mode == 1 && c) {
        if (game->mgr->IsNewRecord()) {
            game->logo.timeAttack.newRecord = 1;
        }
    }
    GetKirbyMgr()->phase = 2;
    SoundHandle_Start(&game->timeCountSound, SFX_a2d_time_count2, 0);
}

#define IN HSD_PadCopyStatus

static inline void set74C(F32Value t) {
    GameCameraCloseup* c = getInstance<GameCameraCloseup>();
    c->pitch = t.v;
}

static inline void setCloseupAzimuth(F32Value t) {
    GameCameraCloseup* c = getInstance<GameCameraCloseup>();
    c->azimuth = t.v;
}

#define PRESSED(info, m) \
    ((info->setting.players[0].kind == 0 && (IN[0].trigger & (m))) || (info->setting.players[1].kind == 0 && (IN[1].trigger & (m))) || \
     (info->setting.players[2].kind == 0 && (IN[2].trigger & (m))) || (info->setting.players[3].kind == 0 && (IN[3].trigger & (m))))

static inline RaceInfo* getInfo(GameModeRace* s) {
    return s->game->arg->info;
}

static inline Kirby* PLR(u32 i) {
    return GetKirbyMgr()->players[i].get();
}

static inline void resetW(GameModeOperate_Component* w) {
    LapTime_FinishLap(&w->logo.lapTime);
    w->logo.time = 0;
}

static inline void playSnd(SoundHandle* w, bool b, u32 k) {
    s32 id;
    if (b) {
        id = SFX_a2d_fanf_goal_cpu;
    } else if (k == 0) {
        id = SFX_a2d_fanf_goal_1st;
    } else {
        id = SFX_a2d_fanf_goal_other;
    }
    w->track = lbaudio_PlayFanfareSFX(id);
    if (w->track != -1) {
        w->id = id;
        if (k == 0 && !b) {
            fn_lbaudio_DuckBGMVolume(0x19, 0);
            w->bgm_ducked = 1;
            w->bgm_duck_timer = 0xB4;
        }
    }
}

bool GameModeRace::Update()
{
    u32 i;
    RaceInfo* info;
    Kirby* pl;
    u32 a;
    GameModeOperate_Component* wa;
    bool b;
    u32 k;
    u32 last;
    u32 n;
    u8 found;
    GameCameraStd* ca;
    GameCameraStd* c2a;
    GameCameraStd* cb;
    GameCameraStd* c2b;
    GameCameraCloseup* cc;
    GameCameraCloseup* c2c;
    KirbyMgr* mga;
    KirbyMgr* mgb;
    s8 st;
    u32 m;
    Kirby::KeyPlayControlPolicy* y;
    KeyRecord* z;
    u8 flags[4];
    info = getInfo(this);

    for (i = 0; i < 4; i++) {
        if (GetKirbyMgr()->players[i].get() != NULL) {
            flags[i] = GetKirbyMgr()->players[i]->IsFinished();
            last = GetKirbyMgr()->players[i]->GetLap();
        }
    }
    if (GameModeNormal::Update()) {
        return 1;
    }
    for (i = 0; i < 4; i++) {
        if (PLR(i) != NULL) {
            pl = PLR(i);
            if (game->arg->info->setting.mode == 2 && last != pl->GetLap()) {
                a = game->logo.lapTime.best_time;
                if (a > pl->GetLastLapFrames()) {
                    AudienceHandle_Play(&game->audience, 0, 1);
                }
                resetW(game);
            }
            if (game->arg->info->setting.mode != 2) {
                if (game->arg->info->setting.lapNum - 1 == pl->GetLap()) {
                    PlayerPanel* p = &game->logo.panel;
                    if (p->final_lap_timer[i] == 0) {
                        p->final_lap_timer[i] = 0xB4;
                    }
                }
            }
            if (flags[i] == 0 && pl->IsFinished()) {
                PlayerPanel_StartFinish(&game->logo.panel, i);
                if (replay == 0) {
                    game->mgr->SetResultRank(i, pl->GetResultRank());
                    wa = game;
                    if (wa->arg->info->setting.mode == 1) {
                        wa->mgr->SetFinishTime(wa->logo.time);
                    }
                }
                if (game->arg->info->setting.mode == 1) {
                    game->logo.timeRunning = 0;
                }
                if (replay == 0) {
                    game->arg->info->result.resultRank[i] = (u8)GetKirbyMgr()->players[i]->GetResultRank();
                    game->arg->info->result.raceFrames[i] = GetKirbyMgr()->players[i]->GetRaceFrames();
                }
                switch (pl->GetRank()) {
                case 0:
                    AudienceHandle_Play(&game->audience, 0, 2);
                    break;
                case 1:
                    AudienceHandle_Play(&game->audience, 0, 1);
                    break;
                case 2:
                    AudienceHandle_Play(&game->audience, 1, 2);
                    break;
                case 3:
                    AudienceHandle_Play(&game->audience, 1, 2);
                    break;
                }
                {
                    b = !pl->IsHumanControlled();
                    k = pl->GetRank();
                    playSnd(&game->goalFanfare, b, k);
                }
            }
            PlayerPanel_SetRank(&game->logo.panel, i, pl->GetResultRank());
            game->logo.panel.lap[i] = pl->GetLap();
            {
                KirbyScalar t = pl->GetCharge();
                game->logo.panel.charge[i] = t.v / rate(1.0f);
            }
        }
    }
    if (game->arg->info->setting.mode == 0 && replay != 0) {
        setCameraSpeedH(UnitPercent(8.0f));
        setCameraSpeedV(UnitPercent(8.0f));
        if (PRESSED(info, 0x360)) {
            camera++;
            setCameraSpeedH(UnitPercent(100.0f));
            setCameraSpeedV(UnitPercent(100.0f));
        }
        {
            n = 0;
            for (i = 0; i < 4; i++) {
                if (GetKirbyMgr()->players[i].get() != NULL && GetKirbyMgr()->players[i]->IsHumanControlled()) {
                    n++;
                }
            }
            m = camera % (n + 2);
            if (m == 0) {
                for (i = 0; i < 4; i++) {
                    if (GetKirbyMgr()->players[i].get() != NULL) {
                        GetKirbyMgr()->players[i]->cameraTarget = 1;
                    }
                }
                {
                    ca = getInstance<GameCameraStd>();
                    getInstance<GameCamera>()->policy = ca;
                }
                { c2a = getInstance<GameCameraStd>(); c2a->followBlend = (1.0f); }
                setCameraPitch(UnitDeg(30.0f));
            } else if (m == n + 1) {
                for (i = 0; i < 4; i++) {
                    if (GetKirbyMgr()->players[i].get() != NULL) {
                        GetKirbyMgr()->players[i]->cameraTarget = 1;
                    }
                }
                {
                    cb = getInstance<GameCameraStd>();
                    getInstance<GameCamera>()->policy = cb;
                }
                { c2b = getInstance<GameCameraStd>(); c2b->followBlend = (0.0f); }
                setCameraPitch(UnitDeg(60.0f));
            } else {
                {
                    cc = getInstance<GameCameraCloseup>();
                    getInstance<GameCamera>()->policy = cc;
                }
                set74C(UnitDeg(40.0f));
                { c2c = getInstance<GameCameraCloseup>(); c2c->kirbyDist = (35.0f); }
                setCloseupAzimuth(UnitDeg(90.0f));
                for (i = 0; i < 4; i++) {
                    if (GetKirbyMgr()->players[i].get() != NULL) {
                        { mga = GetKirbyMgr(); mga->players[i]->cameraTarget = 0; }
                        if (GetKirbyMgr()->players[i]->IsHumanControlled()) {
                            if (--m == 0) {
                                mgb = GetKirbyMgr();
                                mgb->players[i]->cameraTarget = 1;
                            }
                        }
                    }
                }
            }
        }
    }
    {
        st = game->arg->info->setting.mode;
        if (st != 1 && replay != 0 && PRESSED(info, 0x1000)) {
            game->mgr->Finish(0x100);
            return 1;
        }
        if (st == 1 && replay != 0 && PRESSED(info, 0x1360)) {
            game->mgr->Finish(0x100);
            return 1;
        }
    }
    {
        found = 0;
        if (replay != 0) {
            for (i = 0; i < 4; i++) {
                if (GetKirbyMgr()->players[i].get() != NULL) {
                    y = dynamic_cast<Kirby::KeyPlayControlPolicy*>(GetKirbyMgr()->players[i]->policy);
                    if (y != NULL) {
                        z = y->record;
                        if ((u32)(z->keys.data + z->keys.size - z->pos) < 0x136) {
                            found = 1;
                            break;
                        }
                    }
                }
            }
        }
        if ((GetKirbyMgr()->players[0].get() == NULL || !GetKirbyMgr()->players[0]->IsHumanControlled() || GetKirbyMgr()->players[0]->IsFinished()) &&
            (GetKirbyMgr()->players[1].get() == NULL || !GetKirbyMgr()->players[1]->IsHumanControlled() || GetKirbyMgr()->players[1]->IsFinished()) &&
            (GetKirbyMgr()->players[2].get() == NULL || !GetKirbyMgr()->players[2]->IsHumanControlled() || GetKirbyMgr()->players[2]->IsFinished()) &&
            (GetKirbyMgr()->players[3].get() == NULL || !GetKirbyMgr()->players[3]->IsHumanControlled() || GetKirbyMgr()->players[3]->IsFinished()) ||
            found) {
            if (game->logo.pause.ptr->paused == 0) {
                end_frame++;
            }
            if (end_frame == 0xEF - WipeEffect_GetEndFrame(&game->wipe)) {
                WipeEffect_Request(&game->wipe, 0);
                ending = 1;
            }
            if (end_frame == 0xF1) {
                if (replay != 0) {
                    game->mgr->Finish(0x100);
                    return 1;
                }
                game->mgr->StartCountDown(1);
            }
            ending = 1;
        }
    }
    return 0;
}
