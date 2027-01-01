#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/state.h"
#include "game/lbaudio.h"
#include "dolphin/gxcolor.h"
#include "game/a2d_color.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_kirbydisp.h"
#include "game/a2d_base.h"
#include "game/a2d_stardust.h"
#include "game/a2d_rumble.h"
#include "game/a2d_gameeffect.h"
#include "game/a2d_raceinfo.h"
extern "C" {
#include "sysdolphin/baselib/initialize.h"
}

/* the records of the classes these inlines cast to follow each other here in this order */
inline CommicSign* FirstCommicSign() { return dynamic_cast<CommicSign*>(ObjCollect<CommicSign>::head); }
inline GameScript* FirstGameScript() { return dynamic_cast<GameScript*>(ObjCollect<GameScript>::head); }
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_stardustloops.h"
#include "game/a2d_kirbymgr.h"
inline KirbyMgr* GetKirbyMgr() { return dynamic_cast<KirbyMgr*>(Singleton<KirbyMgr>::instance); }
#include "game/a2d_kirby.h"
#include "game/a2d_kirbyfull.h"
#include "game/a2d_gameobj.h"
#include "game/a2d_controlpolicy.h"
#include "game/a2d_wipeeffect.h"
#include "game/a2d_postdraw.h"
#include "game/a2d_blur.h"
#include "game/a2d_grindrail.h"

/* draws the comic signs, unless their parameter file turns them off */
static void DrawCommicSigns(CommicSignContainer* c)
{
    f32 v = CommicSign_GetParam()->disable;
    if (!v && HSD_CObjSetCurrent((HSD_CObj*)c->cobj)) {
        CommicSign* g;
        for (g = FirstCommicSign(); g != NULL; g = g->nextT()) {
            if (g->visible != 0) {
                HSD_JObjDispAll(g->jobj_, 0, 1, 0);
                HSD_JObjDispAll(g->jobj_, 0, 4, 0);
                HSD_JObjDispAll(g->jobj_, 0, 2, 0);
            }
        }
        HSD_CObjEndCurrent();
    }
}

static inline void UpdateGameScripts()
{
    GameScript* g;
    for (g = FirstGameScript(); g != NULL; g = g->nextT()) {
        GameScript_Update(g);
    }
}

/* the demo race (GameModeMgr's ctor builds it for RaceInfo mode 3): four CPU riders */
GameModeDemo::GameModeDemo(GameModeOperate_Component* g) : GameModeOperate(g), demoFrame(0)
{
    u32 i;
    u32 levels[4] = { 2, 3, 3, 4 };
    for (i = 0; i < 4; i++) {
        if (GetKirbyMgr()->players[i].get() != NULL) {
            game->controlPolicy[i] = kar::auto_ptr<Kirby::ControlPolicy>(new CpuControl(GetKirbyMgr()->players[i].get(), levels[i]));
            GetKirbyMgr()->players[i]->policy = game->controlPolicy[i].get();
            SoundPlayer_SetChannelMode(&game->soundPlayer, i, 1);
        }
    }
    getInstance<RumbleMgr>()->setEnabled(false);
    getInstance<GameCameraStd>()->var_look_ahead = 1;
    {
        GXColor from = { 0, 0, 0, 0xFF };
        GXColor to = { 0, 0, 0, 0 };
        game->colorFade.Start(from, to, 0x28, 0);
    }
}

/* ends after RaceInfo::demoFrames frames (fading out 0x28 before) or on a button press */
bool GameModeDemo::Update()
{
    KirbyMgr_Update(GetKirbyMgr(), 0);
    getInstance<Stardust>()->Update();
    game->collSphereMgr.Update();
    game->shadowMgr.Update();
    UpdateGameScripts();
    game->soundPlayer.Update();
    game->colorFade.Update();
    Course_Update(GetCourse());
    getInstance<GameCamera>()->anim();
    game->gameEffect.UpdateAllEffects();
    RumbleMgr_Update(&game->rumbleMgr);
    demoFrame++;
    if (demoFrame == game->arg->info->setting.demoFrames - 0x28) {
        GXColor from = { 0, 0, 0, 0 };
        GXColor to = { 0, 0, 0, 0xFF };
        game->colorFade.Start(from, to, 0x28, 0);
    }
    if (demoFrame > game->arg->info->setting.demoFrames) {
        game->mgr->Finish(0x200);
        return 1;
    }
    if ((HSD_PadCopyStatus[0].trigger & 0x1100) ||
        (HSD_PadCopyStatus[1].trigger & 0x1100) ||
        (HSD_PadCopyStatus[2].trigger & 0x1100) ||
        (HSD_PadCopyStatus[3].trigger & 0x1100)) {
        lbaudio_PlayKetteiSFX();
        game->mgr->Finish(0x100);
        return 1;
    }
    return 0;
}

void GameModeDemo::Draw()
{
    s32 i;
    s32 j;
    Kirby* e;
    GameEffect* m;

    HSD_SetZSortMode(1, 0);
    HSD_StartRender(3);
    getInstance<GameEffect>()->lantern->RenderImage();
    HSD_EndRender();
    HSD_StartRender(0);
    if (getInstance<GameCamera>()->setCurrent()) {
        Course_Draw(GetCourse());
        getInstance<GameCamera>()->endCurrent();
    }
    m = getInstance<GameEffect>();
    m->lantern->Draw();
    PostDrawEffectContainer_Draw(m->postDraw.get(), 1);
    m->mapFade->DrawAll();
    if (getInstance<GameCamera>()->setCurrent()) {
        EffectSlideBlurMgr_RenderAllObjects(getInstance<GameEffect>()->slideBlur.get());
        getInstance<GameCamera>()->endCurrent();
    }
    Course_SetupKirbyLights(GetCourse());
    GetKirbyMgr()->display_mgr.CaptureScreen();
    for (i = 0; i < 4; i++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            e = GetKirbyMgr()->players[i].ptr;
            if (e != NULL) {
                KirbyDisplay_SetupDrawAnimModel(&e->work.display);
                e->state->DrawAnimModel();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    for (j = 0; j < 4; j++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            e = GetKirbyMgr()->players[j].ptr;
            if (e != NULL) {
                KirbyDisplay_SetupDraw(&e->work.display);
                e->state->Draw();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    for (j = 0; j < 4; j++) {
        if (getInstance<GameCamera>()->setCurrent()) {
            e = GetKirbyMgr()->players[j].ptr;
            if (e != NULL && !e->state->IsArrowOff()) {
                KirbyDisplay_SetupDrawArrow(&e->work.display);
                e->state->DrawArrow();
            }
            getInstance<GameCamera>()->endCurrent();
        }
    }
    KirbyDisplayMgr_ResetRefract(&GetKirbyMgr()->display_mgr);
    if (getInstance<GameCamera>()->setCurrent()) {
        KirbyMgr_Draw(GetKirbyMgr());
        SimpleShadowMgr_Draw(&game->shadowMgr);
        getInstance<GameCamera>()->endCurrent();
    }
    if (getInstance<GameCamera>()->setCurrent()) {
        getInstance<Stardust>()->Draw();
        getInstance<GameCamera>()->endCurrent();
    }
    GameEffect_Draw(&game->gameEffect);
    DrawCommicSigns(getInstance<GameEffect>()->commicSign.get());
    game->colorFade.Draw();
    WipeEffectContainer_Draw(getInstance<GameEffect>()->wipe.get());
    HSD_StateInvalidate(-1);
    HSD_EndRender();
}
