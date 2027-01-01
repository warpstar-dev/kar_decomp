#ifndef _GAME_A2D_GAMEOBJDTORS_H_
#define _GAME_A2D_GAMEOBJDTORS_H_

/*
 * The inline members that the game object's file (game/a2d_gamemodeoperate.cpp) is the first to need: the dtors of the managers, the Kirby, their
 * effects and the race HUD, and the slots only their tables name.
 */

#include "game/a2d_kirbyfull.h"
#include "game/a2d_kirbymgr.h"
#include "game/a2d_kirbyjointanim.h"
#include "game/a2d_refract.h"
#include "game/a2d_kurakko.h"
#include "game/a2d_gameobj.h"
#include "game/a2d_game_lib.h"
#include "game/lbaudio.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/jobj.h"

extern "C" {
void FL_ImageFree(HSD_ImageDesc* desc);
void FL_Obj_Release(struct HSD_Obj* obj);
void HSD_TObjRemoveAll(HSD_TObj* tobj);
void HSD_JObjUnref(HSD_JObj* jobj);
void hsdDelete(void* o);
void psKillAllParticle(void);
void psKillAllGenerator(void);
void psRemoveGenerator(void);
void psRemoveParticle(void);
void psRemoveAppSRT(void);
void HSD_PadRumbleOffN(u8 no);
}

/* drops one reference to an HSD object and deletes it with the last */
#include "game/fl_cobj_inl.h"

/* the unit powers (game/a2d_math.h): the first file that uses UnitPow<0> and UnitPow<1> */
template <int N>
f32 UnitPow(f32 x)
{
    return UnitPower<N>::of(x);
}

/* the step to the next live object of a class (game/a2d_effectlists.h and the others have the first) */
struct LiveObjects {
    static PostDrawEffect* next(ObjCollect<PostDrawEffect>* o) { return o->nextT(); }
    static EffectLantern* next(ObjCollect<EffectLantern>* o) { return o->nextT(); }
    static CommicSign* next(ObjCollect<CommicSign>* o) { return o->nextT(); }
    static GameScript* next(ObjCollect<GameScript>* o) { return o->nextT(); }
    static ItemMgr::Item* next(ObjCollect<ItemMgr::Item>* o) { return o->nextT(); }
    static ModelEffectRipple* next(ObjCollect<ModelEffectRipple>* o) { return o->nextT(); }
    static EffectMapFade* next(ObjCollect<EffectMapFade>* o) { return o->nextT(); }
    static GrenadeMgr::Grenade* next(ObjCollect<GrenadeMgr::Grenade>* o) { return o->nextT(); }
    static KirbyHandle* next(ObjCollect<KirbyHandle>* o) { return o->nextT(); }
    static MineMgr::Mine* next(ObjCollect<MineMgr::Mine>* o) { return o->nextT(); }
    static EmberMgr::Ember* next(ObjCollect<EmberMgr::Ember>* o) { return o->nextT(); }
    static SmokeMgr::Smoke* next(ObjCollect<SmokeMgr::Smoke>* o) { return o->nextT(); }
    static MissileMgr::Missile* next(ObjCollect<MissileMgr::Missile>* o) { return o->nextT(); }
    static KurakkoMgr::Kurakko* next(ObjCollect<KurakkoMgr::Kurakko>* o) { return o->nextT(); }
    static ItemMgr::Item* prev(ObjCollect<ItemMgr::Item>* o) { return o->prevT(); }
};

/* the camera wrapper */

/* the effects */
inline EffectHandle::~EffectHandle() { EffectHandle_Stop(this, 0); }
inline SpraySubMgr::~SpraySubMgr() {}
inline ModelEffect::~ModelEffect()
{
    HSD_JObjUnref(jobj_);
    jobj_ = 0;
}
inline ModelEffectRipple::~ModelEffectRipple() {}
inline PostDrawEffect::~PostDrawEffect() {}
inline EffectLantern::~EffectLantern()
{
    if (jobj != NULL) {
        HSD_JObjUnref(jobj);
        jobj = 0;
    }
}
inline CommicSign::~CommicSign()
{
    HSD_JObjUnref(jobj_);
    jobj_ = 0;
}
inline WipeEffect::~WipeEffect() {}
inline GameScript::~GameScript() {}
inline KirbyDisplay::~KirbyDisplay() {}
inline SimpleShadowMgr::Shadow::~Shadow() {}

/* the effect containers and the GameEffect */
inline ModelEffectContainer::~ModelEffectContainer() {}
inline PostDrawEffectContainer::~PostDrawEffectContainer() { FL_Obj_Release((HSD_Obj*)orthoCObj); }
inline WipeEffectContainer::~WipeEffectContainer()
{
    FL_Obj_Release((HSD_Obj*)orthoCObj);
    objUnref((HSD_Obj*)lobj);
    objUnref((HSD_Obj*)cobj);
    HSD_JObjUnref(jobj_);
}
inline EffectLanternContainer::~EffectLanternContainer()
{
    FL_Obj_Release((HSD_Obj*)orthoCObj);
    FL_ImageFree(&image);
}
inline EffectSlideBlurMgr::~EffectSlideBlurMgr() {}
inline EffectMapFadeContainer::~EffectMapFadeContainer() { FL_Obj_Release((HSD_Obj*)orthoCObj); }
inline CommicSignContainer::~CommicSignContainer() { objUnref(&cobj->parent); }
inline GameEffect::~GameEffect()
{
    FL_Obj_Release((HSD_Obj*)orthoCObj);
    FL_ImageFree(&efbImage);
    FL_ImageFree(&var_image);
    psKillAllParticle();
    psKillAllGenerator();
    Singleton<GameEffect>::instance = 0;
}
inline GameEffect::Memento::Memento(char* courseFile) : common(0), course(0)
{
    lbArchive_LoadGameFile(&common, "A2EfCom.dat");
    lbArchive_LoadGameFile(&course, courseFile);
    GameEffect_Memento_Init(this);
    courseFileName = courseFile;
}
inline GameEffect::Memento::~Memento()
{
    if (course != NULL)
        lbArchive_FreeArchive(course);
    if (common != NULL)
        lbArchive_FreeArchive(common);
    psRemoveGenerator();
    psRemoveParticle();
    psRemoveAppSRT();
}

/* the Kirby */
inline FL_JObjAnimSubTreeFind::~FL_JObjAnimSubTreeFind() {}
inline KirbyJointAnim::~KirbyJointAnim()
{
    if (--KirbyJointAnim_Count == 0) {
        delete KirbyJointAnim_SharedMap;
    }
}
inline KirbyHandle::~KirbyHandle() {}
inline Stardust::Absorber::~Absorber() {}
inline ItemMgr::Absorber::~Absorber() {}

/* the elements of the managers' lists */
inline ChickMgr::Chick::~Chick() {}
inline CpuObstacleMgr::CpuObstacle::~CpuObstacle() {}
inline ItemMgr::Item* ItemMgr::Item::GetPrev() const { return dynamic_cast<Item*>(ObjCollect<ItemMgr::Item>::prev); }
inline ItemMgr::Item* ItemMgr::Item::GetNext() const { return dynamic_cast<Item*>(ObjCollect<ItemMgr::Item>::next); }
inline void ItemMgr::Item::OnCourseHit(SegmentQuery* q)
{
    if (landed == 0) {
        bool b = lbaudio_IsTrackHandlePlaying(GetItemMgr()->sound.track);
        if (!b)
            SoundHandle_Play(&GetItemMgr()->sound, SFX_a2d_it_tyak, 0);
        landed = 1;
    }
}
inline void ItemMgr::Item::OnSphereHit(CollSphere* o)
{
    if (PSVECMag(&o->velocity) > 0.1f) {
        bool b = lbaudio_IsTrackHandlePlaying(GetItemMgr()->sound.track);
        if (!b)
            SoundHandle_Play(&GetItemMgr()->sound, SFX_a2d_it_haziki, 0);
    }
}
inline ItemMgr::Item::~Item() {}
inline EmberMgr::Ember::~Ember() {}
inline SmokeMgr::Smoke* SmokeMgr::Smoke::GetNext() const { return dynamic_cast<Smoke*>(ObjCollect<SmokeMgr::Smoke>::next); }
inline u8 SmokeMgr::Smoke::HitsWater() { return false; }
inline SmokeMgr::Smoke::~Smoke() {}
inline GrenadeMgr::Grenade::~Grenade()
{
    u32 t;
    KirbyHandle* p;

    for (p = FirstKirbyHandle(); p != NULL; p = p->nextT()) {
        t = explode.owner;
        u32 player = p->GetPlayer();
        if (player == t && p->IsHumanControlled()) {
            t = explode.hitCount;
            GetGrenadeMgr()->hitTotal += t;
            break;
        }
    }
}
inline KurakkoMgr::Kurakko* KurakkoMgr::Kurakko::GetNext() const { return dynamic_cast<Kurakko*>(ObjCollect<KurakkoMgr::Kurakko>::next); }
inline EffectorBurn::~EffectorBurn() {}

/* the managers */
inline EnemyMgr::~EnemyMgr() {}
inline ItemBall::~ItemBall() {}
inline GrenadeMgr::~GrenadeMgr() {}
inline MineMgr::~MineMgr() {}
inline EmberMgr::~EmberMgr() {}
inline SmokeMgr::~SmokeMgr() {}
inline MissileMgr::~MissileMgr() {}
inline KurakkoMgr::~KurakkoMgr() {}
inline ChickMgr::~ChickMgr() {}
inline CpuObstacleMgr::CpuObstacleMgr() {}
inline CpuObstacleMgr::~CpuObstacleMgr() {}
inline KirbyEffector::~KirbyEffector() {}
inline KirbyMgr::~KirbyMgr() {}

/* the rest of the game object */
inline Quake::~Quake() {}
inline AutoRepeat::AutoRepeat() {}
inline AutoRepeat::~AutoRepeat() {}
inline CourseFactory::~CourseFactory() {}
inline CollSphereMgr::~CollSphereMgr() {}
inline GameScriptMgr::~GameScriptMgr() {}
inline RumbleInfo::~RumbleInfo() {}
inline RumbleMgr::~RumbleMgr()
{
    setEnabled(false);
}
inline ColorFadeObj::~ColorFadeObj()
{
    var_currentColorFade = 0;
    FL_ImageFree(&image);
    FL_Obj_Release((HSD_Obj*)orthoCObj);
}
inline CurveRumbleHandle::~CurveRumbleHandle() {}
inline GhostPlayer::~GhostPlayer() {}

/* the textures of the shadows and the stars, by name from an archive of textures */
template <class Base>
class FL_TextureArchive {
public:
    FL_TextureArchive(ArcHdr* data) : arc(data) {}
    Base* load(char* name);
    Base* create(void* image, s32 width, s32 height, u32 fmt);
    Base* createCI(u8* image, s32 width, s32 height, s32 fmt, s32 tlutFmt);

    ArcHdr* arc;
};

template <class Base>
Base* FL_TextureArchive<Base>::load(char* name)
{
    s32 width, height, fmt, ciFmt, tlutFmt;
    u8* image = FL_ArchiveFindTexture(&arc, name, &width, &height, &fmt, &ciFmt, &tlutFmt);
    if (fmt != -1)
        return create(image, width, height, fmt);
    else
        return createCI(image, width, height, ciFmt, tlutFmt);
}
template <class Base>
Base* FL_TextureArchive<Base>::createCI(u8* image, s32 width, s32 height, s32 fmt, s32 tlutFmt)
{
    u8* tlut = image + width * height;
    if (fmt == GX_TF_C4) {
        switch (tlutFmt) {
        case 0: return new FL_Texture<Base, TexCIFormat<GX_TF_C4, 0> >(width, height, TexCIFormat<GX_TF_C4, 0>(image, tlut));
        case 1: return new FL_Texture<Base, TexCIFormat<GX_TF_C4, 1> >(width, height, TexCIFormat<GX_TF_C4, 1>(image, tlut));
        case 2: return new FL_Texture<Base, TexCIFormat<GX_TF_C4, 2> >(width, height, TexCIFormat<GX_TF_C4, 2>(image, tlut));
        }
    } else if (fmt == GX_TF_C8) {
        switch (tlutFmt) {
        case 0: return new FL_Texture<Base, TexCIFormat<GX_TF_C8, 0> >(width, height, TexCIFormat<GX_TF_C8, 0>(image, tlut));
        case 1: return new FL_Texture<Base, TexCIFormat<GX_TF_C8, 1> >(width, height, TexCIFormat<GX_TF_C8, 1>(image, tlut));
        case 2: return new FL_Texture<Base, TexCIFormat<GX_TF_C8, 2> >(width, height, TexCIFormat<GX_TF_C8, 2>(image, tlut));
        }
    }
    return 0;
}
template <class Base>
Base* FL_TextureArchive<Base>::create(void* image, s32 width, s32 height, u32 fmt)
{
    switch (fmt) {
    case GX_TF_I4: return new FL_Texture<Base, TexFormat<GX_TF_I4> >(width, height, image);
    case GX_TF_I8: return new FL_Texture<Base, TexFormat<GX_TF_I8> >(width, height, image);
    case GX_TF_IA4: return new FL_Texture<Base, TexFormat<GX_TF_IA4> >(width, height, image);
    case GX_TF_IA8: return new FL_Texture<Base, TexFormat<GX_TF_IA8> >(width, height, image);
    case GX_TF_RGB565: return new FL_Texture<Base, TexFormat<GX_TF_RGB565> >(width, height, image);
    case GX_TF_RGB5A3: return new FL_Texture<Base, TexFormat<GX_TF_RGB5A3> >(width, height, image);
    case GX_TF_RGBA8: return new FL_Texture<Base, TexFormat<GX_TF_RGBA8> >(width, height, image);
    case GX_TF_CMPR: return new FL_Texture<Base, TexFormat<GX_TF_CMPR> >(width, height, image);
    default:
        return 0;
    }
}
inline SimpleShadowMgr::~SimpleShadowMgr() {}
inline Stardust::Stardust(ArcHdr* arc) : enabled(1)
{
    texture = kar::auto_ptr<Texture>(FL_TextureArchive<Texture>(arc).load("star"));
}
inline SimpleShadowMgr::SimpleShadowMgr(ArcHdr* arc)
{
    texture = kar::auto_ptr<Texture>(FL_TextureArchive<Texture>(arc).load("shadow"));
}
inline Stardust::~Stardust() {}

#endif
