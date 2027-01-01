#include "types.h"
#include "game/heap.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/os.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/controller.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_selectmode.h"
#include "game/a2d_gameobj.h"
#include "game/a2d_rumblemgr.h"
#include "game/a2d_stardust.h"
#include "game/a2d_kirbyfull.h"
#include "game/fl_dvd.h"
#include "game/lbaudio.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_game_lib.h"
#include "game/gmglobal.h"
#include "game/a2d_toprideclear.h"
#include "game/a2d_objlist.h"
#include "game/a2d_rumble.h"
static f32 at(f32 a, f32 b, f32 t) { return FL_Lerp(a, b, t); }
#include "game/a2d_bg1000.h"
#include "game/a2d_bg4000.h"
#include "game/a2d_bg0000.h"
#include "game/a2d_bga000.h"
#include "game/a2d_kurakko.h"
extern "C" RaceInfo var_defaultRaceInfo = {
    { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0, 0, { 0 }, 0, 0, 0, { 0 } },
    { 0, 0, 1, 0, 0, 5, 1,        /* mode .. x3E: 5 laps */
    0, 0, 1, 1, 1, 1, 0, 0,     /* itemAmount .. cameraAngle */
    0, 0, 1, 1, 1,              /* x48 .. lanternOn */
    1, 0, { 0 }, 1000, 0, { 0 },
    {
        { 0, 0, 0, 2, 0, 0, 0, 0, 0 },
        { 1, 1, 0, 2, 0, 1, 1, 0, 0 },
        { 1, 2, 0, 2, 0, 2, 2, 0, 0 },
        { 1, 3, 0, 2, 0, 3, 3, 0, 0 },
    } },
};
bool Stardust::Particle::isDead() { return life <= F4(0.0f); }
struct Race2D;
/* the instance words of a manager list's two pools: the node pool, and the value allocator's, which is never made */
#define LIST_POOLS(T, N)                                                                                    \
    template <> NodePool<ObjList<T, N>::node, N>* NodePool<ObjList<T, N>::node, N>::instance;               \
    template <> NodePool<T, N>* NodePool<T, N>::instance;
extern "C" {
/* the main heap and the Race2D object */
u8* var_mainHeapArena; /* the 0x500000-byte arena the heap below manages */
Heap* var_mainHeap;
Race2D* Race2D_instance; /* the one instance (Race2D_Init) */
/* the node pools of the managers' object lists, two words per list (MgrObjList buf8 / buf0; cleared when the pool is deleted) */
LIST_POOLS(BGA000::Hahen, 24)
LIST_POOLS(BG4000::Bomb, 32)
LIST_POOLS(BG1000::Bomb, 32)
LIST_POOLS(BG0000::Bomb, 32)
LIST_POOLS(CpuObstacleMgr::CpuObstacle, 32)
LIST_POOLS(ChickMgr::Chick, 6)
LIST_POOLS(KurakkoMgr::Kurakko, 4)
LIST_POOLS(MissileMgr::Missile, 64)
LIST_POOLS(SmokeMgr::Smoke, 64)
LIST_POOLS(EmberMgr::Ember, 64)
LIST_POOLS(MineMgr::Mine, 32)
LIST_POOLS(GrenadeMgr::Grenade, 64)
LIST_POOLS(ItemMgr::Item, 80)
LIST_POOLS(Stardust::Particle, 128)
/* ObjCollect<T>'s static members: the list of the live objects of each class */
template <> u32 ObjCollect<BurnMgr::Sphere>::count;
template <> ObjCollect<BurnMgr::Sphere>* ObjCollect<BurnMgr::Sphere>::head;
template <> ObjCollect<BurnMgr::Sphere>* ObjCollect<BurnMgr::Sphere>::tail;
template <> u32 ObjCollect<CpuObstacleMgr::CpuObstacle>::count;
template <> ObjCollect<CpuObstacleMgr::CpuObstacle>* ObjCollect<CpuObstacleMgr::CpuObstacle>::head;
template <> ObjCollect<CpuObstacleMgr::CpuObstacle>* ObjCollect<CpuObstacleMgr::CpuObstacle>::tail;
template <> u32 ObjCollect<ChickMgr::Chick>::count;
template <> ObjCollect<ChickMgr::Chick>* ObjCollect<ChickMgr::Chick>::head;
template <> ObjCollect<ChickMgr::Chick>* ObjCollect<ChickMgr::Chick>::tail;
template <> u32 ObjCollect<KurakkoMgr::Kurakko>::count;
template <> ObjCollect<KurakkoMgr::Kurakko>* ObjCollect<KurakkoMgr::Kurakko>::head;
template <> ObjCollect<KurakkoMgr::Kurakko>* ObjCollect<KurakkoMgr::Kurakko>::tail;
template <> u32 ObjCollect<MissileMgr::Missile>::count;
template <> ObjCollect<MissileMgr::Missile>* ObjCollect<MissileMgr::Missile>::head;
template <> ObjCollect<MissileMgr::Missile>* ObjCollect<MissileMgr::Missile>::tail;
template <> u32 ObjCollect<SmokeMgr::Smoke>::count;
template <> ObjCollect<SmokeMgr::Smoke>* ObjCollect<SmokeMgr::Smoke>::head;
template <> ObjCollect<SmokeMgr::Smoke>* ObjCollect<SmokeMgr::Smoke>::tail;
template <> u32 ObjCollect<EmberMgr::Ember>::count;
template <> ObjCollect<EmberMgr::Ember>* ObjCollect<EmberMgr::Ember>::head;
template <> ObjCollect<EmberMgr::Ember>* ObjCollect<EmberMgr::Ember>::tail;
template <> u32 ObjCollect<MineMgr::Mine>::count;
template <> ObjCollect<MineMgr::Mine>* ObjCollect<MineMgr::Mine>::head;
template <> ObjCollect<MineMgr::Mine>* ObjCollect<MineMgr::Mine>::tail;
template <> u32 ObjCollect<GrenadeMgr::Grenade>::count;
template <> ObjCollect<GrenadeMgr::Grenade>* ObjCollect<GrenadeMgr::Grenade>::head;
template <> ObjCollect<GrenadeMgr::Grenade>* ObjCollect<GrenadeMgr::Grenade>::tail;
template <> u32 ObjCollect<KirbyEffector::Effector>::count;
template <> ObjCollect<KirbyEffector::Effector>* ObjCollect<KirbyEffector::Effector>::head;
template <> ObjCollect<KirbyEffector::Effector>* ObjCollect<KirbyEffector::Effector>::tail;
template <> u32 ObjCollect<EffectMapFade>::count;
template <> ObjCollect<EffectMapFade>* ObjCollect<EffectMapFade>::head;
template <> ObjCollect<EffectMapFade>* ObjCollect<EffectMapFade>::tail;
template <> u32 ObjCollect<SlideBlur>::count;
template <> ObjCollect<SlideBlur>* ObjCollect<SlideBlur>::head;
template <> ObjCollect<SlideBlur>* ObjCollect<SlideBlur>::tail;
template <> u32 ObjCollect<WipeEffect>::count;
template <> ObjCollect<WipeEffect>* ObjCollect<WipeEffect>::head;
template <> ObjCollect<WipeEffect>* ObjCollect<WipeEffect>::tail;
template <> u32 ObjCollect<ModelEffectRipple>::count;
template <> ObjCollect<ModelEffectRipple>* ObjCollect<ModelEffectRipple>::head;
template <> ObjCollect<ModelEffectRipple>* ObjCollect<ModelEffectRipple>::tail;
template <> u32 ObjCollect<ModelEffect>::count;
template <> ObjCollect<ModelEffect>* ObjCollect<ModelEffect>::head;
template <> ObjCollect<ModelEffect>* ObjCollect<ModelEffect>::tail;
template <> u32 ObjCollect<ItemMgr::Item>::count;
template <> ObjCollect<ItemMgr::Item>* ObjCollect<ItemMgr::Item>::head;
template <> ObjCollect<ItemMgr::Item>* ObjCollect<ItemMgr::Item>::tail;
template <> u32 ObjCollect<ItemMgr::Absorber>::count;
template <> ObjCollect<ItemMgr::Absorber>* ObjCollect<ItemMgr::Absorber>::head;
template <> ObjCollect<ItemMgr::Absorber>* ObjCollect<ItemMgr::Absorber>::tail;
template <> u32 ObjCollect<CollSphere>::count;
template <> ObjCollect<CollSphere>* ObjCollect<CollSphere>::head;
template <> ObjCollect<CollSphere>* ObjCollect<CollSphere>::tail;
template <> u32 ObjCollect<SimpleShadowMgr::Shadow>::count;
template <> ObjCollect<SimpleShadowMgr::Shadow>* ObjCollect<SimpleShadowMgr::Shadow>::head;
template <> ObjCollect<SimpleShadowMgr::Shadow>* ObjCollect<SimpleShadowMgr::Shadow>::tail;
template <> u32 ObjCollect<Stardust::Absorber>::count;
template <> ObjCollect<Stardust::Absorber>* ObjCollect<Stardust::Absorber>::head;
template <> ObjCollect<Stardust::Absorber>* ObjCollect<Stardust::Absorber>::tail;
}
template <> u32 ObjCollect<Window::Handle>::count;
template <> ObjCollect<Window::Handle>* ObjCollect<Window::Handle>::head;
template <> ObjCollect<Window::Handle>* ObjCollect<Window::Handle>::tail;
template <> u32 ObjCollect<Window>::count;
template <> ObjCollect<Window>* ObjCollect<Window>::head;
template <> ObjCollect<Window>* ObjCollect<Window>::tail;
extern "C" {
template <> u32 ObjCollect<KirbyHandle>::count;
template <> ObjCollect<KirbyHandle>* ObjCollect<KirbyHandle>::head;
template <> ObjCollect<KirbyHandle>* ObjCollect<KirbyHandle>::tail;
template <> u32 ObjCollect<KirbyDisplay>::count;
template <> ObjCollect<KirbyDisplay>* ObjCollect<KirbyDisplay>::head;
template <> ObjCollect<KirbyDisplay>* ObjCollect<KirbyDisplay>::tail;
template <> u32 ObjCollect<GameScript>::count;
template <> ObjCollect<GameScript>* ObjCollect<GameScript>::head;
template <> ObjCollect<GameScript>* ObjCollect<GameScript>::tail;
template <> u32 ObjCollect<CommicSign>::count;
template <> ObjCollect<CommicSign>* ObjCollect<CommicSign>::head;
template <> ObjCollect<CommicSign>* ObjCollect<CommicSign>::tail;
template <> u32 ObjCollect<EffectLantern>::count;
template <> ObjCollect<EffectLantern>* ObjCollect<EffectLantern>::head;
template <> ObjCollect<EffectLantern>* ObjCollect<EffectLantern>::tail;
template <> u32 ObjCollect<EffectHandle>::count;
template <> ObjCollect<EffectHandle>* ObjCollect<EffectHandle>::head;
template <> ObjCollect<EffectHandle>* ObjCollect<EffectHandle>::tail;
template <> u32 ObjCollect<PostDrawEffect>::count;
template <> ObjCollect<PostDrawEffect>* ObjCollect<PostDrawEffect>::head;
template <> ObjCollect<PostDrawEffect>* ObjCollect<PostDrawEffect>::tail;
template <> u32 ObjCollect<AudienceHandle>::count;
template <> ObjCollect<AudienceHandle>* ObjCollect<AudienceHandle>::head;
template <> ObjCollect<AudienceHandle>* ObjCollect<AudienceHandle>::tail;
template <> u32 ObjCollect<SoundHandle>::count;
template <> ObjCollect<SoundHandle>* ObjCollect<SoundHandle>::head;
template <> ObjCollect<SoundHandle>* ObjCollect<SoundHandle>::tail;
template <> u32 ObjCollect<RumbleMgr::Handle>::count;
template <> ObjCollect<RumbleMgr::Handle>* ObjCollect<RumbleMgr::Handle>::head;
template <> ObjCollect<RumbleMgr::Handle>* ObjCollect<RumbleMgr::Handle>::tail;
struct AutoRepeat;
struct CheckLine;
struct ChickMgr;
struct CollSphereMgr;
struct CommicSignContainer;
struct Course;
struct CourseFactory;
struct CpuObstacleMgr;
struct DashBordContainer;
struct EffectLanternContainer;
struct EffectMapFadeContainer;
struct EffectSlideBlurMgr;
struct EmberMgr;
struct EnemyMgr;
struct GameCamera;
struct GameCameraCloseup;
struct GameCameraFPV;
struct GameCameraFix;
struct GameCameraStd;
struct GameEffect;
struct GameLogo;
struct GameScriptMgr;
struct GameSession;
struct GhostPlayer;
struct GrenadeMgr;
struct ItemBall;
struct ItemMgr;
struct KirbyDisplayMgr;
struct KirbyEffector;
struct KirbyMgr;
struct KurakkoMgr;
struct LavaBombContainer;
struct MineMgr;
struct MissileMgr;
struct ModelEffectContainer;
struct PostDrawEffectContainer;
struct Quake;
struct RefractDisplay;
struct RomFont;
struct Route;
struct RumbleInfo;
struct RumbleMgr;
struct SheetTexMgr;
struct SimpleShadowMgr;
struct SmokeMgr;
struct Stardust;
struct TuningDB;
struct WindowMgr;
struct WipeEffectContainer;
/* Singleton<T>'s static member of every manager: the one object (its ctor stores itself, its dtor clears the word) */
template <> Singleton<LavaBombContainer>* Singleton<LavaBombContainer>::instance;
template <> Singleton<DashBordContainer>* Singleton<DashBordContainer>::instance;
template <> Singleton<TuningDB>* Singleton<TuningDB>::instance;
template <> Singleton<CpuObstacleMgr>* Singleton<CpuObstacleMgr>::instance;
template <> Singleton<GhostPlayer>* Singleton<GhostPlayer>::instance;
template <> Singleton<GameLogo>* Singleton<GameLogo>::instance;
template <> Singleton<KirbyMgr>* Singleton<KirbyMgr>::instance;
template <> Singleton<ChickMgr>* Singleton<ChickMgr>::instance;
template <> Singleton<ItemBall>* Singleton<ItemBall>::instance;
template <> Singleton<KurakkoMgr>* Singleton<KurakkoMgr>::instance;
template <> Singleton<MissileMgr>* Singleton<MissileMgr>::instance;
template <> Singleton<SmokeMgr>* Singleton<SmokeMgr>::instance;
template <> Singleton<EmberMgr>* Singleton<EmberMgr>::instance;
template <> Singleton<MineMgr>* Singleton<MineMgr>::instance;
template <> Singleton<GrenadeMgr>* Singleton<GrenadeMgr>::instance;
template <> Singleton<EnemyMgr>* Singleton<EnemyMgr>::instance;
template <> Singleton<GameCameraFix>* Singleton<GameCameraFix>::instance;
template <> Singleton<GameCameraFPV>* Singleton<GameCameraFPV>::instance;
template <> Singleton<GameCameraCloseup>* Singleton<GameCameraCloseup>::instance;
template <> Singleton<GameCameraStd>* Singleton<GameCameraStd>::instance;
template <> Singleton<GameCamera>* Singleton<GameCamera>::instance;
template <> Singleton<Quake>* Singleton<Quake>::instance;
template <> Singleton<GameSession>* Singleton<GameSession>::instance;
template <> Singleton<RumbleInfo>* Singleton<RumbleInfo>::instance;
template <> Singleton<KirbyEffector>* Singleton<KirbyEffector>::instance;
template <> Singleton<GameEffect>* Singleton<GameEffect>::instance;
template <> Singleton<EffectMapFadeContainer>* Singleton<EffectMapFadeContainer>::instance;
template <> Singleton<EffectSlideBlurMgr>* Singleton<EffectSlideBlurMgr>::instance;
template <> Singleton<WipeEffectContainer>* Singleton<WipeEffectContainer>::instance;
template <> Singleton<ModelEffectContainer>* Singleton<ModelEffectContainer>::instance;
template <> Singleton<ItemMgr>* Singleton<ItemMgr>::instance;
template <> Singleton<CollSphereMgr>* Singleton<CollSphereMgr>::instance;
template <> Singleton<SimpleShadowMgr>* Singleton<SimpleShadowMgr>::instance;
template <> Singleton<Stardust>* Singleton<Stardust>::instance;
template <> Singleton<SheetTexMgr>* Singleton<SheetTexMgr>::instance;
template <> Singleton<WindowMgr>* Singleton<WindowMgr>::instance;
template <> Singleton<RomFont>* Singleton<RomFont>::instance;
template <> Singleton<CourseFactory>* Singleton<CourseFactory>::instance;
template <> Singleton<Route>* Singleton<Route>::instance;
template <> Singleton<Course>* Singleton<Course>::instance;
template <> Singleton<CheckLine>* Singleton<CheckLine>::instance;
template <> Singleton<KirbyDisplayMgr>* Singleton<KirbyDisplayMgr>::instance;
template <> Singleton<GameScriptMgr>* Singleton<GameScriptMgr>::instance;
template <> Singleton<RefractDisplay>* Singleton<RefractDisplay>::instance;
template <> Singleton<CommicSignContainer>* Singleton<CommicSignContainer>::instance;
template <> Singleton<EffectLanternContainer>* Singleton<EffectLanternContainer>::instance;
template <> Singleton<PostDrawEffectContainer>* Singleton<PostDrawEffectContainer>::instance;
template <> Singleton<RumbleMgr>* Singleton<RumbleMgr>::instance;
template <> Singleton<AutoRepeat>* Singleton<AutoRepeat>::instance;
}
static inline ArcHdr* DVDData_GetData(DVDData* file) { while (file->loaded == 0) { } return (ArcHdr*)file->data; }
/* the library's random numbers come from `seed` while it lives */
class RandSeedScope {
public:
    RandSeedScope(u32* seed) { u32* old = HSD_RandSeedPtr; HSD_RandSeedPtr = seed; prev = old; }
    ~RandSeedScope() { HSD_RandSeedPtr = prev; }
    u32* prev;
};
#include "game/a2d_race2d.h"
struct Race2D {
    Race2D(RaceInfo*);
    RomFont font;
    RaceInfo* info; kar::auto_ptr<DVDData> window_file; kar::auto_ptr<SheetTexMgr> sheet_tex; kar::auto_ptr<SelectMode> select_mode; kar::auto_ptr<GameModeMgr> game_mode; T_802B4D10 x18; u32 seed; u32 draw_seed;
};
Race2D::Race2D(RaceInfo* owner) : info(owner), seed((u32)OSGetTime()), draw_seed((u32)OSGetTime() * 2)
{
    RandSeedScope scope(&seed);
    lbaudio_LoadTopRideFiles();
    window_file = kar::auto_ptr<DVDData>(new DVDData("A2Window.dat", 0));
    sheet_tex = kar::auto_ptr<SheetTexMgr>(new SheetTexMgr(DVDData_GetData(window_file.get())));
    if (owner) {
        info->setting.starSlip = 1;
        info->setting.blast = 1;
        game_mode = kar::auto_ptr<GameModeMgr>(new GameModeMgr(info));
    } else {
        select_mode = kar::auto_ptr<SelectMode>(new SelectMode(&var_defaultRaceInfo));
    }
}
extern "C" s32 Race2D_Step(Race2D* self)
{
    RandSeedScope scope(&self->seed);
    if (self->game_mode.get() == 0) {
        if (self->select_mode.get() != 0) {
            if (self->select_mode->Update()) {
                self->select_mode.reset(0);
                if (var_defaultRaceInfo.setting.mode != 5) {
                    self->game_mode = kar::auto_ptr<GameModeMgr>(new GameModeMgr(&var_defaultRaceInfo));
                } else {
                    return 0x100;
                }
            }
        } else {
            return 0x100;
        }
    } else {
        self->game_mode->operate->Update();
        if (self->game_mode->done != 0) {
            s32 ret = self->game_mode->result;
            self->game_mode.reset(0);
            if (self->info != 0) {
                return ret;
            }
            self->select_mode = kar::auto_ptr<SelectMode>(new SelectMode(&var_defaultRaceInfo));
        }
    }
    return 0;
}
extern "C" {
u32 var_mainHeapObj[sizeof(Heap) / sizeof(u32)]; /* the storage of var_mainHeap */
void Race2D_Init(RaceInfo* info)
{
    s32 i;
    s32 size;

    var_mainHeapArena = (u8*)HSD_Alloc(0x500000);
    size = 0x500000;
    for (i = 0; i < size; i++) {
        var_mainHeapArena[i] = 0xFF;
    }
    var_mainHeap = new (var_mainHeapObj) Heap((u32)var_mainHeapArena, (u32)(var_mainHeapArena + 0x500000 - 1));
    Race2D_instance = new Race2D(info);
    if (info == NULL) {
        *RaceInfo_Get() = var_defaultRaceInfo;
    }
}
s32 Race2D_UpdateInstance(void) { return Race2D_Step(Race2D_instance); }
void Race2D_Draw(void)
{
    Race2D* c = Race2D_instance;
    RandSeedScope scope(&c->draw_seed);
    if (c->game_mode.get() == NULL) {
        if (c->select_mode.get() != NULL) {
            c->select_mode->Draw();
        }
    } else {
        c->game_mode->operate->Draw();
    }
}
void Race2D_Term(void)
{
    delete Race2D_instance;
    var_mainHeap->~Heap();
    HSD_Free(var_mainHeapArena);
}
const Vec& Kirby::GetPos() { return work.pos; }
void TopRide_PauseRumble(void)
{
    if (gmGetRaceInfo()->result.var_useRumbleMgr != 0) {
        GetRumbleMgr()->setEnabled(false);
    } else {
        HSD_PadRumblePauseAll();
    }
}
void TopRide_ResumeRumble(void)
{
    if (gmGetRaceInfo()->result.var_useRumbleMgr != 0) {
        GetRumbleMgr()->enabled = 1;
    } else {
        HSD_PadRumbleUnpauseAll();
    }
}
GmTopRideCounters* TopRide_GetCounters(void) {
    return gmGetClearcheckerTopRideCounters();
}
}
