/*
 * ChickMgr: the chicks of the piyorin item. Behind the last function stand the instances of the manager's
 * list (game/a2d_objlist.h): remove_if, insert, the list's ctor, and the node pool's ctor and alloc.
 */
#include "types.h"
#include "game/a2d_vec3.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "msl/tree_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/colldobjdesc.h"
#include "game/a2d_rumble.h"
#include "game/a2d_topride.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_math.h"
#include "game/fl_jobj.h"
#include "game/fl_texture.h"
#include "game/fl_scene.h"
#include "game/mnglobal.h"
#include "game/a2d_effector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "msl/math.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kurakko.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/lbarchive.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_weaponlists.h"
#include "game/a2d_sector.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_gameobjdtors.h"

/* instantiated here, ahead of its first use: a function that is the first to use an instance is written out after the next one */
template class kar::mem_fun_ref_t<bool, ChickMgr::Chick>;

typedef ChickMgr::List::iterator ChickIt;

ChickMgr::ChickMgr(ArcHdr* arc)
{
    data = FL_GetSceneModel(FL_LoadScene(FL_ArchiveFindData(arc, "OB1800.tm")), 0);
}

/* KirbyMgr's update calls it on its ChickMgr */
void ChickMgr::Update()
{
    ChickIt i = list.begin();
    ChickIt end = list.end();
    for (; i != end; ++i) {
        ChickMgr_Chick_Update(&*i);
    }
    list.remove_if(kar::mem_fun_ref(&ChickMgr::Chick::IsDead));
}

inline ChickMgr* GetChickMgr() { return dynamic_cast<ChickMgr*>(Singleton<ChickMgr>::instance); }

/* KirbyMgr's draw calls it on its ChickMgr: every chick draws its model */
void ChickMgr::Draw()
{
    ChickIt i = list.begin();
    ChickIt end = list.end();
    for (; i != end; ++i) {
        i->model.disp();
    }
}

/* how many chicks the list still takes */
inline u32 GetFreeCount(ChickMgr* self) { return 6 - self->list.size(); }

/* adds a chick (at most 6) that flies from the owner to the target */
void ChickMgr::AddChick(KirbyHandle* owner, KirbyHandle* target, u8 x2C)
{
    if (GetFreeCount(this) != 0) {
        list.push_back(ChickMgr::Chick(owner, target, x2C));
    }
}

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93). */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc) {
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR("object.h", 0x5D, j->object.ref_count != HSD_OBJ_NOREF, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}

ChickMgr::Chick::Chick(KirbyHandle* owner, KirbyHandle* target, u8 c)
    : model(GetChickMgr()->data),
      timer(TopRideItem_GetDataBase()->piyorin.chickMoveTime),
      pos(owner->GetPos()), target(target), var_playSound(c)
{
}

/* the model's animations run at one frame per frame */
static void playAnims(HSD_JObj* jobj) { HSD_ForeachAnim(jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0); }

/* the copy also scales the model to the Kirby parameter scale and starts its first animation */
ChickMgr::Chick::Chick(const Chick& o)
    : model(o.model), timer(o.timer), pos(o.pos), target(o.target), var_playSound(o.var_playSound)
{
    Vec3 scale;
    Vec3* sp;
    f32 s;
    s = Kirby_GetParam()->scale;
    scale.x = s;
    scale.y = s;
    scale.z = s;
    HSD_JObjSetScale(FL_JObj_FindJoint(&model, 0), (sp = &scale));
    FL_JObj_AddAnimByIndex(&model, 0, 1);
    playAnims(model.jobj);
}

/* ChickMgr_Chick_Update: ChickMgr::Chick's per-frame step (ChickMgr::Update runs it on every chick): fly from pos to the target Kirby
 * along HermiteVec's curve over chickMoveTime frames, facing it, then confuse it (KirbyHandle::StartConfuse). */

/* jobj.h's setter; the check of the pointer as a statement, for a local variable: the compiler folds the macro's expression */
static inline void JObjSetTranslate(HSD_JObj* jobj, Vec* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate = *translate;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline f32 GetYaw(Vec d, const Vec3* pos)
{
    PSVECSubtract(&d, pos, &d);
    return atan2(d.x, d.z);
}

extern "C" void ChickMgr_Chick_Update(ChickMgr::Chick* k) {
    f32 t = 1.0f - (f32)k->timer / TopRideItem_GetDataBase()->piyorin.chickMoveTime;
    Vec p = HermiteVec(k->pos, Vec(0.0f, 20.0f, 0.0f), k->target->GetPos(), Vec(0.0f, -20.0f, 0.0f), t);

    JObjSetTranslate(FL_JObj_FindJoint(&k->model, 0), &p);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(&k->model, 0), GetYaw(k->target->GetPos(), &k->pos));
    k->model.anim();
    if (--k->timer == 0) {
        k->target->StartConfuse(k->var_playSound);
    }
}
