/* a2d_kurakko.cpp (file name from the assert in the Kurakko ctor: `__assert(g + 0x1d8, ...)`, g = the .data base
 * "PostDrawEffect" 0x804F0678, + 0x1D8 = 0x804F0850 "a2d_kurakko.cpp"). KurakkoMgr / KurakkoMgr::Kurakko: KurakkoMgr's
 * step KurakkoMgr_Update, the remove_if predicate IsFinished__Q210KurakkoMgr7KurakkoFv, the draw step KurakkoMgr_Draw, the
 * Kurakko ctors and per-frame functions, and the list's remove_if. The GC/3.0a5.2 adjustor
 * thunks @20@__dt__Q210MissileMgr7MissileFv / @84@__dt__Q210MissileMgr7MissileFv before it belong to the Missile file. */
#include "types.h"
#include "msl/vector_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "msl/math_ppc.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/a2d_audience.h"
#include "game/a2d_topride.h"
#include "game/a2d_courseperform.h"
#include "game/a2d_blur.h"
#include "msl/MWRTTI.h"
#include "game/a2d_sound.h"
#include "game/a2d_effect.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/object.h"
#include "dolphin/mtx.h"
#include "game/fl_jobj.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "game/a2d_effector.h"
#include "game/a2d_game_lib.h"
#include "game/kar_cpp.h"
#include "game/kar_list.h"
#include "game/a2d_kurakko.h"
#include "game/colldobjdesc.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_coursepolicy.h"
#include "sysdolphin/baselib/spline.h" /* no extern "C" guard of its own */
#include "msl/runtime.h"

/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
extern "C++" {
inline EffectMapFade* FirstEffectMapFade() { return dynamic_cast<EffectMapFade*>(ObjCollect<EffectMapFade>::head); }
inline KurakkoMgr::Kurakko* KurakkoMgr::Kurakko::GetNext() const { return dynamic_cast<KurakkoMgr::Kurakko*>(next); }
}

typedef KurakkoMgr::List::iterator KurakkoIt;

extern "C" {
/* KurakkoMgr's per-frame update: every KurakkoMgr::Kurakko runs its update KurakkoMgr_Kurakko_Update (the flag goes through), then
 * list.remove_if(mem_fun_ref(pred)) erases the ones whose leave timer ran out */
void KurakkoMgr_Update(KurakkoMgr* self, bool replay)
{
    KurakkoIt end = self->list.end();
    for (KurakkoIt n = self->list.begin(); n != end; ++n) {
        KurakkoMgr_Kurakko_Update(&*n, replay);
    }
    self->list.remove_if(kar::mem_fun_ref_t<bool, KurakkoMgr::Kurakko>(&KurakkoMgr::Kurakko::IsFinished));
}

/* the remove_if predicate of KurakkoMgr_Update (as a member pointer): set when the kurakko's
 * leave timer runs out */
bool KurakkoMgr::Kurakko::IsFinished()
{
    return finished;
}

/* KurakkoMgr's draw step (KirbyMgr's KirbyMgr_Draw calls it on its KurakkoMgr at 0x3FC4): every kurakko draws its model
 * (FL_JObj slot disp). */
void KurakkoMgr_Draw(KurakkoMgr* self)
{
    KurakkoIt end = self->list.end();
    for (KurakkoIt n = self->list.begin(); n != end; ++n) {
        n->model.disp();
    }
}
}

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93). */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc) {
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR("object.h", 93, j->object.ref_count != HSD_OBJ_NOREF, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}

inline KurakkoMgr* kcfg() { return dynamic_cast<KurakkoMgr*>(Singleton<KurakkoMgr>::instance); }

KurakkoMgr::Kurakko::Kurakko(KirbyHandle* a)
    : owner(a), model(kcfg()->data),
      sparkTopJobj_(FL_JObj_FindJoint(&model, "KAMINARI_TRANS_NULL*")), eyeJobj_(FL_JObj_FindJoint(&model, "EYE_TRANS_NULL*")),
      finished(0), timer(0)
{
    if (sparkTopJobj_ == NULL) __assert("a2d_kurakko.cpp", 0x2e, "sparkTopJobj_");
    if (eyeJobj_ == NULL) __assert("a2d_kurakko.cpp", 0x2f, "eyeJobj_");
    KurakkoMgr_Kurakko_Init(this);
    KurakkoMgr_Kurakko_StartRise(this);
}

KurakkoMgr::Kurakko::Kurakko(const KurakkoMgr::Kurakko& o)
    : owner(o.owner), model(o.model),
      sparkTopJobj_(FL_JObj_FindJoint(&model, "KAMINARI_TRANS_NULL*")), eyeJobj_(FL_JObj_FindJoint(&model, "EYE_TRANS_NULL*")),
      state(o.state), finished(o.finished), timer(o.timer), effect(o.effect), sound(o.sound)
{
    KurakkoMgr_Kurakko_Init(this);
    KurakkoMgr_Kurakko_StartRise(this);
}

extern "C" {
static inline u8 KJObjMtxIsDirty(HSD_JObj* jobj)
{
    u8 result;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    result = FALSE;
    if (!(jobj->flags & 0x800000) && (jobj->flags & 0x40)) {
        result = TRUE;
    }
    return result;
}

static inline void KJObjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !KJObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

inline Vec& operator+=(Vec& a, const Vec3& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec& operator-=(Vec& a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec& operator*=(Vec& a, f32 s) { PSVECScale(&a, &a, s); return a; }

inline Vec operator+(Vec a, const Vec3& b) { a += b; return a; }
inline Vec operator-(Vec a, const Vec3& b) { a -= b; return a; }
inline Vec operator*(Vec a, f32 s) { a *= s; return a; }

static inline void KJObjSetTranslateP(HSD_JObj* jobj, Vec3* tr)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (tr == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate = *tr;
    if (!(jobj->flags & 0x02000000)) {
        KJObjSetMtxDirty(jobj);
    }
}

static inline void KJObjSetScaleP(HSD_JObj* jobj, Vec3* sc)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x316, "jobj");
    }
    if (sc == NULL) {
        __assert("jobj.h", 0x317, "scale");
    }
    jobj->scale = *sc;
    if (!(jobj->flags & 0x02000000)) {
        KJObjSetMtxDirty(jobj);
    }
}

void KurakkoMgr_Kurakko_Init(KurakkoMgr::Kurakko* self)
{
    f32 minZ;

    Vec tr = self->owner->GetPos();
    tr.y += 1.0f;
    KJObjSetTranslateP(FL_JObj_FindJoint(&self->model, 0), &tr);
    Vec sc(1.0f, 1.0f, 1.0f);
    sc *= TopRideItem_GetDataBase()->clacco.scaleInit;
    KJObjSetScaleP(FL_JObj_FindJoint(&self->model, 0), &sc);
    self->target = 0;
    self->billboard_rot.x = 0.017453292f * TopRideItem_GetDataBase()->clacco.billboardOfsX;
    self->billboard_rot.y = 0.0f;
    self->billboard_rot.z = 0.0f;
    self->eye_pos = self->eyeJobj_->translate;
    self->eye_home = self->eye_pos;
    self->frame = 0;
    self->elec.armed = 0;
    self->eye_weight = 0.0f;
    Box box = dynamic_cast<Route*>(Singleton<Route>::instance)->bounds;
    {
        Vec d = Vec(box.max) - box.min;
        self->radius = 0.5f * sqrtf(d.x * d.x + d.z * d.z);
    }
    {
        Vec mid(0.0f);
        Vec* m = &mid;
        *m = (Vec(box.min) + box.max) * 0.5f;
        self->center = *m;
    }
    self->center.z += TopRideItem_GetDataBase()->clacco.hoverOfsZ;
    minZ = CourseFactory_GetCurrentInfo()->claccoZLimit;
    if (self->center.z < minZ) {
        self->center.z = minZ;
    }
}

void KurakkoMgr_Kurakko_StartRise(KurakkoMgr::Kurakko* s)
{
    s->state = 0;
    s->timer = TopRideItem_GetDataBase()->clacco.riseFrames;
    FL_JObj_AddAnimByName(&s->model, "AC_OB12_START_LOOP", 1);
    KurakkoMgr_Kurakko_SetupRisePath(s);
}

/* KurakkoMgr_Kurakko_Update helpers. Plain statics: their literals are pooled here, they are inlined into
   KurakkoMgr_Kurakko_Update and the linker strips their out-of-line copies. */
static inline void KJObjSetTranslate(HSD_JObj* jobj, Vec3* tr)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    jobj->translate = *tr;
    if (!(jobj->flags & 0x02000000)) {
        KJObjSetMtxDirty(jobj);
    }
}

static inline void KJObjSetScale(HSD_JObj* jobj, Vec3* sc)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x316, "jobj");
    }
    jobj->scale = *sc;
    if (!(jobj->flags & 0x02000000)) {
        KJObjSetMtxDirty(jobj);
    }
}

static inline void KFlashSet(KurakkoMgr::Kurakko* self, u32 dur, GXColor c0, GXColor c1, u8 on)
{
    self->fade.duration = dur;
    self->fade.timer = dur;
    self->fade.startColor = c0;
    self->fade.endColor = c1;
    self->fade.hold = on;
}

static void kurakko_enter1(KurakkoMgr::Kurakko* self)
{
    self->state = 1;
    {
        GXColor clear = { 0, 0, 0, 0 };
        GXColor dark = { 0, 0, 0, 120 };
        KFlashSet(self, 0x8C, clear, dark, 1);
    }
    self->attack_count = 0;
}

static void kurakko_enter5(KurakkoMgr::Kurakko* self)
{
    HSD_JObj* j;
    self->timer = 0xA0;
    j = FL_JObj_FindJoint(&self->model, 0);
    self->path[0].x = j->translate.x;
    self->path[0].y = j->translate.y;
    self->path[0].z = j->translate.z;
    self->state = 5;
    FL_JObj_AddAnimByName(&self->model, "AC_OB12_LOOP", 1);
    {
        GXColor dark = { 0, 0, 0, 120 };
        GXColor clear = { 0, 0, 0, 0 };
        KFlashSet(self, 0x50, dark, clear, 0);
    }
}

static void kurakko_enter4(KurakkoMgr::Kurakko* self)
{
    self->state = 4;
    ColorFade_StartScriptByKey(&self->var_fadeId, 2, 0);
    FL_JObj_AddAnimByName(&self->model, "AC_OB12_KAMINARI_LOOP", 1);
}

static inline void kurakko_spline_seg(KurakkoMgr::Kurakko* self, f32 f, Vec3* p)
{
    u32 idx = (u32)f;
    splGetBSplinePoint(p, &self->path[idx], f - (f32)idx);
}

static void kurakko_spline_pos(KurakkoMgr::Kurakko* self, f32 t, Vec3* p)
{
    f32 tt = t;
    if (t >= 1.0f) {
        tt = 0.999999f;
    }
    kurakko_spline_seg(self, 7.0f * tt, p);
}

void KurakkoMgr_Kurakko_SetupRisePath(KurakkoMgr::Kurakko* self) {
    f32 spread;
    f32* base;
    f32* mp0;
    f32 depth;
    f32 r;
    f32* end;
    f32* dc;
    f32 shift;
    f32* p2;
    f32* p3;
    f32* p4;
    f32 sway;
    f32 zsway;
    f32* mp;
    s32 i;
    Vec3 swayVec;
    f32 span;
    f32 t;

    spread = TopRideItem_GetDataBase()->clacco.hoverHeight;
    base = (f32*)&self->path[0];
    base[0] = FL_JObj_FindJoint(&self->model, 0)->translate.x;
    base[1] = FL_JObj_FindJoint(&self->model, 0)->translate.y;
    base[2] = FL_JObj_FindJoint(&self->model, 0)->translate.z;
    mp0 = (f32*)&self->path[1];
    mp0[0] = base[0];
    mp0[1] = base[1];
    mp0[2] = base[2];
    mp0[1] += 2.0f;
    depth = TopRideItem_GetDataBase()->clacco.hoverOfsXMax;
    end = (f32*)&self->path[6];
    dc = (f32*)&self->center;
    r = 2.0f * (HSD_Randf() - 0.5f);
    shift = r * depth;
    end[0] = dc[0];
    end[1] = dc[1];
    end[2] = dc[2];
    end[0] = end[0] + shift;
    { f32 one = 1.0f; end[1] = end[1] + (spread + one); }

    p2 = (f32*)&self->path[7];
    p2[0] = dc[0];
    p2[1] = dc[1];
    p2[2] = dc[2];
    p2[0] = p2[0] + shift;
    { f32 two = 2.0f; p2[1] = p2[1] + (spread + two); }

    p3 = (f32*)&self->path[8];
    p3[0] = dc[0];
    p3[1] = dc[1];
    p3[2] = dc[2];
    p3[0] = p3[0] + shift;
    { f32 three = 3.0f; p3[1] = p3[1] + (spread + three); }

    p4 = (f32*)&self->path[9];
    p4[0] = dc[0];
    p4[1] = dc[1];
    p4[2] = dc[2];
    p4[0] = p4[0] + shift;
    { f32 four = 4.0f; p4[1] = p4[1] + (spread + four); }

    sway = (HSD_Randi(2) != 0) ? 1.0f : -1.0f;
    swayVec.x = sway;
    swayVec.z = 0.0f;
    mp = (f32*)&self->path[1];
    i = 2;
    do {
        lbVector_Rotate((Vec3*)&swayVec, 2,
                        0.7853982f * (2.0f * (HSD_Randf() - 0.5f)) +
                            3.1415927f);
        if (swayVec.z < 0.0f) {
            swayVec.z *= 0.5f;
        }
        span = 3.0f * HSD_Randf() + 20.0f;
        t = (f32)i / 6.0f;
        i += 1;
        {
            f32 sa = 1.0f - t;
            f32 sb = 1.0f - t;
            f32 sc = 1.0f - t;
            f32 lx = sa * base[0] + t * p2[0];
            f32 ly = sb * base[1] + t * p2[1];
            f32 lz = sc * base[2] + t * p2[2];
            mp[3] = swayVec.x * span + lx;
            mp[4] = spread * t + ly;
            mp[5] = swayVec.z * span + lz;
        }
        mp += 3;
    } while (i < 6);
}

/* KurakkoMgr_Kurakko_Update helper, chunk 2 of its pool (0x805E4988) */
static f32 kurakko_ease(f32 s, f32 s2)
{
    return (1.5f * s2) - (0.5f * s * s2);
}

static void kurakko_steer(KurakkoMgr::Kurakko* self, HSD_JObj* j9c, KirbyHandle* kif, f32 t)
{
    f32 ang;
    f32 s;
    HSD_JObj* jr;
    Vec3 dir;
    Vec3 axis;
    Vec3 cur = j9c->translate;
    f32 maxAngle;
    maxAngle = 0.017453292f * TopRideItem_GetDataBase()->clacco.eyeAngle;
    jr = FL_JObj_FindJoint(&self->model, 0);
    Vec3 rot = *(Vec3*)&jr->rotate;
    if (kif != NULL) {
        HSD_JObj* jbase = FL_JObj_FindJoint(&self->model, 0);
        PSVECSubtract(&kif->GetPos(), &jbase->translate, &dir);
        FL_InverseRotate(&dir, &rot);
        PSVECNormalize(&dir, &dir);
    } else {
        dir = self->eye_pos;
    }
    s = 1.0f - t;
    cur.x = (cur.x * s) + (self->eye_home.x * t);
    cur.y = (cur.y * s) + (self->eye_home.y * t);
    cur.z = (cur.z * s) + (self->eye_home.z * t);
    ang = lbvector_AngleBetween((Vec3*)&dir, (Vec3*)&cur);
    if (ang > maxAngle) {
        ang = maxAngle;
    }
    if (ang > 0.05235988f) {
        PSVECCrossProduct(&dir, &cur, &axis);
        PSVECNormalize(&axis, &axis);
        lbvector_RotateAboutAxis((Vec3*)&cur, (Vec3*)&axis, -ang * t);
        KJObjSetTranslate(self->eyeJobj_, &cur);
        self->eye_pos = cur;
    }
}

void KurakkoMgr_Kurakko_UpdateEye(KurakkoMgr::Kurakko* self)
{
    switch (self->state) {
    case 4:
    case 2: {
        if (self->target != NULL) {
            self->eye_weight += 0.01f;
            if (self->eye_weight > 1.0f) {
                self->eye_weight = 1.0f;
            }
        } else {
            self->eye_weight -= 0.01f;
            if (self->eye_weight < 0.0f) {
                self->eye_weight = 0.0f;
            }
        }
        kurakko_steer(self, self->eyeJobj_, self->target, self->eye_weight);
        break;
    }
    case 5: {
        self->eye_weight -= 0.05f;
        if (self->eye_weight < 0.0f) {
            self->eye_weight = 0.0f;
        }
        kurakko_steer(self, self->eyeJobj_, self->target, self->eye_weight);
        break;
    }
    }
}

/* KurakkoMgr_Kurakko_Update helper, chunk 3 of its pool (0x805E4998) */
static f32 kurakko_fade(u32 t)
{
    return 1.0f - ((f32)t / 120.0f);
}

#define KGetJ(self) FL_JObj_FindJoint(&(self)->model, 0)

static inline void KJObjSetRotate(HSD_JObj* jobj, Quaternion* rot)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x290, "jobj");
    }
    if (rot == NULL) {
        __assert("jobj.h", 0x291, "rotate");
    }
    jobj->rotate = *rot;
    if (!(jobj->flags & 0x02000000)) {
        KJObjSetMtxDirty(jobj);
    }
}

static inline void KJObjSetTranslateX(HSD_JObj* jobj, f32 x)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3B8, "jobj");
    }
    jobj->translate.x = x;
    if (!(jobj->flags & 0x02000000)) {
        KJObjSetMtxDirty(jobj);
    }
}

static inline void KJObjSetTranslateZ(HSD_JObj* jobj, f32 z)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3D4, "jobj");
    }
    jobj->translate.z = z;
    if (!(jobj->flags & 0x02000000)) {
        KJObjSetMtxDirty(jobj);
    }
}

static inline void kurakko_approach(KurakkoMgr::Kurakko* self, Vec3* pos, Vec3* d, f32 s)
{
    f32 s2 = s * s;
    PSVECSubtract(pos, &self->path[0], d);
    d->y = 0.0f;
    PSVECScale(d, d, kurakko_ease(s, s2));
    PSVECAdd(d, &self->path[0], d);
}

static inline u8 kurakko_anim_done(KurakkoMgr::Kurakko* self)
{
    f32 cur = FL_JObj_GetMaxAObjFrame(KGetJ(self));
    return (FL_JObj_GetMaxAObjEndFrame(KGetJ(self)) - cur) <= 1.0f;
}

static inline KirbyHandle* kurakko_find(KurakkoMgr::Kurakko* self)
{
    KirbyHandle* cur;
    KirbyHandle* best;
    u32 bestVal;
    best = 0;
    bestVal = 0xFFFFFFFF;
    cur = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head);
    while (cur != NULL) {
        if (cur != self->owner && cur != self->target && (u8)cur->IsTargetable() && cur->GetRank() < bestVal) {
            bestVal = cur->GetRank();
            best = cur;
        }
        cur = cur->nextT();
    }
    return best;
}

static inline void kurakko_enter2(KurakkoMgr::Kurakko* self)
{
    HSD_JObj* j;
    self->timer = (u32)TopRideItem_GetDataBase()->clacco.moveFrames;
    j = KGetJ(self);
    self->path[0].x = j->translate.x;
    self->path[0].y = j->translate.y;
    self->path[0].z = j->translate.z;
    self->state = 2;
    FL_JObj_AddAnimByName(&self->model, "AC_OB12_LOOP", 1);
    self->target = kurakko_find(self);
    self->eye_weight = 0.0f;
}

static inline u8 kurakko_can_grab(KurakkoMgr::Kurakko* self, KirbyHandle* k)
{
    u8 ok;
    if (k == NULL) {
        ok = 0;
    } else if (k->IsInvincible() && self->target->GetStateKind() != 0x1C) {
        ok = 0;
    } else {
        ok = 1;
    }
    return ok;
}

static inline void kurakko_track(KurakkoMgr::Kurakko* self)
{
    f32 minZ;
    f32 x;
    f32 z;
    minZ = CourseFactory_GetCurrentInfo()->claccoZLimit;
    z = self->target->GetPos().z;
    if (z < minZ) {
        z = minZ;
    }
    x = self->target->GetPos().x;
    KJObjSetTranslateX(KGetJ(self), x);
    KJObjSetTranslateZ(KGetJ(self), z);
}

static inline void kurakko_cam(KurakkoMgr::Kurakko* self)
{
    Vec tr(KGetJ(self)->translate.x, KGetJ(self)->translate.y, KGetJ(self)->translate.z);
    Vec v(self->target->GetPos().x, self->target->GetPos().y, self->target->GetPos().z);
    v.y = v.y - 1.0f;
    self->elec.SetEnds(tr, v);
    self->elec.SetRadii(1.0f, 1.0f);
}

static inline void kurakko_aim(KurakkoMgr::Kurakko* self)
{
    KirbyHandle* k = self->target;
    if (k != NULL) {
        HSD_JObj* j2;
        Vec3 d;
        Vec3 r = *(Vec3*)&KGetJ(self)->rotate;
        j2 = KGetJ(self);
        PSVECSubtract(&k->GetPos(), &j2->translate, &d);
        FL_InverseRotate(&d, &r);
        PSVECScale(&d, &d, KGetJ(self)->scale.x);
        KJObjSetTranslate(self->sparkTopJobj_, &d);
    }
}

void KurakkoMgr_Kurakko_Update(KurakkoMgr::Kurakko* self, bool replay)
{
    Vec3 p;
    Vec3 rot;
    f32 flash;
    f32 t25;
    f32 t5;
    /* tested as a byte: a bool result here, the C definer returns BOOL */
    if ((u8)FL_CalcBillboardAngles(&rot, &self->billboard_rot) != 0) {
        KJObjSetRotate(KGetJ(self), (Quaternion*)&rot);
    }
    switch (self->state) {
    case 0: {
        f32 t;
        t = 1.0f - ((f32)self->timer / TopRideItem_GetDataBase()->clacco.riseFrames);
        kurakko_spline_pos(self, t, &p);
        KJObjSetTranslate(KGetJ(self), &p);
        Vec3 s = { 1.0f, 1.0f, 1.0f };
        PSVECScale(&s, &s, (t * TopRideItem_GetDataBase()->clacco.scaleAdd) + TopRideItem_GetDataBase()->clacco.scaleInit);
        KJObjSetScale(KGetJ(self), &s);
        if (self->timer == 0xC) {
            FL_JObj_AddAnimByName(&self->model, "AC_OB12_START", 1);
        }
        if (self->timer != 0) {
            self->timer = self->timer - 1;
        } else {
            kurakko_enter1(self);
        }
        break;
    }
    case 1:
        if (kurakko_anim_done(self)) {
            kurakko_enter2(self);
        }
        break;
    case 2:
        if (self->target != NULL) {
            Vec3 pos = self->target->GetPos();
            f32 t = (f32)self->timer / TopRideItem_GetDataBase()->clacco.moveFrames;
            f32 s = 1.0f - t;
            f32 minZ;
            Vec3 d;
            kurakko_approach(self, &pos, &d, s);
            minZ = CourseFactory_GetCurrentInfo()->claccoZLimit;
            if (d.z < minZ) {
                d.z = minZ;
            }
            KJObjSetTranslate(KGetJ(self), &d);
        }
        if (self->timer != 0) {
            self->timer = self->timer - 1;
        } else if (self->target != NULL) {
            if (kurakko_can_grab(self, self->target)) {
                kurakko_enter4(self);
            } else {
                self->timer = 0x258;
                self->state = 3;
            }
        } else {
            kurakko_enter5(self);
        }
        break;
    case 3:
        if (kurakko_can_grab(self, self->target)) {
            kurakko_enter4(self);
        } else {
            if (self->timer != 0) {
                self->timer = self->timer - 1;
            } else {
                kurakko_enter2(self);
            }
            kurakko_track(self);
        }
        break;
    case 4: {
        kurakko_track(self);
        self->elec.armed = 1;
        kurakko_cam(self);
        self->elec.endFrame = 0xA;
        if (kurakko_anim_done(self)) {
            u32 old;
            u32 lim;
            self->elec.armed = 0;
            lim = (u32)TopRideItem_GetDataBase()->clacco.attackMax;
            old = self->attack_count;
            self->attack_count = old + 1;
            if (old >= lim || HSD_Randf() > (0.01f * TopRideItem_GetDataBase()->clacco.reattackRate)) {
                kurakko_enter5(self);
            } else {
                kurakko_enter2(self);
            }
        }
        break;
    }
    case 5: {
        Vec3 dc = self->center;
        dc.y += 100.0f;
        t5 = 1.0f - ((f32)self->timer / 160.0f);
        t25 = t5 * t5;
        PSVECSubtract(&dc, &self->path[0], &p);
        PSVECScale(&p, &p, kurakko_ease(t5, t25));
        PSVECAdd(&p, &self->path[0], &p);
        KJObjSetTranslate(KGetJ(self), &p);
        if (self->timer != 0) {
            self->timer = self->timer - 1;
        } else {
            self->finished = 1;
        }
        if (self->timer <= 0x28) {
            Vec3 s = { 1.0f, 1.0f, 1.0f };
            PSVECScale(&s, &s, ((0.1f + (f32)self->timer) / 40.0f) * (TopRideItem_GetDataBase()->clacco.scaleInit + TopRideItem_GetDataBase()->clacco.scaleAdd));
            KJObjSetScale(KGetJ(self), &s);
        }
        break;
    }
    }
    HSD_JObjAnimAll(KGetJ(self));
    KurakkoMgr_Kurakko_UpdateEye(self);
    if (self->state == 4) {
        kurakko_aim(self);
    }
    if (replay == 0 && kcfg()->cameraKind == 0) {
        u32 t8 = self->frame;
        flash = 0.0f;
        if (t8 <= 0x78) {
            flash = kurakko_fade(t8);
        } else if (self->state == 5 && self->timer <= 0x78) {
            flash = kurakko_fade(self->timer);
        }
        (dynamic_cast<GameCameraStd*>(Singleton<GameCameraStd>::instance))->followBlend = flash;
    }
    self->frame = self->frame + 1;
}

} /* extern "C" */
