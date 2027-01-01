#ifndef _GAME_A2D_SHADOW_H_
#define _GAME_A2D_SHADOW_H_

/*
 * SimpleShadowMgr::Shadow : ObjCollect<SimpleShadowMgr::Shadow> (RTTI:
 * __vt__Q215SimpleShadowMgr6Shadow 804BDD08, slot 0 the dtor __dt__Q215SimpleShadowMgr6ShadowFv, the
 * rest the slots of ObjCollect<SimpleShadowMgr::Shadow>). The drop shadow an item / enemy / missile embeds
 * by value (ItemMgr::Item, GrenadeMgr::Grenade, ...). Layout from the inline ctor its owners expand
 * (GrenadeMgr::Grenade::Grenade, std::list<BGA000::Hahen>::insert, MissileMgr::Missile::Missile: base ctor, own vtable, eight f32 from the TU's pool, three bytes); the
 * ctor is declared here and defined `inline` by the expanding TU (it stores that TU's own pool words). The
 * one reader, SimpleShadowMgr_Shadow_Draw (called for each Shadow by SimpleShadowMgr_Draw), passes (&pos, &normal, scale) to slot 2 of the object at
 * SimpleShadowMgr +4 when visible, placed and onGround are all set.
 * C: SimpleShadowMgr_Shadow.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/objcollect.h"

struct ArcHdr;          /* game/fl_dvd.h */


/* the vectors are the a2d value class Vec (game/kar_vec.h) in the C++ units that have it, else the SDK struct; same layout */
#ifdef _GAME_KAR_VEC_H_
#define SHADOW_VEC Vec
#else
#define SHADOW_VEC Vec3
#endif
#include "game/kar_cpp.h"
#include "game/singleton.h"
extern "C++" {
/* SimpleShadowMgr : Singleton<SimpleShadowMgr> (RTTI __RTTI__15SimpleShadowMgr, vtable __vt__15SimpleShadowMgr): the
 * game mode's shadow manager (GameModeOperate_Component +0x5C0). Its ctor is inlined in game/a2d_gamemodeoperate.cpp's GameModeOperate_Component ctor (defined
 * `inline` there: the "shadow" texture from FL_TextureArchive::load), its dtor is __dt__15SimpleShadowMgrFv. */
struct SimpleShadowMgr : Singleton<SimpleShadowMgr> {
    struct Shadow;
    /* its texture (RTTI __RTTI__Q215SimpleShadowMgr7Texture; FL_Texture's SimpleShadowMgr::Texture family, game/fl_texture.h):
     * the slots as a call-through view */
    class Texture {
    public:
        Texture(u16 width, u16 height) : width_(width), height_(height) {}
        virtual ~Texture() {}
        virtual void load() const = 0;
        virtual void draw(const Vec& pos, const Vec& normal, f32 size) const;  /* a quad across normal */
        virtual u32 width() const { return width_; }
        virtual u32 height() const { return height_; }

        u16 width_;                 /* 0x04 */
        u16 height_;                /* 0x06 */
    };
    kar::auto_ptr<Texture> texture;  /* 0x04 */
    SimpleShadowMgr(ArcHdr* d);
    ~SimpleShadowMgr();
    void Update();                   /* drops every Shadow onto the ground */
};                                  /* 0x08 */
struct SimpleShadowMgr::Shadow : ObjCollect<SimpleShadowMgr::Shadow> {
    SHADOW_VEC pos;         /* 0x0C ctor 0; the position: the owner writes it, SimpleShadowMgr_Shadow_Update drops it
                             * onto the ground below (+ lift) */
    SHADOW_VEC normal;      /* 0x18 ctor (0, 1, 0); the ground normal there (SimpleShadowMgr_Shadow_Update: (0, 1, 0)
                             * without a hit); SimpleShadowMgr_Shadow_Draw hands (&pos, &normal) to the drawer */
    f32 scale;              /* 0x24 ctor 1.0f; the size SimpleShadowMgr_Shadow_Draw passes to the drawer (items 2.0f) */
    f32 lift;               /* 0x28 ctor: a TU constant (0.2f); SimpleShadowMgr_Shadow_Update puts pos this high above the ground hit */
    u8 onGround;            /* 0x2C ctor 0; SimpleShadowMgr_Shadow_Update: its ground ray (pos + 1 down to pos - 1000) hit */
    bool visible;           /* 0x2D ctor 1; the owner clears it while its object is hidden */
    u8 placed;              /* 0x2E ctor 0; SimpleShadowMgr_Shadow_Update sets it once it has probed the ground */
    Shadow() : pos(0.0f, 0.0f, 0.0f), normal(0.0f, 1.0f, 0.0f), scale(1.0f), lift(0.2f), onGround(0), visible(1), placed(0) {}
    Shadow(const Shadow& o)     /* MissileMgr::Missile's copy ctor expands it */
        : pos(o.pos), normal(o.normal), scale(o.scale), lift(o.lift), onGround(o.onGround), visible(o.visible), placed(o.placed) {}
    ~Shadow();              /* __dt__Q215SimpleShadowMgr6ShadowFv */
};                          /* 0x30 */
typedef SimpleShadowMgr::Shadow SimpleShadowMgr_Shadow;
}


extern "C" void SimpleShadowMgr_Shadow_Draw(SimpleShadowMgr::Shadow* s);
extern "C" void SimpleShadowMgr_Shadow_Update(SimpleShadowMgr::Shadow* self);

#endif
