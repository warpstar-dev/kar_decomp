#ifndef _GAME_A2D_POSTDRAW_H_
#define _GAME_A2D_POSTDRAW_H_

/*
 * PostDrawEffect : ObjCollect<PostDrawEffect> (RTTI: __vt__14PostDrawEffect 804F3510, slot 0 the dtor
 * __dt__14PostDrawEffectFv; ObjCollect<PostDrawEffect> 804BD724). The base of the screen-space effects drawn after the
 * scene: EffectLoupe (804BD76C), EffectDesert (804E4DD0), EffectHeat (804E6D04), EffectVoice (804F32A8),
 * EffectRearHideSub (804F3350); every one lists exactly these two bases. The draw loop (refs/kar_wj
 * a2d_effecthandle.cpp, PostDrawEffectContainer_Draw) walks the ObjCollect<PostDrawEffect> list and draws the effects
 * whose pass equals the pass it was given. Layout from the inline ctor every derived ctor expands
 * (__ct__11EffectLoupeFv, __ct__17EffectRearHideSubFv EffectRearHideSub::EffectRearHideSub, EffectHeat / EffectDesert
 * in __ct__11Lbl8033C7D8FP7FL_JObjPcP4JObjP8HSD_JObjl / a2d_bg1000): ObjCollect level (link), own vtable, width /
 * height (the two ctor arguments: EffectDesert passes different values), pass 0, offset 0.0f, scale 1.0f, alpha 0.0f,
 * enabled 1. type and pos / joint are stored by the derived ctors only (type: EffectRearHideSub 0, EffectLoupe 1,
 * EffectHeat 3; EffectLoupe sets pos, EffectHeat joint). indMtx is filled by PostDrawEffect::Draw. The derived classes'
 * own members start at +0x60 (EffectRearHideSub, EffectHeat x60..x68).
 */

#include "types.h"
#include "game/objcollect.h"
#include "game/a2d_effect.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"

struct PostDrawEffect;

extern "C" {
/* the draw loop above, a PostDrawEffectContainer (GameEffect +0x5C) method: draws the effects of pass `pass` */
struct PostDrawEffectContainer;
void PostDrawEffectContainer_Draw(struct PostDrawEffectContainer* self, s32 pass);
}

struct HSD_CObj;
struct HSD_ImageDesc;
struct HSD_RectS16;
struct ProjParams;       /* lbvector.h */
/* ObjCollect<PostDrawEffect>'s out-of-line slots (objcollect.h), defined in the game-mode file (game/a2d_gamemodeoperate.cpp) and
 * listed by every PostDrawEffect vtable (EffectLoupe, EffectDesert, EffectHeat, EffectVoice, EffectRearHideSub).
 * GetPrev / GetNext take the base by value, as their definitions do (a pointer parameter schedules the load
 * differently). */

extern "C++" {
struct PostDrawEffect;
struct PostDrawEffect : ObjCollect<PostDrawEffect> {
    s32 type;               /* 0x0C derived ctors only (from the draw slot PostDrawEffect::Draw): where pos / joint
                             * place the effect: 1 a screen position, 2 a world position (projected), 3 at joint
                             * (EffectHeat) */
    union {
                struct HSD_JObj* joint; /* 0x10 type 3: the followed joint, at its translate */
        Vec3 pos;
                            /* types 1 / 2: EffectLoupe / EffectDesert the screen centre, EffectRearHideSub the spawn point */
    };
    s32 pass;                /* 0x1C ctor 0; the draw pass the effect belongs to */
    f32 offset[3];          /* 0x20 ctor 0.0f; added to the pos / joint point (PostDrawEffect::Draw) */
    f32 scale[3];           /* 0x2C ctor 1.0f; [0] / [1] scale width / height (PostDrawEffect::Draw; EffectVoice's
                             * ripple and EffectRearHideSub grow them) */
    f32 width;              /* 0x38 ctor argument 1: the size PostDrawEffect::Draw grabs (world units for types 2 / 3,
                             * projected by FL_ProjectExtentToScreen; pixels for type 1: EffectLoupe 640) */
    f32 height;             /* 0x3C ctor argument 2 */
    f32 alpha;              /* 0x40 ctor 0.0f; PostDrawEffect_DrawQuad's colour a = 255 * alpha (PostDrawEffect::Draw) */
    u8 enabled;             /* 0x44 ctor 1; PostDrawEffect::Draw draws nothing while it is 0 (EffectVoice's ripple
                             * clears it at its end, EffectHeat's glow sets / clears it) */
    u8 x45[3];
    f32 indMtx[2][3];       /* 0x48 PostDrawEffect::Draw: slot 12's matrix, handed to GXSetIndTexMtx */
    PostDrawEffect(f32 w, f32 h)
    {
        width = w;
        height = h;
        pass = 0;
        offset[0] = 0.0f;
        offset[1] = 0.0f;
        offset[2] = 0.0f;
        scale[0] = 1.0f;
        scale[1] = 1.0f;
        scale[2] = 1.0f;
        alpha = 0.0f;
        enabled = 1;
    }
    virtual struct HSD_ImageDesc* GetMaskTex() { return GameEffect_GetMaskImage(); } /* 8 the alpha mask (GX_TEXMAP2: TEV stage 1 alpha = its alpha - 255 * the effect's), NULL for none */
    virtual struct HSD_ImageDesc* GetIndTex() { return GameEffect_GetIndImage(); }   /* 9 the indirect texture, NULL for none */
    virtual void GetTexMtx(Mtx m) { PSMTXIdentity(m); }     /* 10 loaded as GX_TEXMTX0, the EFB copy texcoord */
    virtual void GetIndTexMtx(Mtx m) { PSMTXIdentity(m); }  /* 11 loaded as GX_TEXMTX1, the indirect texcoord */
    virtual void GetIndMtx(f32 (*m)[3]);                    /* 12 the GXSetIndTexMtx matrix */
    virtual void GetUVScale(f32* u, f32* v) { *u = *v = 1.0f; } /* 13 FL_DrawScreenQuad multiplies the quad's texcoords by them */
    virtual void Draw(struct HSD_CObj* cobj, struct ProjParams* proj, struct HSD_RectS16* rect); /* 14 */
    virtual void Update() {}                                /* 15 GameEffect::UpdateAllEffects runs it on every effect */
    virtual ~PostDrawEffect();
};                          /* <= 0x60 */
typedef struct PostDrawEffect PostDrawEffect;
}


/*
 * PostDrawEffectContainer : Singleton<PostDrawEffectContainer> (RTTI 804BD18C; dtor __dt__23PostDrawEffectContainerFv
 * PostDrawEffectContainer::~PostDrawEffectContainer): GameEffect's postDraw (+0x5C, a2d_gameeffect.h). Layout from its inline ctor in
 * GameEffect::GameEffect (a2d_game_effect.cpp): x4 the GameEffect's x24, x8 its cobj (the ctor argument), xC
 * FL_CObjCreateOrtho(0x280, 0x1E0) (PostDrawEffectContainer_Draw makes it current), x10 / x14 the u16s at x4 + 4 / + 6.
 */
struct HSD_CObj;
struct HSD_ImageDesc;
extern "C++" {
typedef struct PostDrawEffectContainer : Singleton<PostDrawEffectContainer> {
    PostDrawEffectContainer(struct GameEffect* effect, struct HSD_CObj* cobj);   /* a2d_game_effect.cpp defines these inline (GameEffect's functions expand them) */
    void update();
    ~PostDrawEffectContainer();
    struct HSD_ImageDesc* efbImage; /* 0x04 &GameEffect::efbImage (an HSD_ImageDesc set up by FL_ImageAlloc):
                             * PostDrawEffect::Draw sizes it to the area it grabs (clamped to maxWidth / maxHeight)
                             * before the EFB copy */
    struct HSD_CObj* cobj;  /* 0x08 GameEffect::cobj; PostDrawEffectContainer_Draw takes the projection from it */
    struct HSD_CObj* orthoCObj; /* 0x0C FL_CObjCreateOrtho(0x280, 0x1E0): a 640 x 480 orthographic CObj (projection type 3, viewport and
                             * scissor 0..w / 0..h, near 0 / far 2); PostDrawEffectContainer_Draw draws through it */
    s32 maxWidth;           /* 0x10 efbImage->width when built (the u16 at efbImage + 4); PostDrawEffect::Draw clamps with a signed compare */
    s32 maxHeight;          /* 0x14 efbImage->height when built (efbImage + 6) */
} PostDrawEffectContainer;  /* 0x18 */
}

/* EffectLoupe : PostDrawEffect (RTTI 804BD76C; ctor __ct__11EffectLoupeFv, dtor EffectLoupe::~EffectLoupe): 0x74
 * (KirbyWork.loupe, next member var_oneshot_effect). EffectVoice : PostDrawEffect (RTTI 804F32A8; ctor
 * EffectVoice::EffectVoice(self, a), dtor __dt__11EffectVoiceFv): 0x78 (KirbyWork.voice, next member lantern). Members
 * from those ctors (a2d_kirbyoperate.cpp). */
struct EffectLoupe : PostDrawEffect {
    EffectLoupe();
    void disable(Vec3 p) { enabled = 0; }
    virtual ~EffectLoupe() {}
    virtual struct HSD_ImageDesc* GetMaskTex() { return 0; }
    virtual void GetTexMtx(Mtx m) { PSMTXScale(m, 0.1f, 0.1f, 0.0f); }
    virtual struct HSD_ImageDesc* GetIndTex() { return GameEffect_GetLoupeIndImage(); }
    virtual void GetUVScale(f32* u, f32* v) { *v = *u = 10.0f; }
    virtual void GetIndMtx(f32 (*m)[3])
    {
        m[0][0] = 0.5f;
        m[0][1] = 0.0f;
        m[0][2] = var_indOffset;
        m[1][0] = 0.0f;
        m[1][1] = 0.5f;
        m[1][2] = var_indOffset;
    }
    virtual void Update()
    {
        if (timeLeft != 0) {
            if (timeLeft > 0) {
                timeLeft--;
                if (timeLeft == 0)
                    enabled = 0;
            }
        }
    }
    u8 x60[8];
    f32 var_indOffset;
    s32 timeLeft;                       /* 0x6C: > 0: counted down each frame, 0 ends the effect (EffectLoupe::Update) */
    s32 x70;
};                          /* 0x74 */

struct EffectVoice : PostDrawEffect {
    f32 var_indOffset;
    Vec3* owner_pos;        /* 0x64: the ctor argument: the owner's position (KirbyWork pos); EffectVoice_Start starts
                             * the ripple there (at 0 when NULL) */
    s32 timeLeft;           /* 0x68 frames left of the ripple (EffectVoice_Start sets it to its length,
                             * EffectVoice::Update counts it down and clears enabled at 0; KirbyMike passes
                             * mike.rippleTime) */
    s32 duration;           /* 0x6C the ripple's length in frames (EffectVoice_Start); EffectVoice::Update scales scale
                             * by 1 - timeLeft / duration */
    u8 var_jitter;                          /* 0x70: EffectVoice::Update flips it every frame: the ripple's size is nudged +0.05 / -0.05 in turn */
    u8 x71[0x74 - 0x71];
    f32 strength;           /* 0x74 EffectVoice_Start's float argument (KirbyMike passes mike.rippleStrength);
                             * EffectVoice::Update sets var_indOffset = -0.5 + timeLeft / 18 * strength over the last 18
                             * frames */
    EffectVoice(Vec3* pos);
    virtual void Update();  /* the table stands with it */
    virtual struct HSD_ImageDesc* GetMaskTex() { return 0; }
    virtual struct HSD_ImageDesc* GetIndTex() { return GameEffect_GetVoiceIndImage(); }
    virtual void GetIndMtx(f32 (*m)[3])
    {
        m[0][0] = 0.5f;
        m[0][1] = 0.0f;
        m[0][2] = var_indOffset;
        m[1][0] = 0.0f;
        m[1][1] = 0.5f;
        m[1][2] = var_indOffset;
    }
};                          /* 0x78 */
/* EffectVoice's ripple (a2d_effectvoice.cpp): EffectVoice_Start starts it, Update steps it */
extern "C" void EffectVoice_Start(EffectVoice* self, s32 time, f32 strength);

/* EffectRearHideSub : PostDrawEffect (RTTI 804F3350; ctor __ct__17EffectRearHideSubFv, dtor
 * __dt__17EffectRearHideSubFv): ten of them follow the rear-hide effect's EffectHandle (KirbyWork.rearHide,
 * __ct__14EffectRearHideFP4Vec3P4Vec3); members from the ctor and a2d_effectrearhide.cpp's virtuals. */
struct EffectRearHideSub : PostDrawEffect {
    f32 scroll_y;                       /* 0x60: EffectRearHideSub::GetIndTexMtx: the indirect matrix's PSMTXTrans y, += scroll_speed each call (0 at start) */
    f32 scroll_speed;                   /* 0x64: 0.005f at start (a2d_effectrearhide.cpp) */
    f32 var_indOffset;
    u32 fade_timer;                     /* 0x6c: frames left of the fade: 54 at the spawn (EffectRearHide_Update), counted down by
                             * EffectRearHideSub::Update, t = 1 - it / 54; 0 = idle */
    EffectRearHideSub();
    virtual void Update();  /* the table stands with it */
    virtual struct HSD_ImageDesc* GetMaskTex() { return GameEffect_GetRearHideMaskImage(); }
    virtual struct HSD_ImageDesc* GetIndTex() { return GameEffect_GetRearHideIndImage(); }
    virtual void GetIndTexMtx(Mtx m)
    {
        PSMTXTrans(m, 0.0f, scroll_y, 0.0f);
        scroll_y += scroll_speed;
    }
    virtual void GetIndMtx(f32 (*m)[3])
    {
        m[0][0] = 0.5f;
        m[0][1] = 0.0f;
        m[0][2] = var_indOffset;
        m[1][0] = 0.0f;
        m[1][1] = 0.5f;
        m[1][2] = var_indOffset;
    }
};                          /* 0x70 (__construct_array(.., 0x70, 10)) */

/* the ten EffectRearHideSub, built with __construct_array (EffectRearHideSub has no C++ ctor of its own) */
struct EffectRearHideItems {
    u8 d[0x460];
    EffectRearHideItems();
    ~EffectRearHideItems();
    EffectRearHideSub& operator[](s32 i) { return ((EffectRearHideSub*)d)[i]; }
};

/* the rear-hide effect (KirbyWork.rearHide, __ct__14EffectRearHideFP4Vec3P4Vec3(&rearHide, &pos, &dir)): the generator hook of its
   EffectHandle (EffectRearHide_Update, hook_arg = this) spawns the subs */
struct EffectRearHide {
    EffectHandle effect;        /* a member: the class has no table of its own */
    EffectRearHideSub items[10]; /* 0x4C */
    Vec3* pos;             /* the ctor's first argument; EffectRearHide_Update adds the scaled dir to it */
    Vec3* dir;
    s32 time;               /* spawn frames left (EffectRearHide_SetTime sets it; < 0: no limit) */
    u32 spawnTimer;               /* frames to the next spawn */
    EffectRearHide(Vec3* a, Vec3* b);
};                          /* 0x4BC */

/* EffectHeat : PostDrawEffect (RTTI 804E6D04; dtor __dt__10EffectHeatFv): Lbl8033C7D8.heat
 * (game/a2d_effector.h). Its ctor is inline in __ct__11Lbl8033C7D8FP7FL_JObjPcP4JObjP8HSD_JObjl, which defines it: the
 * PostDrawEffect level first (width / height, pass, offset, scale, alpha, enabled), then type 3, joint and
 * x60..x68. */
struct JObj;
struct EffectHeat : PostDrawEffect {
    f32 var_scroll;
    f32 var_scrollStep;
    f32 var_indOffset;
    EffectHeat(JObj* j);
    virtual void GetIndTexMtx(Mtx m)
    {
        PSMTXTrans(m, 0.0f, var_scroll, 0.0f);
        var_scroll += var_scrollStep;
        if (var_scroll > 2.0f) {
            var_scroll -= 2.0f;
        }
    }
    virtual void GetIndMtx(f32 (*m)[3])
    {
        m[0][0] = 0.5f;
        m[0][1] = 0.0f;
        m[0][2] = var_indOffset;
        m[1][0] = 0.0f;
        m[1][1] = 0.5f;
        m[1][2] = var_indOffset;
    }
    virtual ~EffectHeat() {}
};                          /* 0x6C */

/* vtable slots (definitions: a2d_kirbyoperate.cpp) */


#endif
