/* Kirby's joint animation player KirbyJointAnim (update / set anim / set frame, the blend walks KirbyJointAnim_BlendJoints /
 * KirbyJointAnim_BlendChildren) and the ctor of its name -> animation map, KirbyJointAnimMap::KirbyJointAnimMap */
#include "types.h"
#include "game/fl_texture.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/lbairride.h"
#include "msl/string.h"
#include "game/heap.h"
#include "game/kar_vector.h"
#include "game/a2d_dashbord.h"
#include "game/mnglobal.h"
#include "game/fl_jobj.h"
#include "game/fl_scene.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kirbyjointanim.h"

extern "C" {
void HSD_JObjWalkTree(void*, void (*)(HSD_JObj*), void*);

void KirbyJointAnim_BlendJoints(HSD_JObj* ijobj, HSD_JObj* tjobj, HSD_JObj* ojobj, f32 t)
{
    if (ijobj != NULL && tjobj != NULL && ojobj != NULL) {
        HSD_JObj* i;
        HSD_JObj* tj;
        HSD_JObj* o;

        if (ijobj->parent == NULL) {
            __assert("a2d_kirbyjointanim.cpp", 0x29, "ijobj->parent");
        }
        if (tjobj->parent == NULL) {
            __assert("a2d_kirbyjointanim.cpp", 0x2A, "tjobj->parent");
        }
        if (ojobj->parent == NULL) {
            __assert("a2d_kirbyjointanim.cpp", 0x2B, "ojobj->parent");
        }
        lbBlendJObjSRT(tjobj, ijobj, ojobj, 1.0f - t, t);
        if (!(ojobj->flags & JOBJ_INSTANCE)) {
            for (i = ijobj->child, tj = tjobj->child, o = ojobj->child; o != NULL;
                 i = i->next, tj = tj->next, o = o->next) {
                KirbyJointAnim_BlendJoints(i, tj, o, t);
            }
        }
    }
}

/* the child walk of KirbyJointAnim_BlendJoints (KirbyJointAnim_Update's blend); not an auto-inline candidate: blend, which calls it,
 * inlines into KirbyJointAnim_Update in the binary only while this call stays a call */
void KirbyJointAnim_BlendChildren(HSD_JObj* a, HSD_JObj* b, HSD_JObj* c, f32 f)
{
    HSD_JObj* x;
    HSD_JObj* y;
    HSD_JObj* z;
    if (a != NULL && b != NULL && c != NULL) {
        for (x = a->child, y = b->child, z = c->child; z != NULL; x = x->next, y = y->next, z = z->next) {
            KirbyJointAnim_BlendJoints(x, y, z, f);
        }
    }
}

/* an HSD_JObjWalkTree callback (KirbyJointAnim_Update / KirbyJointAnim_SetAnim / KirbyJointAnim_SetFrame): a joint that uses a quaternion goes back to
 * Euler angles, zeroed */
void KirbyJointAnim_ClearQuaternion(HSD_JObj* s)
{
    if (s->flags & JOBJ_USE_QUATERNION) {
        s->flags &= ~JOBJ_USE_QUATERNION;
        s->rotate.x = 0.0f;
        s->rotate.y = 0.0f;
        s->rotate.z = 0.0f;
    }
}
}

extern "C" {
u32 KirbyJointAnim_Count; /* the KirbyJointAnims alive */
KirbyJointAnimMap* KirbyJointAnim_SharedMap;
}

extern "C" void KirbyJointAnim_Update(KirbyJointAnim* ja) {
    u32 total;
    u32 frame;
    const char* id;
    HSD_AnimJoint* anim;
    FL_JObj* from;
    FL_JObj* to;
    void* a;
    void* b;

    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(ja->model, 0), 8);
    if (ja->blending) {
        frame = ja->frame;
        total = ja->blend;
        if (frame > total) {
            ja->blending = 0;
            id = ja->blend_name;
            anim = (*KirbyJointAnim_SharedMap)[id].ajoint;
            HSD_JObjAddAnimAll(FL_JObj_FindJoint(ja->model, 0), anim, 0, 0);
            HSD_JObjReqAnimAllByFlags(FL_JObj_FindJoint(ja->model, 0), 1, 0.0f);
            HSD_JObjWalkTree(FL_JObj_FindJoint(ja->model, 0), KirbyJointAnim_ClearQuaternion, 0);
            HSD_JObjAnimAll(FL_JObj_FindJoint(ja->model, 0));
        } else {
            from = ja->from.get();
            to = ja->to.get();
            KirbyJointAnim_BlendChildren(FL_JObj_FindJoint(to, 0), FL_JObj_FindJoint(from, 0), FL_JObj_FindJoint(ja->model, 0), (f32)frame / (f32)total);
        }
        ja->frame++;
    } else {
        ja->model->anim();
    }
}

extern "C" {
static inline void link_SetAnim(FL_JObj* a, FL_JObj* b)
{
    HSD_JObj* jb = FL_JObj_FindJoint(b, 0);
    KirbyJointAnim_CopyTreeSRT(FL_JObj_FindJoint(a, 0), jb);
}

void KirbyJointAnim_SetAnim(KirbyJointAnim* ja, char* name, u32 blend)
{
    const char* key;
    HSD_AnimJoint* anim;
    HSD_JObjResetRST(ja->from->jobj, ja->from->desc->joint);
    HSD_JObjResetRST(ja->to->jobj, ja->to->desc->joint);
    ja->name = name;
    key = name;
    anim = (*KirbyJointAnim_SharedMap)[key].ajoint;
    if (blend == 0) {
        blend = 1;
    }
    if (blend != 0) {
        if (ja->blend_name != NULL && strcmp(ja->blend_name, name) == 0) {
            return;
        }
        ja->blend = blend;
        ja->frame = 0;
        ja->blending = 1;
        link_SetAnim(ja->from.get(), ja->model);
        HSD_JObjAddAnimAll(FL_JObj_FindJoint(ja->to.get(), 0), anim, 0, 0);
        HSD_JObjReqAnimAllByFlags(FL_JObj_FindJoint(ja->to.get(), 0), 1, 0.0f);
        HSD_JObjAnimAll(FL_JObj_FindJoint(ja->to.get(), 0));
        ja->blend_name = name;
    } else {
        HSD_JObjAddAnimAll(FL_JObj_FindJoint(ja->model, 0), anim, 0, 0);
        HSD_JObjReqAnimAllByFlags(FL_JObj_FindJoint(ja->model, 0), 1, 0.0f);
        HSD_JObjWalkTree(FL_JObj_FindJoint(ja->model, 0), KirbyJointAnim_ClearQuaternion, 0);
        HSD_JObjAnimAll(FL_JObj_FindJoint(ja->model, 0));
    }
}
static inline void link(FL_JObj* a, FL_JObj* b) { KirbyJointAnim_CopyTreeSRT(FL_JObj_FindJoint(a, 0), FL_JObj_FindJoint(b, 0)); }

void KirbyJointAnim_SetFrame(KirbyJointAnim* ja, u32 blend, f32 frame) {
    if (blend != 0) {
        ja->blend = blend;
        ja->frame = 0;
        ja->blending = 1;
        link(ja->to.get(), ja->model);
        link(ja->from.get(), ja->model);
        FL_JObj_SetAllAObjFrameByFlags(FL_JObj_FindJoint(ja->to.get(), 0), 0x20, frame);
        HSD_JObjWalkTree(FL_JObj_FindJoint(ja->to.get(), 0), KirbyJointAnim_ClearQuaternion, 0);
        HSD_JObjAnimAll(FL_JObj_FindJoint(ja->to.get(), 0));
    } else {
        HSD_ForeachAnim(ja->model->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, frame);
    }
}
}

/* KirbyJointAnimMap::KirbyJointAnimMap = the ctor of KirbyJointAnim's name -> animation map (KirbyJointAnim_ctor builds
 * it once into KirbyJointAnim_SharedMap): it loads the 15 archives "AC0000.tm".. named in the a2d_kirbyjointanim.cpp
 * string pool into a vector, then for every name of the NULL-terminated table names stores the joints of the first
 * archive that has any for that name (FL_FindModelAnims) in map[name]. */

static inline DynamicModelDesc* firstModel(SceneDesc* p) {
    DynamicModelDesc** q = p->models;
    if (q == NULL || *q == NULL) return 0;
    return *q;
}

static inline void scanJointNames(KirbyJointAnimMap* self, Vector<void*>* v, const char** p, HSD_AnimJoint** pa, HSD_MatAnimJoint** pb, HSD_ShapeAnimJoint** pc) {
    u32 i;
    u32 off;
    for (off = i = 0; i < v->size; off += 4, i++) {
        FL_FindModelAnims(firstModel(*(SceneDesc**)((u8*)v->data + off)), *p, pa, pb, pc);
        {
            HSD_AnimJoint* av = *pa;
            if (av != NULL || *pb != NULL || *pc != NULL) {
                HSD_ShapeAnimJoint* cv = *pc;
                HSD_MatAnimJoint* bv = *pb;
                KirbyJointAnimMapValue& r = (*self)[*p];
                r.ajoint = av;
                r.mjoint = bv;
                r.sjoint = cv;
                return;
            }
        }
    }
}
KirbyJointAnimMap::KirbyJointAnimMap(ArcHdr* arg)
{
    u32 i;
    const char** p;
    HSD_AnimJoint* a;
    HSD_MatAnimJoint* b;
    HSD_ShapeAnimJoint* c;

    const char* names[73] = {
        "AC_1PCOLOR",
        "AC_2PCOLOR",
        "AC_3PCOLOR",
        "AC_4PCOLOR",
        "AC_RUN_LOOP",
        "AC_RUN_R_END",
        "AC_RUN_R",
        "AC_RUN_L_END",
        "AC_RUN_L",
        "AC_RUN_HURI",
        "AC_RUN_HURI2",
        "AC_PUSH_START",
        "AC_PUSH",
        "AC_PUSH_END",
        "AC_RUN_PUSH_R",
        "AC_RUN_PUSH_R_END",
        "AC_RUN_PUSH_L",
        "AC_RUN_PUSH_L_END",
        "AC_DUSH_1",
        "AC_DUSH_2",
        "AC_DUSH_3",
        "AC_DUSH_2_SPEEDUP",
        "AC_DUSH_3_SPEEDUP",
        "AC_SPINATTACK_R_START",
        "AC_SPINATTACK_R_LOOP",
        "AC_SPINATTACK_R_END",
        "AC_SPINATTACK_L_START",
        "AC_SPINATTACK_L_LOOP",
        "AC_SPINATTACK_L_END",
        "AC_SPIN_R1",
        "AC_SPIN_R2",
        "AC_SPIN_R3",
        "AC_SPIN_L1",
        "AC_SPIN_L2",
        "AC_SPIN_L3",
        "AC_JUMP_START",
        "AC_JUMP_END",
        "AC_TOBASARE",
        "AC_CRASH1",
        "AC_CRASH2",
        "AC_CRASH3",
        "AC_FIRECRASH",
        "AC_SIBIRE",
        "AC_FLAT_START",
        "AC_FLAT_LOOP",
        "AC_FLAT_END",
        "AC_WINDFRONT_LOOP",
        "AC_WINDAFTER_LOOP",
        "AC_MACRON_START",
        "AC_MACRON_END",
        "AC_FDRILL_START",
        "AC_FDRILL_END",
        "AC_FDRILL_HIT",
        "AC_MISS_RUN_LOOP",
        "AC_MISS_RUN_R",
        "AC_MISS_RUN_L",
        "AC_MISS_START",
        "AC_MISS_FIRE",
        "AC_MISS_RUN_R_END",
        "AC_MISS_RUN_L_END",
        "AC_MISS_PUSH_START",
        "AC_MISS_PUSH",
        "AC_GRE_RUN_LOOP",
        "AC_GRE_RUN_R",
        "AC_GRE_RUN_L",
        "AC_GRE_START",
        "AC_GRE_FIRE",
        "AC_GRE_RUN_R_END",
        "AC_GRE_RUN_L_END",
        "AC_GRE_PUSH_START",
        "AC_GRE_PUSH",
        "AC_PANIC",
        0,
    };
    Vector<void*> v;
    {
    HeapGuard guard;
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0000.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0001.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0002.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0005.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0006.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0007.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0100.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0101.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0102.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0103.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0104.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0105.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0301.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0308.tm")));
    v.push_back(FL_LoadScene(FL_ArchiveFindData(arg, "AC0307.tm")));
    }
    for (p = names; *p != NULL; p++) {
        scanJointNames(this, &v, p, &a, &b, &c);
    }
}
