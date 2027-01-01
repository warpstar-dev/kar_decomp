#include "types.h"
#include "game/lbvector.h"
#include "game/a2d_game_lib.h"
#include "msl/math_ppc.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/state.h"
#include "game/lbairride.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/quatlib.h"
#include "game/fl_jobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/class.h"
#include "dolphin/gxcolor.h"

void* FL_InverseRotate(Vec3* v, Vec3* rot)
{
    lbVector_Rotate(v, 4, -rot->z);
    lbVector_Rotate(v, 2, -rot->y);
    lbVector_Rotate(v, 1, -rot->x);
    return v;
}

#define HSD_JObjMtxIsDirty HSD_JObjMtxIsDirty_802891C8

static inline u8 HSD_JObjMtxIsDirty(HSD_JObj* jobj)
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

static inline void HSD_JObjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline void HSD_JObjSetRotationNoChk(HSD_JObj* jobj, Quaternion* quat)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x290, "jobj");
    }
    jobj->rotate.x = quat->x;
    jobj->rotate.y = quat->y;
    jobj->rotate.z = quat->z;
    jobj->rotate.w = quat->w;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

void FL_JObj_Roll(HSD_JObj* jobj, Vec3* a, Vec3* b, f32 angle)
{
    Quaternion q;
    Quaternion r;
    Vec3 axis;
    Vec3 c;

    if (0.0f == angle) {
        return;
    }
    c.x = a->x;
    c.y = a->y;
    c.z = a->z;
    PSVECCrossProduct(&c, b, &c);
    axis.x = c.x;
    axis.y = c.y;
    axis.z = c.z;
    if (PSVECMag(&axis) <= 0.0f) {
        return;
    }
    PSVECNormalize(&axis, &axis);
    if (QuatSetUp(&axis, &q, angle) == 0) {
        return;
    }
    if (jobj->flags & 0x20000) {
        r.x = jobj->rotate.x;
        r.y = jobj->rotate.y;
        r.z = jobj->rotate.z;
        r.w = jobj->rotate.w;
    } else {
        EulerToQuat((Vec3*)&jobj->rotate, &r);
        jobj->flags |= 0x20000;
    }
    QuatMul(&q, &r, &r);
    HSD_JObjSetRotationNoChk(jobj, &r);
}
#undef HSD_JObjMtxIsDirty

#include "sysdolphin/baselib/cobj.h"
#include "game/a2d_base.h"

BOOL FL_CalcBillboardAngles(Vec3* angles, Vec3* rot)
{
    GameCamera* cam = getInstance<GameCamera>();
    HSD_CObj* cobj = cam->cobj;
    Vec3 eye;
    Vec3 up;
    Vec3 side;

    if (HSD_CObjGetEyeVector(cobj, &eye) != 0 && HSD_CObjGetUpVector(cobj, &up) != 0) {
        PSVECNormalize(&up, &up);
        eye.x = -eye.x;
        eye.y = -eye.y;
        eye.z = -eye.z;
        lbvector_CrossNormalize(&up, &eye, &side);
        if (rot != NULL) {
            lbvector_RotateAboutAxis(&up, &eye, rot->z);
            lbvector_RotateAboutAxis(&side, &eye, rot->z);
            lbvector_RotateAboutAxis(&side, &up, rot->y);
            lbvector_RotateAboutAxis(&eye, &up, rot->y);
            lbvector_RotateAboutAxis(&eye, &side, rot->x);
            lbvector_RotateAboutAxis(&up, &side, rot->x);
        }
        lbVector_EulerAnglesFromONB(angles, &eye, &side, &up);
        return TRUE;
    }
    return FALSE;
}

#include "sysdolphin/baselib/jobj.h"

extern char String__a2d_game_lib_cpp[];
extern char String__modelset[];

/* modelset: a model set (the a2d archives' DynamicModelDesc); the i-th entry of each anim list */
void FL_JObj_AddModelSetAnim(HSD_JObj* jobj, DynamicModelDesc* modelset, s32 i)
{
    HSD_AnimJoint* a;
    HSD_MatAnimJoint* b;
    HSD_ShapeAnimJoint* c;
    if (jobj == NULL) {
        __assert(String__a2d_game_lib_cpp, 0x67, "jobj");
    }
    if (modelset == NULL) {
        __assert(String__a2d_game_lib_cpp, 0x68, String__modelset);
    }
    a = modelset->anims != NULL ? modelset->anims[i] : 0;
    b = modelset->matanims != NULL ? modelset->matanims[i] : 0;
    c = modelset->shapeanims != NULL ? modelset->shapeanims[i] : 0;
    HSD_JObjAddAnimAll(jobj, a, b, c);
}

#include "sysdolphin/baselib/aobj.h"

extern "C" void FL_JObj_ReqAllAObjByFlags(void* jobj, u32 mask, f32 frame)
{
    HSD_ForeachAnim(jobj, 6, mask, HSD_AObjReqAnim, 1, frame);
}

extern "C" void FL_JObj_SetAllAObjOnceRangeByFlags(void* obj, u32 mask, f32 rewind, f32 end)
{
    HSD_ForeachAnim(obj, 6, mask, HSD_AObjClearFlags, 3, 0x20000000);
    HSD_ForeachAnim(obj, 6, mask, HSD_AObjSetRewindFrame, 1, rewind);
    HSD_ForeachAnim(obj, 6, mask, HSD_AObjSetEndFrame, 1, end);
}

extern "C" void FL_JObj_SetAllAObjLoopRangeByFlags(void* jobj, u32 mask, f32 rewind, f32 end)
{
    HSD_ForeachAnim(jobj, 6, mask, HSD_AObjSetFlags, 3, 0x20000000);
    HSD_ForeachAnim(jobj, 6, mask, HSD_AObjSetRewindFrame, 1, rewind);
    HSD_ForeachAnim(jobj, 6, mask, HSD_AObjSetEndFrame, 1, end);
}

extern "C" void FL_JObj_SetAllAObjFrameByFlags(void* jobj, u32 mask, f32 frame)
{
    HSD_ForeachAnim(jobj, 6, mask, HSD_AObjSetCurrentFrame, 1, frame);
}

extern "C" void FL_JObj_SetAllAObjRateByFlags(void* jobj, u32 mask, f32 rate)
{
    HSD_ForeachAnim(jobj, 6, mask, HSD_AObjSetRate, 1, rate);
}

extern "C" void FL_CountPlayingAObj(HSD_AObj* aobj, s32* cnt) {
    if ((HSD_AObjGetFlags(aobj) & 0x40000000) == 0) {
        (*cnt)++;
    }
}

bool FL_JObj_IsAllAObjFinished(void* jobj)
{
    s32 found = 0;
    HSD_ForeachAnim(jobj, 6, 0xFFFF, FL_CountPlayingAObj, 2, &found);
    return found == 0;
}

extern "C" void FL_CountRewindedAObj(HSD_AObj* aobj, s32* cnt) {
    if ((HSD_AObjGetFlags(aobj) & 0x04000000) != 0) {
        (*cnt)++;
    }
}

u8 FL_JObj_IsAnyAObjRewinded(void* obj) {
    s32 found = 0;
    HSD_ForeachAnim(obj, 6, 0xFFFF, FL_CountRewindedAObj, 2, &found);
    return found != 0;
}

extern "C" void FL_MaxAObjEndFrame(HSD_AObj* aobj, f32* out)
{
    f32 v;
    if (aobj == NULL) {
        __assert("aobj.h", 0xab, "aobj");
    }
    v = aobj->end_frame;
    if (*out < v) {
        *out = v;
    }
}

f32 FL_JObj_GetMaxAObjEndFrame(HSD_JObj* p)
{
    f32 v = 0.0f;
    HSD_ForeachAnim(p, 6, 0xFFFF, FL_MaxAObjEndFrame, 2, &v);
    return v;
}

extern "C" void FL_MaxAObjFrame(HSD_AObj* aobj, f32* out)
{
    f32 v;
    if (aobj == NULL) {
        __assert("aobj.h", 0x95, "aobj");
    }
    v = aobj->curr_frame;
    if (*out < v) {
        *out = v;
    }
}

f32 FL_JObj_GetMaxAObjFrame(void* p)
{
    f32 v = 0.0f;
    HSD_ForeachAnim(p, 6, 0xFFFF, FL_MaxAObjFrame, 2, &v);
    return v;
}

#define find1 find1_80289A1C
#define find2 find2_80289A1C

/* The FL_JObj_FindJoint-style walks: the joint desc tree (HSD_Joint) and the HSD_JObj tree loaded from it, in step
 * (the same pair FL_JObj_FindByName walks).  A desc's name sits in the word before it (FL_Joint_GetName). */

#define D64(n) FL_Joint_GetName(n)

static inline char* getName(HSD_Joint* p)
{
    char* r;
    if ((r = *(char**)((u8*)p - 4)) != NULL) {
        return r;
    }
    return "";
}

#define BODY(GETNAME, SUB)                                  \
    HSD_JObj* r;                                               \
    if (FL_GlobMatch(name, GETNAME(n))) {                    \
        return j;                                           \
    }                                                       \
    if (n->child != NULL) {                                 \
        r = SUB(n->child, j->child, name);                  \
        if (r != NULL) {                                    \
            return r;                                       \
        }                                                   \
    }                                                       \
    if (n->next != NULL) {                                  \
        r = SUB(n->next, j->next, name);                    \
        if (r != NULL) {                                    \
            return r;                                       \
        }                                                   \
    }                                                       \
    return 0;

static inline HSD_JObj* find2(HSD_Joint* n, HSD_JObj* j, char* name)
{
    BODY(D64, FL_Joint_FindJObj)
}

static inline HSD_JObj* find1(HSD_Joint* n, HSD_JObj* j, char* name)
{
    BODY(getName, find2)
}

HSD_JObj* FL_Joint_FindJObj(HSD_Joint* n, HSD_JObj* j, char* name)
{
    BODY(getName, find1)
}
#undef find1
#undef find2

char* FL_Joint_GetName(void* n)
{
    if (((char**)n)[-1] != NULL) {
        return ((char**)n)[-1];
    }
    return "";
}

/* The same walk over the joint desc tree, matching the names of each joint's DObj descs (HSD_Joint.u; the name in
 * the word before each desc), the HSD_JObj tree carried along. */

static inline char* attrName(HSD_DObjDesc* a)
{
    return ((char**)a)[-1] ? ((char**)a)[-1] : "";
}

static inline HSD_DObjDesc* find2(HSD_Joint* n, HSD_JObj* r, char* name)
{
    HSD_DObjDesc* a;

    for (a = n->u.dobjdesc; a != NULL; a = a->next) {
        if (FL_GlobMatch(name, FL_DObjDesc_GetName(a))) {
            return a;
        }
    }
    if (n->child != NULL && (a = FL_Joint_FindDObjDesc(n->child, r->child, name)) != NULL) {
        return a;
    }
    if (n->next != NULL) {
        return FL_Joint_FindDObjDesc(n->next, r->next, name);
    }
    return 0;
}

static inline HSD_DObjDesc* find1(HSD_Joint* n, HSD_JObj* r, char* name)
{
    HSD_DObjDesc* a;

    for (a = n->u.dobjdesc; a != NULL; a = a->next) {
        if (FL_GlobMatch(name, attrName(a))) {
            return a;
        }
    }
    if (n->child != NULL && (a = find2(n->child, r->child, name)) != NULL) {
        return a;
    }
    if (n->next != NULL) {
        return find2(n->next, r->next, name);
    }
    return 0;
}

HSD_DObjDesc* FL_Joint_FindDObjDesc(HSD_Joint* n, HSD_JObj* r, char* name)
{
    HSD_DObjDesc* a;

    for (a = n->u.dobjdesc; a != NULL; a = a->next) {
        if (FL_GlobMatch(name, attrName(a))) {
            return a;
        }
    }
    {
        char* k0 = name;
        char* k = k0;

        if (n->child != NULL && (a = find1(n->child, r->child, k)) != NULL) {
            return a;
        }
        if (n->next != NULL) {
            return find1(n->next, r->next, k);
        }
    }
    return 0;
}

char* FL_DObjDesc_GetName(HSD_DObjDesc* p) { char* r = ((char**)p)[-1]; if (r != NULL) return r; return ""; }

HSD_Joint* FL_Joint_FindByJObj(HSD_Joint* n, HSD_JObj* j, HSD_JObj* target)
{
    HSD_Joint* r;

    if (j == target) {
        return n;
    }
    if (n->child != NULL) {
        r = FL_Joint_FindByJObj(n->child, j->child, target);
        if (r != NULL) {
            return r;
        }
    }
    if (n->next != NULL) {
        return FL_Joint_FindByJObj(n->next, j->next, target);
    }
    return 0;
}

#include "game/a2d_kirby.h"   /* FL_JObj: desc at +8, its first word the HSD_Joint root */

HSD_JObj* FL_JObj_FindJointUnder(FL_JObj* self, HSD_JObj* joint, char* name)
{
    HSD_Joint* p = self->desc->joint;
    HSD_Joint* r = FL_Joint_FindByJObj(p, FL_JObj_FindJoint(self, 0), joint);
    if (r != NULL) {
        return FL_Joint_FindJObj(r, joint, name);
    }
    return 0;
}

char* FL_JObj_FindDObjNameUnder(FL_JObj* self, HSD_JObj* joint, char* name)
{
    HSD_Joint* p = self->desc->joint;
    HSD_Joint* r = FL_Joint_FindByJObj(p, FL_JObj_FindJoint(self, 0), joint);
    if (r != NULL) {
        HSD_DObjDesc* s = FL_Joint_FindDObjDesc(r, joint, name);
        if (s != NULL) {
            return attrName(s);
        }
    }
    return 0;
}

void FL_Joint_HideJObjs(HSD_Joint* n, HSD_JObj* j, char* name)
{
    if (FL_GlobMatch(name, FL_Joint_GetName(n))) {
        HSD_JObjSetFlagsAll((HSD_JObj*)j, 0x10);
    }
    if (n->child != NULL) {
        FL_Joint_HideJObjs(n->child, j->child, name);
    }
    if (n->next != NULL) {
        FL_Joint_HideJObjs(n->next, j->next, name);
    }
}

void FL_JObj_HideJoints(FL_JObj* p, char* a)
{
    HSD_Joint* x = p->desc->joint;
    FL_Joint_HideJObjs(x, FL_JObj_FindJoint(p, 0), a);
}

void FL_JObj_SetAllMObjFlags(HSD_JObj* j, u32 flags) {
    JObj_SetAllMOBJFlags(j, flags);
}

static inline f32 __OSu16tof32(register const u16* arg) {
    register f32 ret;
    asm { psq_l ret, 0(arg), 1, 3 }
    return ret;
}

s32 FL_RandSpread(u16 a, u16 b, u16 n) {
    u32 x = a, y = b;
    u16 s = x + y;
    s32 base;
    u16 t = s - (base = (x > y) ? (u16)(x - y) : 0);
    f32 range = __OSu16tof32(&t);
    f32 r;
    if (n != 0) {
        r = range * ((f32)HSD_Randi(n + 1) / (f32)n);
    } else {
        r = range * HSD_Randf();
    }
    base += (s32)r;
    return base;
}

u8 var_randPickUsed[32];

void FL_RandPickIndices(s32 n, s32 max, u16* out)
{
    s32 i;
    u8* used;
    if (n > max || max > 0x20) {
        __assert(String__a2d_game_lib_cpp, 0x199, "0");
    }
    used = var_randPickUsed;
    for (i = 0; (u32)i < 0x20; i++) {
        used[i] = 0;
    }
    for (i = 0; i < n; i++) {
        s32 r = HSD_Randi(max - i);
        s32 k = 0;
        u16 j;
        for (j = 0; j < 0x20; j++) {
            if (used[j] == 0) {
                if (k++ == r) {
                    used[j] = 1;
                    out[i] = j;
                    break;
                }
            }
        }
    }
}

#define ZERO_8028AEC0 0.0f
#define HALF_8028AEC0 0.5
#define THREE_8028AEC0 3.0

void FL_ProjectExtentToScreen(HSD_CObj* cobj, ProjParams* proj, Vec3* pos, f32* o1, f32* o2, f32 dx, f32 dy)
{
    Vec3 lo;
    Vec3 hi;
    Vec3 r0;
    Vec3 r1;
    f32 d;

    hi.x = pos->x;
    hi.y = pos->y;
    hi.z = pos->z;
    lo.x = hi.x;
    lo.y = hi.y;
    lo.z = hi.z;
    lo.x = (f32)(f64)hi.x - dx;
    lo.y = (f32)(f64)hi.y - dy;
    hi.x = hi.x + dx;
    hi.y = hi.y + dy;
    lbvector_ProjectWorldToScreenPV(cobj, &lo, &r0, 1, proj);
    lbvector_ProjectWorldToScreenPV(cobj, &hi, &r1, 1, proj);
    d = r0.x - r1.x;
    if (d < ZERO_8028AEC0) {
        d = -d;
    }
    *o1 = d;
    d = r0.y - r1.y;
    if (d < ZERO_8028AEC0) {
        d = -d;
    }
    *o2 = d;
    {
        f32 sq = *o1 * *o1 + *o2 * *o2;
        if (sq > 0.0f) {
            *o1 = sqrtf(sq);
        } else {
            *o1 = ZERO_8028AEC0;
        }
    }
    *o2 = *o1;
}

s32 FL_ImageCount;

/* a texture image of w x h in fmt with its buffer allocated (the refraction display's screen / map images) */
HSD_ImageDesc* FL_ImageAlloc(HSD_ImageDesc* t, u16 width, u16 height, GXTexFmt fmt)
{
    t->width = width;
    t->height = height;
    t->mipmap = 0;
    t->minLOD = 0.0f;
    t->maxLOD = 0.0f;
    t->format = fmt;
    t->image_ptr = HSD_Alloc((GXGetTexBufferSize(t->width, t->height, t->format, 0, 0) + 0x1F) & ~0x1F);
    FL_ImageCount++;
    return t;
}

void FL_ImageFree(HSD_ImageDesc* desc)
{
    if (desc->image_ptr != NULL) {
        HSD_Free(desc->image_ptr);
        desc->image_ptr = NULL;
        FL_ImageCount--;
    }
}

HSD_CObj* FL_CObjCreateOrtho(s32 w, s32 h) {
    Vec3 eye = { 0.0f, 0.0f, 1.0f };
    Vec3 interest = { 0.0f, 0.0f, 0.0f };
    HSD_RectS16 vp;
    HSD_Scissor sc;
    HSD_CObj* cobj = HSD_CObjAlloc();

    vp.xmin = 0;
    vp.xmax = w;
    vp.ymin = 0;
    vp.ymax = h;
    sc.left = 0;
    sc.right = w;
    sc.top = 0;
    sc.bottom = h;
    HSD_CObjSetProjectionType(cobj, 3);
    HSD_CObjSetViewport(cobj, &vp);
    HSD_CObjSetScissor(cobj, &sc);
    HSD_CObjSetEyePosition(cobj, &eye);
    HSD_CObjSetInterest(cobj, &interest);
    HSD_CObjSetRoll(cobj, 0.0f);
    HSD_CObjSetNear(cobj, 0.0f);
    HSD_CObjSetFar(cobj, 2.0f);
    HSD_CObjSetOrtho(cobj, 0.0f, (-480.0f), 0.0f, 640.0f);
    return cobj;
}

#define ref_DEC ref_DEC_8028B234

/* object.h's ref_DEC with a u8 result (the bool one schedules differently) */
static inline s32 ref_DEC(HSD_Obj* o)
{
    u8 ret;
    if ((ret = (o->ref_count == HSD_OBJ_NOREF))) {
        return ret;
    }
    return (u8)(o->ref_count-- == 0);
}

/* Release one reference to an HSD object; destroy it with the last one. */
void FL_Obj_Release(HSD_Obj* obj)
{
    if (obj == NULL) {
        return;
    }
    if (ref_DEC(obj)) {
        hsdDelete(obj);
    }
}
#undef ref_DEC

extern HSD_Chan var_screenDrawColorChan;
extern HSD_Chan var_screenDrawAlphaChan;

void FL_SetupScreenDraw(struct HSD_CObj* cobj)
{
    Mtx m;
    HSD_CObjSetCurrent(cobj);
    HSD_StateSetZMode(0, 7, 0);
    GXSetCurrentMtx(0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    HSD_SetupChannel(&var_screenDrawColorChan);
    HSD_SetupChannel(&var_screenDrawAlphaChan);
    HSD_StateSetNumChans(1);
}

#define WGPIPE_F32 (*(volatile f32*)0xCC008000)

static inline void pos2(f32 x, f32 y)
{
    WGPIPE_F32 = x;
    WGPIPE_F32 = y;
}

static inline void tex2(f32 s, f32 t)
{
    WGPIPE_F32 = s;
    WGPIPE_F32 = t;
}

void FL_DrawScreenQuad(f32 x, f32 y, f32 w, f32 h, f32 s0, f32 t0, f32 s1, f32 t1)
{
    f32 t;
    f32 s;
    s = s0 * s1;
    t = t0 * t1;
    GXBegin(0x80, 0, 4);
    pos2(x, -y);
    tex2(0.0f, 0.0f);
    pos2(x + w, -y);
    tex2(t, 0.0f);
    pos2(x + w, -(y + h));
    tex2(t, s);
    pos2(x, -(y + h));
    tex2(0.0f, s);
}

#include "sysdolphin/baselib/texp.h"

char String__a2d_game_lib_cpp[] = "a2d_game_lib.cpp";
char String__modelset[] = "modelset";
HSD_Chan var_screenDrawColorChan = { 0, 0, 0, { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0 }, 0, 0, 0, 0, 2, 2, 0 };
HSD_Chan var_screenDrawAlphaChan = { 0, 2, 0, { 0, 0, 0, 0xFF }, { 0, 0, 0, 0xFF }, 0, 0, 0, 0, 2, 2, 0 };
static u32 id1[4] = { 0, 1, 2, 3 };
static u32 id2[3] = { 1, 2, 3 };

#define F255 255.0f
#define D255 255.0

void FL_SetTevConstants(HSD_TECnst* clist) {
    int i;
    GXColor reg[8];
    u32 changed;

    changed = 0;

    while (clist != NULL) {
        if (clist->type != HSD_TE_CNST) {
            __assert(String__a2d_game_lib_cpp, 0x27b, "clist->type == HSD_TE_CNST");
        }
        if (clist->reg < 8) {
            changed |= 1 << clist->reg;
            if (clist->comp == HSD_TE_RGB) {
                switch (clist->ctype) {
                case HSD_TE_U8: {
                    GXColor* d;
                    GXColor col = *(GXColor*)clist->val;
                    col.a = reg[clist->reg].a;
                    d = &reg[clist->reg];
                    d->r = col.r;
                    d->g = col.g;
                    d->b = col.b;
                    d->a = col.a;
                    break;
                }
                case HSD_TE_U32: {
                    u32* ptr = (u32*)clist->val;
                    reg[clist->reg].r = ptr[0] < 0x100 ? ptr[0] : 0xFF;
                    reg[clist->reg].g = ptr[1] < 0x100 ? ptr[1] : 0xFF;
                    reg[clist->reg].b = ptr[2] < 0x100 ? ptr[2] : 0xFF;
                    break;
                }
                default: {
                    int r;
                    int g;
                    int b;
                    switch (clist->ctype) {
                    case HSD_TE_U16: {
                        u16* ptr = (u16*)clist->val;
                        r = ptr[0];
                        g = ptr[1];
                        b = ptr[2];
                        break;
                    }
                    case HSD_TE_F32: {
                        f32* ptr = (f32*)clist->val;
                        r = F255 * ptr[0];
                        g = F255 * ptr[1];
                        b = F255 * ptr[2];
                        break;
                    }
                    default: {
                        f64* ptr = (f64*)clist->val;
                        r = D255 * ptr[0];
                        g = D255 * ptr[1];
                        b = D255 * ptr[2];
                        break;
                    }
                    }
                    reg[clist->reg].r = r > 0xFF ? 0xFF : r < 0 ? 0 : r;
                    reg[clist->reg].g = g > 0xFF ? 0xFF : g < 0 ? 0 : g;
                    reg[clist->reg].b = b > 0xFF ? 0xFF : b < 0 ? 0 : b;
                }
                }
            } else {
                u8 val;
                switch (clist->ctype) {
                case HSD_TE_U8:
                    val = *(u8*)clist->val;
                    break;
                case HSD_TE_U16: {
                    int x = *(u16*)clist->val;
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                case HSD_TE_U32: {
                    int x = *(u32*)clist->val;
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                case HSD_TE_F32: {
                    int x = F255 * *(f32*)clist->val;
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                default: {
                    int x = D255 * *(f64*)clist->val;
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                }
                if (clist->reg < 4) {
                    switch (clist->idx) {
                    case 0:
                        reg[clist->reg].r = val;
                        break;
                    case 1:
                        reg[clist->reg].g = val;
                        break;
                    case 2:
                        reg[clist->reg].b = val;
                        break;
                    default:
                        reg[clist->reg].a = val;
                        break;
                    }
                } else if (clist->idx == 3) {
                    reg[clist->reg].a = val;
                } else {
                    reg[clist->reg].b = reg[clist->reg].g = reg[clist->reg].r = val;
                }
            }
        }
        clist = &clist->next->cnst;
    }
    if (changed != 0) {
        GXPixModeSync();
        for (i = 0; i < 4; i++) {
            if (changed & (1 << i)) {
                GXSetTevKColor(id1[i], reg[i]);
            }
        }
        for (i = 4; i < 7; i++) {
            if (changed & (1 << i)) {
                GXSetTevColor(id2[i - 4], reg[i]);
            }
        }
        HSD_StateInvalidate(0x10);
        GXPixModeSync();
    }
}
