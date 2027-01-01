/*
 * The game object: GameModeOperate::Component::Memento's ctor (the files the game is built from), the game object's ctor and
 * dtor, and the race progress of the leading Kirby. Everything else in the file is the compiler's: this is the first file
 * that destroys the managers, the Kirbys, their effects and the HUD, so the linker keeps its copies of their inline members.
 */
#include "types.h"
#include "dolphin/os.h"
#include "game/a2d_courseperform.h"
#include "msl/NMWException.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/generator.h"
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "msl/stdio.h"
#include "msl/string.h"
#include "msl/stdlib.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "game/lbarchive.h"
#include "game/fl_dvd.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "msl/tree_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/fl_texture.h" /* the compiler puts the members of the class templates out in the reverse order of the templates */
#include "game/colldobjdesc.h"
#include "game/a2d_rumble.h"
#include "game/a2d_raceinfo.h"
#include "game/sfxid.h"
/* the vectors with elements that have a dtor, for the order of their members */
struct GhostPoint;
struct GameCameraTarget;
struct BlurEdge;
typedef char BlurEdge_vector_size[sizeof(__vector_deleter<BlurEdge, false>) == 0xC ? 1 : -1];
typedef char GameCameraTarget_vector_size[sizeof(__vector_deleter<GameCameraTarget, false>) == 0xC ? 1 : -1];
typedef char GhostPoint_vector_size[sizeof(__vector_deleter<GhostPoint, false>) == 0xC ? 1 : -1];
#define COLLECT_SIZE(name, T) typedef char name##_size[sizeof(ObjCollect<T >) == 0xC ? 1 : -1];
/* the lists of live objects: the first uses of the classes; the compiler puts out their members in the reverse order */
struct SoundHandle;
struct AudienceHandle;
struct PostDrawEffect;
struct EffectHandle;
struct EffectLantern;
struct CommicSign;
struct GameScript;
struct KirbyDisplay;
class KirbyHandle;
COLLECT_SIZE(SoundHandle, SoundHandle)
COLLECT_SIZE(AudienceHandle, AudienceHandle)
COLLECT_SIZE(PostDrawEffect, PostDrawEffect)
COLLECT_SIZE(EffectHandle, EffectHandle)
COLLECT_SIZE(EffectLantern, EffectLantern)
COLLECT_SIZE(CommicSign, CommicSign)
COLLECT_SIZE(GameScript, GameScript)
COLLECT_SIZE(KirbyDisplay, KirbyDisplay)
COLLECT_SIZE(KirbyHandle, KirbyHandle)
#include "game/a2d_stardust.h"
#include "game/a2d_base.h"
#include "game/a2d_shadow.h"
struct CollSphere;
struct ModelEffect;
struct ModelEffectRipple;
struct WipeEffect;
struct SlideBlur;
struct EffectMapFade;
COLLECT_SIZE(CollSphere, CollSphere)
COLLECT_SIZE(ItemAbsorber, ItemMgr::Absorber)
COLLECT_SIZE(ModelEffect, ModelEffect)
COLLECT_SIZE(ModelEffectRipple, ModelEffectRipple)
COLLECT_SIZE(WipeEffect, WipeEffect)
COLLECT_SIZE(SlideBlur, SlideBlur)
COLLECT_SIZE(Item, ItemMgr::Item)
COLLECT_SIZE(EffectMapFade, EffectMapFade)
COLLECT_SIZE(Effector, KirbyEffector::Effector)
COLLECT_SIZE(Grenade, GrenadeMgr::Grenade)
COLLECT_SIZE(Mine, MineMgr::Mine)
COLLECT_SIZE(Ember, EmberMgr::Ember)
COLLECT_SIZE(Smoke, SmokeMgr::Smoke)
COLLECT_SIZE(Missile, MissileMgr::Missile)
COLLECT_SIZE(Kurakko, KurakkoMgr::Kurakko)
COLLECT_SIZE(Chick, ChickMgr::Chick)
COLLECT_SIZE(CpuObstacle, CpuObstacleMgr::CpuObstacle)
#include "game/a2d_gamelists.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_gamesession.h"
inline FreeRunResult* AsFreeRunResult(PauseBase* pause) { return dynamic_cast<FreeRunResult*>(pause); }
#include "game/a2d_gamemode.h"
#include "game/mnglobal.h"
#include "game/a2d_autorepeat.h"
/* the textures of the shadows and the stars: the compiler puts out their load() in the reverse order of these */
#define TEXTURE_SIZE(T, F, name, size) typedef char name##_size[sizeof(FL_Texture<T, F >) == size ? 1 : -1];
#define TEXTURE_SIZES(T, n)                                                                                     \
    typedef TexCIFormat<GX_TF_C8, 2> n##CI92; typedef TexCIFormat<GX_TF_C8, 1> n##CI91; typedef TexCIFormat<GX_TF_C8, 0> n##CI90;    \
    typedef TexCIFormat<GX_TF_C4, 2> n##CI82; typedef TexCIFormat<GX_TF_C4, 1> n##CI81; typedef TexCIFormat<GX_TF_C4, 0> n##CI80;    \
    TEXTURE_SIZE(T, TexFormat<GX_TF_I4>, n##_0, 0xC)                                                                   \
    TEXTURE_SIZE(T, TexFormat<GX_TF_I8>, n##_1, 0xC)                                                                   \
    TEXTURE_SIZE(T, TexFormat<GX_TF_IA4>, n##_2, 0xC)                                                                   \
    TEXTURE_SIZE(T, TexFormat<GX_TF_IA8>, n##_3, 0xC)                                                                   \
    TEXTURE_SIZE(T, TexFormat<GX_TF_RGB565>, n##_4, 0xC)                                                                   \
    TEXTURE_SIZE(T, TexFormat<GX_TF_RGB5A3>, n##_5, 0xC)                                                                   \
    TEXTURE_SIZE(T, TexFormat<GX_TF_RGBA8>, n##_6, 0xC)                                                                   \
    TEXTURE_SIZE(T, TexFormat<GX_TF_CMPR>, n##_14, 0xC)                                                                 \
    TEXTURE_SIZE(T, n##CI80, n##_CI_8_0, 0x10)                                                                  \
    TEXTURE_SIZE(T, n##CI81, n##_CI_8_1, 0x10)                                                                  \
    TEXTURE_SIZE(T, n##CI82, n##_CI_8_2, 0x10)                                                                  \
    TEXTURE_SIZE(T, n##CI90, n##_CI_9_0, 0x10)                                                                  \
    TEXTURE_SIZE(T, n##CI91, n##_CI_9_1, 0x10)                                                                  \
    TEXTURE_SIZE(T, n##CI92, n##_CI_9_2, 0x10)
#include "game/a2d_gameobjdtors.h"
#include "game/a2d_kirbymgr.h"
#include "game/a2d_gameobj.h"

GameModeOperate::Component::Memento::Memento(RaceInfo* info) : info(info), seed(OSGetTime())
{
    course = kar::auto_ptr<CourseFactory::Memento>(new CourseFactory::Memento(info));
    kirby = kar::auto_ptr<DVDData>(new DVDData("A2Kirby.dat", 0));
    texture = kar::auto_ptr<DVDData>(new DVDData("A2Texture.dat", 0));
    item = kar::auto_ptr<DVDData>(new DVDData("A2Item.dat", 0));
    infoData = kar::auto_ptr<DVDData>(new DVDData("A2Info.dat", 0));
    effect = kar::auto_ptr<GameEffect::Memento>(new GameEffect::Memento(CourseBgDesc_GetEffectFile(info->setting.course)));
}

/* the file's data, once it is there */
static inline ArcHdr* load(DVDData* file)
{
    while (!file->loaded) {
    }
    return (ArcHdr*)file->data;
}

static inline SceneCameraDesc* nz(SceneCameraDesc* p) { if (!p) p = 0; return p; }

GameModeOperate_Component::GameModeOperate_Component(GameModeOperate::Component::Memento* arg, GameModeMgr* mgr, u8 withSession)
    : mgr(mgr), seed(arg->seed), arg(arg), courseFactory(arg->course.get()), camera(nz(courseFactory.course->scene->cameras)),
      gameEffect(camera.cobj, arg->effect.get()), stardust(load(arg->texture.get())), shadowMgr(load(arg->texture.get())),
      logo(load(arg->infoData.get()), arg->info), ghostPlayer(load(arg->kirby.get()))
{
    u32 i;

    arg->info->result.var_useRumbleMgr = 1;
    camera.policy = &cameraStd;
    switch (arg->info->setting.mode) {
    case 4:
        i = 0;
        break;
    case 0:
        i = 0;
        break;
    case 1:
        i = 1;
        break;
    case 2:
        i = 2;
        break;
    }
    if (withSession && arg->info->setting.mode != 3) {
        session = kar::auto_ptr<GameSession>(new GameSession(i, arg->course->info->setting.course, this->arg->info->setting.lapNum, 0));
    }
    kirbyMgr = kar::auto_ptr<KirbyMgr>(new KirbyMgr(load(arg->kirby.get()), load(arg->texture.get()), load(arg->item.get()), arg->info));
    getInstance<Stardust>()->setEnabled(arg->info->setting.starSlip != 0);
    GetKirbyMgr()->setBlast(arg->info->setting.blast != 0);
    for (i = 0; i < 4; i++) {
        if (arg->info->setting.players[i].kind < 2) {
            KirbyMgr_CreateKirby(kirbyMgr.get(), i);
            GetKirbyMgr()->players[i]->setRadioControl(arg->info->setting.players[i].radioControl == 1);
            if (withSession)
                sessionKirbys[i] = kar::auto_ptr<GameSession::Kirby>(new GameSession::Kirby(GetKirbyMgr()->players[i].get()));
            if (arg->info->setting.mode == 1 || arg->info->setting.mode == 2)
                break;
        }
    }
    Course_Update(GetCourse());
    KirbyMgr_Update(kirbyMgr.get(), 0);
}

GameModeOperate_Component::~GameModeOperate_Component()
{
    RaceInfo* info = RaceInfo_Get();
    info->result.var_useRumbleMgr = 1;
    if (session.get() != NULL) {
        for (u32 i = 0; i < 4; i++) {
            if (GetKirbyMgr()->players[i].get() != NULL)
                fn_GameSession_Kirby_Finalize(sessionKirbys[i].get());
        }
        TopRide_CheckSessionFinalizeObjectives(session.get());
    }
}

static inline const f32& max(const f32& a, const f32& b) { return (a < b) ? b : a; }
static inline const f32& min(const f32& a, const f32& b) { return (b < a) ? b : a; }

/* x^0 inline (the value of UnitPow<0>): the target multiplies by it; a plain 1.0f operand would be folded away */
static inline f32 unitPowZero(void) { return 1.0f; }

extern "C" f32 GameModeOperate_Component_GetRaceProgress(GameModeOperate_Component* self)
{
    f32 best = 0.0f;
    KirbyHandle* it;
    Route* x;

    for (it = FirstKirbyHandle(); it != NULL; it = it->nextT()) {
        f32 t;
        const KirbyScalar& r = it->GetRaceDist();
        t = r.v / (unitPowZero() * (UnitPow<0>(1.0f) * (UnitPow<1>(1.0f) * UnitPow<0>(1.0f))));
        best = max(best, t);
    }
    x = getInstance<Route>();
    best = best / ((f32)self->arg->info->setting.lapNum * x->length);
    best = min(best, 1.0f);
    return best;
}
