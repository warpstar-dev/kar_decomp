#ifndef _GAME_A2D_STARDUST_H_
#define _GAME_A2D_STARDUST_H_

/*
 * Stardust : Singleton<Stardust> (RTTI __RTTI__8Stardust, vtable 804BE3B0): the star particles
 * of the star-slip emitters (KirbyStarSlip_Emit spawns, update__Q28Stardust8ParticleFv / draw__Q28Stardust8ParticleFv are the particles' update / draw, run by
 * member pointer from the courses' tables). Its ctor is inlined in a2d_gamemodeoperate.cpp (texture from FL_TextureArchive::load(.., "star"),
 * x8 = 1, the particle list's ctor), its dtor __dt__8StardustFv is Stardust::~Stardust; a2d_gameobj.h's stardust
 * member (0x20 bytes). 
 *
 * Stardust::Absorber : ObjCollect<Stardust::Absorber> (RTTI; vtable 804BDB04, dtor Stardust::Absorber::~Absorber): a point that pulls
 * the particles in and absorbs them (the Kirby's member at +0xCD0, built by a2d_kirby.cpp's inline ctor). Layout from
 * that ctor and from update__Q28Stardust8ParticleFv's walk over the ObjCollect list.
 *
 * Include after "types.h" and `#pragma cplusplus on`, with game/kar_vec.h's Vec.
 */

#include "types.h"
#include "game/objcollect.h"
#include "game/a2d_mgrobjlist.h"
#include "game/fl_texture.h"
#include "game/kar_cpp.h"
#include "game/kar_vec.h"
#include "msl/tree_t.h" /* first: the instances come out in the order of the templates */
#include "msl/list_t.h"
#include "game/a2d_objlist.h"
#include "game/a2d_sound.h" /* F32Value */

struct ArcHdr;          /* game/fl_dvd.h */


struct Stardust : Singleton<Stardust> {
    struct Texture;
    kar::auto_ptr<Texture> texture; /* 0x04 */
    inline Stardust(ArcHdr* arc);
    inline ~Stardust();
    bool enabled;               /* 0x08 ctor 1 (RaceInfo::starSlip); KirbyStarSlip_Emit spawns only while set */
    u8 pad9[3];
    struct Particle;
    typedef ObjList<Particle, 128> List;
    List particles;             /* 0x0C */
    void Update();              /* game/a2d_gamelists.h */
    void Draw();
    void setEnabled(bool on) { enabled = on; }
    struct Absorber;
    struct Particle;
    struct F4;
};

/* the particle code's float value (a2d_stardust.cpp: copied as a word, its operators take it by value) */
/* The star's texture: an FL_Texture<Stardust::Texture, format> derives from it (the loads are the format's). */
struct Stardust::Texture {
    Texture(u16 width, u16 height) : width_(width), height_(height) {}
    virtual ~Texture() {}
    virtual void load() const = 0;
    virtual void draw(const Vec& pos, f32 a, f32 b) const;  /* a camera-facing quad */
    virtual u32 width() const { return width_; }
    virtual u32 height() const { return height_; }

    u16 width_;                 /* 0x04 */
    u16 height_;                /* 0x06 */
};
struct Stardust::F4 {
    f32 v;
    F4() {}
    F4(f32 a) : v(a) {}
    void operator=(F4 o) { v = o.v; }
    f32 operator-=(F4 b) { return v -= b.v; }
    bool operator<(F4 b) const { return v < b.v; }
    bool operator<=(F4 b) const { return v <= b.v; }
};

/* Kirby's star-slip emitter (Kirby::slip, game/a2d_kirbyfull.h), run by KirbyStarSlip_Emit; the fields are named after the
 * KirbyPerformStarSlip rows that Kirby_Update scales into them */
struct KirbyStarSlip {
    u32 owner;                  /* 0x00 the particles' owner (the ctor: the player index) */
    f32 shootSpeed;             /* 0x04 */
    Stardust::F4 airDrag;       /* 0x08 the particles' drag */
    Stardust::F4 spread;        /* 0x0C the random spawn angle range */
    Stardust::F4 life;          /* 0x10 the particles' life */
    f32 starRate;               /* 0x14 particles per second (period = 60 / rate frames) */
    u32 frame;                  /* 0x18 the frame counter */
    KirbyStarSlip(u32 owner);
};                              /* 0x1C */

/* One star particle, an element of Stardust::particles (0x2C bytes; the class name is not in the binary). KirbyStarSlip_Emit spawns
 * it; the game modes run its member functions over the list through .data member pointers. */
struct Stardust::Particle {
    u32 owner;                  /* 0x00 the spawner's; an Absorber of the same owner skips it */
    s32 id;                     /* 0x04 KirbyStarSlip_Emit's id (also the spawn sound's argument) */
    Vec pos;                    /* 0x08 */
    Vec vel;                    /* 0x14 added to pos every frame */
    F4 life;                    /* 0x20 counts down by one frame; dead at <= 0 */
    F4 life_max;                /* 0x24 */
    F4 drag;                    /* 0x28 speed -= speed * speed * drag */
    Particle(u32 a0, s32 aid, const Vec& p, const Vec& st, F4 a, F4 b) : owner(a0), id(aid), pos(p), vel(st) { life.v = a.v; life_max.v = a.v; drag.v = b.v; }
    bool dead() const { return life <= F4(0.0f); }
    void update();              /* update__Q28Stardust8ParticleFv */
    void draw();                /* draw__Q28Stardust8ParticleFv */
    bool isDead();              /* isDead__Q28Stardust8ParticleFv */
};
typedef kar::list_node<Stardust::Particle> StardustNode;

struct Stardust::Absorber : ObjCollect<Stardust::Absorber> {
    u32 owner;                  /* 0x0C ctor argument; the particles of the same owner are skipped */
    Vec pos;                    /* 0x10 ctor 0; the particles head for pos + (0, 1, 0) */
    f32 radius;                 /* 0x1C ctor argument; a particle closer than this is absorbed */
    f32 activeTime;             /* 0x20 the Kirby's update sets KirbyPerformStarSlip::activeTime (有効時間[f]) */
    f32 timer;                  /* 0x24 = activeTime when a particle is absorbed (update__Q28Stardust8ParticleFv); the Kirby counts it down and
                                 * gets the star-slip acceleration while it is > 0 */
    f32 starAge;                /* 0x28 = the absorbed particle's age (life_max - life); the Kirby's input of the
                                 * KirbyPerformStarSlip::accel curve (スター経過時間[f]に対する加速度) */
    f32 suction;                /* 0x2C the pull: suction / dist / dist (the Kirby sets KirbyPerformStarSlip::suction,
                                 * 吸い込み引力[m*m*m/s/s]) */
#ifndef A2D_KIRBY_CLASS
    Absorber(u32 owner, F32Value radius) : owner(owner), radius(radius.v) {}
#else
    Absorber(u32 owner, F32Value radius);
#endif
    ~Absorber();
};                              /* 0x30 */

extern "C" {
void update__Q28Stardust8ParticleFv(Stardust::Particle* self);
/* spawn a particle of `self` when its period comes round: at pos + (0, 1, 0), thrown against dir (turned by up to spread) at shootSpeed on top of vel; id picks the sound channel */
void KirbyStarSlip_Emit(KirbyStarSlip* self, const Vec* pos, const Vec* dir, const Vec* vel, s32 id);
void draw__Q28Stardust8ParticleFv(Stardust::Particle* arg);
}

#include "game/a2d_nodepool.h"

/* the pools behind the lists of these (each publishes itself in its instance word; game/a2d_nodepool.h) */
NODE_POOL(Stardust_Pool, Stardust::Particle, 128)

#endif
