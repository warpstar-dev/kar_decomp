#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "msl/string.h"
#include "msl/math.h"
#include "msl/memory_t.h"
#include "dolphin/card.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/state.h"
#include "dolphin/gx.h"
#include "game/heap.h"
#include "game/fl_card.h"
#include "game/kar_vecops.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_menufolder.h"
#include "game/fl_jobj.h"
#include "game/a2d_sector.h"
#include "game/a2d_cpuinfo.h"
#include "game/a2d_postdraw.h"
#include "game/a2d_debuggrid.h"
#include "game/a2d_kirbydisp.h"
#include "game/a2d_unit.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_audience.h"
#include "game/a2d_base.h"
extern "C" {
#include "sysdolphin/baselib/initialize.h"
}
static f32 at(f32 a, f32 b, f32 t) { return FL_Lerp(a, b, t); }
#include "game/a2d_kirbylists.h"
#include "game/a2d_gamesession.h"
inline FreeRunResult* AsFreeRunResult(PauseBase* p) { return dynamic_cast<FreeRunResult*>(p); }
#include "game/a2d_filemenu.h"
#include "game/a2d_allitem.h"
u32 WidgetProb::last = 1;
inline WinStdBase* AsWinStdBase(Window* w) { return dynamic_cast<WinStdBase*>(w); }
#include "game/a2d_rumblemgr.h"
#include "game/a2d_gamemenu.h"
#include "game/a2d_gameobj.h"
#include "game/a2d_controlpolicy.h"
#include "game/a2d_blur.h"
#include "game/a2d_grindrail.h"
#include "game/a2d_topride.h"
#include "msl/trig_inline.h"

static inline void SetCursor(GameModeOperate_Component* game, u32 i, s32 x, s32 y)
{
    game->logo.cursor.pos_x[i] = x;
    game->logo.cursor.pos_y[i] = y;
}
GameModeTuning::GameModeTuning(GameModeOperate_Component* g) : GameModeOperate(g), db(0)
{
    u32 i;
    for (i = 0; i < 4; i++) {
        if (GetKirbyMgr()->player(i) != NULL) {
            game->controlPolicy[i] = auto_ptr_to_base<TuningControl>(new TuningControl(GetKirbyMgr()->player(i), g->arg->info->setting.players[i].handicap));
            dynamic_cast<TuningControl*>(game->controlPolicy[i].get())->setCpu(game->arg->info->setting.players[i].kind == 1);
            GetKirbyMgr()->player(i)->policy = game->controlPolicy[i].get();
            if (game->arg->info->setting.players[i].kind == 1) {
                SoundPlayer_SetChannelMode(soundPlayer, i, 2);
            } else {
                SoundPlayer_SetChannelMode(soundPlayer, i, 1);
            }
        }
    }
    lapFrames.reserve(8);
    for (i = 0; i < 8; i++) lapFrames.push_back(0);
    lap = 0;
    bestLapFrames = -1;
    db.add("\203J\201[\203r\203B", Kirby_GetParam(), 0x218c);
    db.add("\203R\201[\203X", (getInstance<Course>(), CoursePerform_GetDesc()), 0x748);
    db.add("\203R\201[\203X", CourseFactory_GetInfo(0), 0x20);
    db.add("\203R\201[\203X", CourseFactory_GetInfo(1), 0x20);
    db.add("\203R\201[\203X", CourseFactory_GetInfo(2), 0x20);
    db.add("\203R\201[\203X", CourseFactory_GetInfo(3), 0x20);
    db.add("\203R\201[\203X", CourseFactory_GetInfo(4), 0x20);
    db.add("\203R\201[\203X", CourseFactory_GetInfo(5), 0x20);
    db.add("\203R\201[\203X", CourseFactory_GetInfo(6), 0x20);
    db.add("\203A\203C\203e\203\200", TopRideItem_GetDataBase(), 0x868);
    RumbleInfo_RegisterCurves(GetRumbleInfo());
    db.add("\223G\217\356\225\361", CpuControl_GetParam(), 0x1b0);
    db.add("BG0000", BG0000_GetInfoByIndex(0), 0x54);
    db.add("BG0000", BG0000_GetInfoByIndex(1), 0x54);
    db.add("BG1000", BG1000_GetInfoByIndex(0), 0xbc);
    db.add("BG1000", BG1000_GetInfoByIndex(1), 0xbc);
    db.add("BG3000", BG3000_GetInfoByIndex(0), 0x34);
    db.add("BG3000", BG3000_GetInfoByIndex(1), 0x34);
    db.add("BG4000", BG4000_GetInfoByIndex(0), 0x84);
    db.add("BG4000", BG4000_GetInfoByIndex(1), 0x84);
    db.add("BG5000", BG5000_GetInfoByIndex(0), 0x4c);
    db.add("BG5000", BG5000_GetInfoByIndex(1), 0x4c);
    db.add("BG8000", BG8000_GetInfoByIndex(0), 0xc4);
    db.add("BG8000", BG8000_GetInfoByIndex(1), 0xc4);
    db.add("BGA000", BGA000_GetInfoByIndex(0), 0xc8);
    db.add("BGA000", BGA000_GetInfoByIndex(1), 0xc8);
    db.add("\226\237\225\210", CommicSign_GetParam(), 0x20);
    menu = kar::auto_ptr<GameMenu>(new GameMenu());
    game->logo.drawCursor = 0;
    game->logo.drawPanel = 0;
    game->logo.drawTimeCount = 0;
    game->logo.readyGo.active = 1;
    GetRumbleMgr()->setReady();
}
namespace std {
inline f32 cosf_(f32 x)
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
inline f32 sinf_(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
}
template <class T> inline const T& min(const T& a, const T& b) { return (b < a) ? b : a; }
static inline void updateGameScripts(GameScript* n) { for (; n != NULL; n = n->nextT()) GameScript_Update(n); }
bool GameModeTuning::Update()
{
    u32 j;
    game->autoRepeat.Update();
    if (!menu->Update() || (getInstance<AutoRepeat>()->pads[0].fired & 0x10)) {
        KirbyMgr_Update(GetKirbyMgr(), 0);
        getInstance<Stardust>()->Update();
        game->collSphereMgr.Update();
        updateGameScripts(FirstGameScript());
        game->soundPlayer.Update();
        game->colorFade.Update();
        Course_Update(getInstance<Course>());
        game->shadowMgr.Update();
        getInstance<GameCamera>()->anim();
        for (j = 0; j < 4; j++) {
            if (GetKirbyMgr()->player(j) != NULL) {
                Kirby* e = GetKirbyMgr()->player(j);
                PlayerPanel_SetRank(&game->logo.panel, j, e->GetRank());
                game->logo.panel.lap[j] = e->GetLap();
                {
                    f32 a = e->GetCharge().v;
                    game->logo.panel.charge[j] = a / unitScalar();
                }
                {
                    s32 x;
                    s32 y;
                    GetKirbyMgr()->player(j)->GetScreenPos(&x, &y);
                    SetCursor(game, j, x, y);
                    game->logo.cursor.visible[j] = 1;
                }
            }
        }
        GameLogo_Update(&game->logo);
        game->gameEffect.UpdateAllEffects();
        lapFrames.back()++;
        if (GetKirbyMgr()->player(0) != NULL) {
            if (lap != GetKirbyMgr()->player(0)->GetLap()) {
                for (j = 0; j < lapFrames.size - 1; j++) lapFrames.data[j] = lapFrames[j + 1];
                lap = GetKirbyMgr()->player(0)->GetLap();
                bestLapFrames = min(lapFrames.back(), bestLapFrames);
                lapFrames.back() = 0;
            }
        }
        if (game->session.get() != 0) {
            for (j = 0; j < 4; j++) {
                if (GetKirbyMgr()->player(j) != NULL) GameSession_Kirby_Update(game->sessionKirbys[j].get());
            }
            GameSession_Update(game->session.get());
        }
        if (HSD_PadCopyStatus[0].trigger & 0x800) {
            Quake* t = getInstance<Quake>();
            t->amp = 0.0f;
            Quake_Start(t, t->testCount, t->testAmp, t->testDecay);
        }
    }
    RumbleMgr_Update(&game->rumbleMgr);
    if (menu.get()->quit.on != 0) game->mgr->Finish(0);
    return 0;
}
struct PerfMeter { u8 pad[4]; PerfMeter() {} };    /* what FL_DrawPerfMeter is called on; no data known */
static inline void setCol(RomFont::Handle* c, u8 r, u8 g, u8 b, u8 a) { c->color.r = r; c->color.g = g; c->color.b = b; c->color.a = a; }
static inline f32 toUnit(f32 unit, const KirbyScalar& x) { return x.v / unit; }
inline void CommicSignContainer::draw()
{
    if (!CommicSign_GetParam()->disable && HSD_CObjSetCurrent(cobj)) {
        CommicSign* n;
        for (n = dynamic_cast<CommicSign*>(ObjCollect<CommicSign>::head); n != NULL; n = n->nextT()) {
            if (n->visible) {
                HSD_JObjDispAll(n->jobj_, 0, 1, 0);
                HSD_JObjDispAll(n->jobj_, 0, 4, 0);
                HSD_JObjDispAll(n->jobj_, 0, 2, 0);
            }
        }
        HSD_CObjEndCurrent();
    }
}
static inline void drawCommicSigns() { getInstance<GameEffect>()->commicSign->draw(); }
extern "C" const Vec3 MemoryOffset_54 = { 0.0f, 1.0f, 0.0f };
void GameModeTuning::Draw()
{
    Kirby* e;
    s32 y;
    u32 n;
    s32 a;
    s32 b;
    u32 j;
    e = (Kirby*)this;
    y = (s32)this;
    HSD_SetZSortMode(1, 0);
    HSD_StartRender(3);
    getInstance<GameEffect>()->lantern->RenderImage();
    HSD_EndRender();
    HSD_StartRender(0);
    if (getInstance<GameCamera>()->setCurrent()) {
        if (((GameModeTuning*)e)->menu.get()->field.drawRoute.plain.on == 0) {
            Course_Draw(getInstance<Course>());
        }
        if (((GameModeTuning*)y)->menu.get()->field.drawWire.plain.on != 0) {
            JObjNodeVector_DebugDraw(&getInstance<Course>()->coll->nodes);
        }
        if (menu.get()->field.drawRoute.plain.on != 0) {
            getInstance<Route>()->Draw();
        }
        getInstance<GameCamera>()->endCurrent();
    }
    {
        GameEffect* m = getInstance<GameEffect>();
        m->lantern->Draw();
        PostDrawEffectContainer_Draw(m->postDraw.get(), 1);
        m->mapFade->DrawAll();
    }
    if (getInstance<GameCamera>()->setCurrent()) {
        EffectSlideBlurMgr_RenderAllObjects(getInstance<GameEffect>()->slideBlur.get());
        getInstance<GameCamera>()->endCurrent();
    }
    Course_SetupKirbyLights(getInstance<Course>());
    GetKirbyMgr()->display_mgr.CaptureScreen();
    for (a = 0; a < 4; a++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            e = GetKirbyMgr()->players[a].ptr;
            if (e != NULL) {
                KirbyDisplay_SetupDrawAnimModel(&e->work.display);
                e->state->DrawAnimModel();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    for (b = 0; b < 4; b++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            e = GetKirbyMgr()->players[b].ptr;
            if (e != NULL) {
                KirbyDisplay_SetupDraw(&e->work.display);
                e->state->Draw();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    {
        for (a = 0; a < 4; a++) {
            if (getInstance<GameCamera>()->setCurrent()) {
                e = GetKirbyMgr()->players[a].ptr;
                if (e != NULL) {
                    if (!e->state->IsArrowOff()) {
                        KirbyDisplay_SetupDrawArrow(&e->work.display);
                        e->state->DrawArrow();
                    }
                }
                getInstance<GameCamera>()->endCurrent();
            }
        }
    }
    KirbyDisplayMgr_ResetRefract(&GetKirbyMgr()->display_mgr);
    if (getInstance<GameCamera>()->setCurrent()) {
        KirbyMgr_Draw(GetKirbyMgr());
        SimpleShadowMgr_Draw(&game->shadowMgr);
        if (menu.get()->info.debugInfo.plain.on != 0) {
            KirbyEffector_Draw(getInstance<KirbyEffector>());
            EnemyMgr_Draw(getInstance<EnemyMgr>());
        }
        getInstance<GameCamera>()->endCurrent();
    }
    if (getInstance<GameCamera>()->setCurrent()) {
        getInstance<Stardust>()->Draw();
        getInstance<GameCamera>()->endCurrent();
    }
    GameLogo_DrawCursors(&game->logo);
    GameEffect_Draw(&game->gameEffect);
    GameLogo_Draw(&game->logo);
    drawCommicSigns();
    game->colorFade.Draw();
    WipeEffectContainer_Draw(getInstance<GameEffect>()->wipe.get());
    if (menu.get()->info.debugInfo.plain.on != 0) {
        f32 proj[4][4];
        f32 mv[3][4];
        char bufs[4][0x40];
        char buf2[0x40];
        char buf3[0x40];

        DrawDebugVectors();
        C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 2.0f);
        GXSetProjection(proj, 1);
        Vec3 pos = { 0.0f, 0.0f, 1.0f };
        Vec3 up = { 0.0f, 1.0f, 0.0f };
        Vec3 at = { 0.0f, 0.0f, 0.0f };
        C_MTXLookAt(mv, &pos, &up, &at);
        GXLoadPosMtxImm(mv, 0);
        GXSetScissor(0, 0, 0x280, 0x1e0);
        FontLayout t;
        RomFont::Handle col;
        t.setPos(100, 100);
        setCol(&col, 0xff, 0, 0xff, 0xff);
        col.scale = 0.75f;
        for (j = 0; j < 4; j++) {
            if (GetKirbyMgr()->players[j].get() != NULL) {
                Vec3 v;
                f32 tm;
                f32 spd;
                f32 a;
                f32 b;
                char* bp = bufs[j];
                t.setPos(0x20, (s32)j * 0x12 + 0x20);
                v = GetKirbyMgr()->players[j]->GetVel();
                v.y = 0.0f;
                tm = HSD_PadCopyStatus[(u8)j].nml_stickX;
                spd = PSVECMag(&v);
                sprintf(bp, "%dP Lap=%1d 進行=%3d チャージ=%3d%% 速度=%3d Stick= %f", j + 1, GetKirbyMgr()->players[j]->GetLap(), (s32)toUnit(unitM(), GetKirbyMgr()->players[j]->GetRouteDist()), (s32)toUnit(unitPercent(), GetKirbyMgr()->players[j]->GetCharge()),
                    (s32)(60.0f * (3600.0f * spd) / 1000.0f), tm);
                FontLayout_Print(&t, &col, bp);
            }
        }
        t.setPos(0x20, j * 0x12 + 0x20);
        sprintf(buf2, "総距離=%d", (u32)getInstance<Route>()->length);
        FontLayout_Print(&t, &col, buf2);
                s32 dy;
        for (a = 0, dy = 0; a < lapFrames.size; a++, dy += 0x18) {
            if (0.0f != (f32)lapFrames.data[a]) {
                sprintf(buf3, "%6.2f", (f32)lapFrames.data[a] / 60.0f);
                y = dy + 0xfa;
                col.scale = 1.0f;
                setCol(&col, 0, 0, 0, 0xff);
    for (n = 0; n < 8; n++) {
        f32 ang = 3.1415927f * (2.0f * (f32)n) / 8.0f;
        t.setPos((s32)(2.0f * std::cosf_(ang) + 0x20), (s32)(2.0f * std::sinf_(ang) + y));
        FontLayout_Print(&t, &col, buf3);
    }
                setCol(&col, 0xff, 0xff, 0xff, 0xff);
                t.setPos(0x20, y);
                FontLayout_Print(&t, &col, buf3);
            }
        }
        if (bestLapFrames != 0xFFFFFFFF) {
            sprintf(buf3, "%6.2f", (f32)bestLapFrames / 60.0f);
            setCol(&col, 0, 0, 0, 0xff);
    for (n = 0; n < 8; n++) {
        f32 ang = 3.1415927f * (2.0f * (f32)n) / 8.0f;
        t.setPos((s32)(2.0f * std::cosf_(ang) + 0x8c), (s32)(2.0f * std::sinf_(ang) + 0x1a4));
        FontLayout_Print(&t, &col, buf3);
    }
            setCol(&col, 0, 0xff, 0xff, 0xff);
            t.setPos(0x8c, 0x1a4);
            FontLayout_Print(&t, &col, buf3);
        }
    }
    {
        GameMenu* c = menu.get();
        if (c->open && c->visible) {
            c->winMgr.Draw();
        }
    }
    if (menu.get()->info.perfMeter.plain.on != 0) {
        FL_DrawPerfMeter(&PerfMeter());
    }
    if (menu.get()->info.grid.plain.on != 0) {
        DebugGrid().Draw();
    }
    HSD_StateInvalidate(-1);
    HSD_EndRender();
}
#define WGF (*(volatile f32*)0xCC008000)

static inline void pos3(f32 x, f32 y, f32 z) { WGF = x; WGF = y; WGF = z; }
static inline void setCol(u8 r, u8 g, u8 b, u8 a) {
    GXColor c;
    c.r = r; c.g = g; c.b = b; c.a = a;
    GXSetTevColor(1, c);
}
static inline Vec operator*(Vec v, f32 s) { PSVECScale(&v, &v, s); return v; }
static inline Kirby* firstPlayer() { return GetKirbyMgr()->players[0].get(); }
static inline const Vec* getPos() { return &firstPlayer()->GetPos(); }
void GameModeTuning::DrawDebugVectors() {
    const Vec* v;
    GameCamera* p;
    Kirby* k;
    f32 a1;
    f32 c1;
    f32 a2;
    f32 b2;
    f32 c2;
    p = getInstance<GameCamera>();
    if (p->setCurrent()) {
        GXSetCurrentMtx(0);
        GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
        GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
        GXSetNumChans(1);
        GXSetNumTexGens(0);
        GXSetNumTevStages(1);
        GXSetTevOrder(0, 0xff, 0x100, 0xff);
        GXSetBlendMode(1, 4, 5, 0);
        GXSetTevColorIn(0, 0xf, 0xf, 0xc, 2);
        GXSetTevColorOp(0, 0, 0, 0, 1, 0);
        GXSetTevAlphaIn(0, 7, 7, 7, 1);
        GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
        GXInvalidateVtxCache();
        GXClearVtxDesc();
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        setCol(0xff, 0, 0, 0xff);
        GXSetLineWidth(0x10, 0);
        GXBegin(0xa8, 0, 2);
        v = getPos();
        pos3(v->x, v->y, v->z);
        {
            Vec e;
            k = firstPlayer();
            v = &k->GetDir();
            e = *getPos() + *v * 5.0f;
            pos3(e.x, e.y, e.z);
        }
        k = firstPlayer();
        v = &k->GetVel();
        a1 = v->x; c1 = v->z;
        setCol(0, 0, 0xff, 0xff);
        GXSetLineWidth(0x10, 0);
        GXBegin(0xa8, 0, 2);
        v = getPos();
        pos3(v->x, v->y, v->z);
        {
            Vec e = *getPos() + Vec(a1, 0.0f, c1) * 10.0f;
            pos3(e.x, e.y, e.z);
        }
        k = firstPlayer();
        v = &k->fn_GetGroundNormal();
        a2 = v->x; b2 = v->y; c2 = v->z;
        setCol(0, 0xff, 0xff, 0xff);
        GXSetLineWidth(0x10, 0);
        GXBegin(0xa8, 0, 2);
        v = getPos();
        pos3(v->x, v->y, v->z);
        {
            Vec e = *getPos() + Vec(a2, b2, c2) * 10.0f;
            pos3(e.x, e.y, e.z);
        }
        p = getInstance<GameCamera>();
        p->endCurrent();
    }
}
