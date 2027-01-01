/*
 * CpuObstacleMgr: the obstacles the CPU players steer around, and the handle their owners keep. Behind the last function
 * stand the instances of the manager's list (game/a2d_objlist.h): remove_if, insert and the node pool's alloc.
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
#include "game/fl_jobj.h"
#include "game/fl_texture.h"
#include "game/mnglobal.h"
#include "game/a2d_effector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kurakko.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_weaponlists.h"
#include "game/a2d_sector.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_gameobjdtors.h"

/* instantiated here, ahead of their first use: a function that is the first to use an instance is written out after the next one */
template class kar::mem_fun_ref_t<bool, CpuObstacleMgr::CpuObstacle>;
template class kar::mem_fun_ref_t<void, CpuObstacleMgr::CpuObstacle>;

typedef ObjList<CpuObstacleMgr::CpuObstacle, 32>::iterator ObstacleIt;
typedef kar::mem_fun_ref_t<void, CpuObstacleMgr::CpuObstacle> ObstacleFn;

static inline ObstacleFn for_each(ObstacleIt first, ObstacleIt last, ObstacleFn f)
{
    for (; first != last; ++first) {
        f(*first);
    }
    return f;
}

/* CpuObstacleMgr's per-frame step: every obstacle follows its joint, then the ones their handle has let go of are erased */
extern "C" void CpuObstacleMgr_Update(CpuObstacleMgr* s)
{
    for_each(s->list.begin(), s->list.end(), kar::mem_fun_ref(&CpuObstacleMgr::CpuObstacle::updatePos));
    s->list.remove_if(kar::mem_fun_ref(&CpuObstacleMgr::CpuObstacle::IsReleased));
}

/* the obstacle added last */
inline CpuObstacleMgr::CpuObstacle* LastCpuObstacle() { return dynamic_cast<CpuObstacleMgr::CpuObstacle*>(ObjCollect<CpuObstacleMgr::CpuObstacle>::tail); }

static inline void setVec(Vec3& v, f32 x, f32 y, f32 z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

void CpuObstacleMgr::CpuObstacle::updatePos()
{
    if (jobj != NULL && active) {
        HSD_JObjSetupMatrix(jobj);
        setVec(pos, jobj->mtx[0][3], jobj->mtx[1][3], jobj->mtx[2][3]);
    }
}

inline CpuObstacleMgr::CpuObstacle::CpuObstacle(s32 id_, HSD_JObj* jobj_, f32 radius_)
{
    pos.z = 0.0f;
    pos.y = 0.0f;
    pos.x = 0.0f;
    jobj = jobj_;
    radius = radius_;
    id = id_;
    active = 1;
    released = 0;
    updatePos();
}

/* CpuObstacleHandle's ctor (the __construct_array ctor of CpuObstacle users): no item yet */
CpuObstacleHandle::CpuObstacleHandle() : item(0) {}

/* CpuObstacleHandle's dtor: the handle's item is the CpuObstacleMgr::CpuObstacle CpuObstacleHandle_SetJObj / CpuObstacleHandle_SetPos hand out;
 * CpuObstacleHandle_Disable clears its active flag, then released is set and the handle let go */
CpuObstacleHandle::~CpuObstacleHandle()
{
    if (item != NULL) {
        CpuObstacleHandle_Disable(&item);
        item->released = 1;
        item = 0;
    }
}

inline CpuObstacleMgr* GetCpuObstacleMgr() { return dynamic_cast<CpuObstacleMgr*>(Singleton<CpuObstacleMgr>::instance); }

extern "C" void CpuObstacleHandle_SetJObj(CpuObstacleMgr::CpuObstacle** pp, s32 n, HSD_JObj* j, f32 f)
{
    if (*pp != NULL) {
        (*pp)->id = n;
        (*pp)->jobj = j;
        (*pp)->radius = f;
        CpuObstacleHandle_Enable(pp);
        (*pp)->updatePos();
    } else {
        CpuObstacleMgr* c = GetCpuObstacleMgr();
        CpuObstacleMgr::CpuObstacle* r;
        if (0x20 - c->list.size() != 0) {
            c->list.push_back(CpuObstacleMgr::CpuObstacle(n, j, f));
            r = LastCpuObstacle();
        } else {
            r = 0;
        }
        *pp = r;
    }
}

inline CpuObstacleMgr::CpuObstacle::CpuObstacle(s32 id_, const Vec3& pos_, f32 radius_)
{
    pos = pos_;
    jobj = 0;
    radius = radius_;
    id = id_;
    active = 1;
    released = 0;
}

/* the CpuObstacleHandle's fill (game/a2d_cpuobstaclehandle.h) with a fixed position: an obstacle it already holds takes the new
 * id / position / radius and is set again (CpuObstacleHandle_Enable); otherwise a new one goes to the end of CpuObstacleMgr's list
 * (at most 32) and the handle takes ObjCollect<CpuObstacleMgr::CpuObstacle>'s tail */
extern "C" void CpuObstacleHandle_SetPos(CpuObstacleMgr::CpuObstacle** handle, s32 id, Vec3* pos, f32 radius)
{
    CpuObstacleMgr* mgr;
    CpuObstacleMgr::CpuObstacle* r;
    if (*handle != NULL) {
        (*handle)->id = id;
        (*handle)->jobj = 0;
        (*handle)->pos = *pos;
        (*handle)->radius = radius;
        CpuObstacleHandle_Enable(handle);
        return;
    }
    mgr = GetCpuObstacleMgr();
    if ((u32)(32 - mgr->list.size()) != 0) {
        mgr->list.push_back(CpuObstacleMgr::CpuObstacle(id, *pos, radius));
        r = dynamic_cast<CpuObstacleMgr::CpuObstacle*>(ObjCollect<CpuObstacleMgr::CpuObstacle>::tail);
    } else {
        r = 0;
    }
    *handle = r;
}

inline CpuObstacleMgr::CpuObstacle::CpuObstacle(const CpuObstacle& o)
{
    pos = o.pos;
    jobj = o.jobj;
    radius = o.radius;
    id = o.id;
    active = o.active;
    released = o.released;
}

extern "C" void CpuObstacleHandle_Disable(CpuObstacleMgr::CpuObstacle** handle)
{
    CpuObstacleMgr::CpuObstacle* obstacle = *handle;
    if (obstacle != NULL) {
        obstacle->active = 0;
    }
}

extern "C" void CpuObstacleHandle_Enable(CpuObstacleMgr::CpuObstacle** handle)
{
    CpuObstacleMgr::CpuObstacle* obstacle = *handle;
    if (obstacle != NULL) {
        obstacle->active = 1;
    }
}

extern "C" void CpuObstacleHandle_SetId(CpuObstacleMgr::CpuObstacle** handle, s32 id)
{
    CpuObstacleMgr::CpuObstacle* obstacle = *handle;
    if (obstacle != NULL) {
        obstacle->id = id;
    }
}

extern "C" void CpuObstacleHandle_SetRadius(CpuObstacleMgr::CpuObstacle** handle, f32 radius)
{
    CpuObstacleMgr::CpuObstacle* obstacle = *handle;
    if (obstacle != NULL) {
        obstacle->radius = radius;
    }
}

extern "C" void CpuObstacleHandle_MoveTo(CpuObstacleMgr::CpuObstacle** handle, Vec3* pos)
{
    CpuObstacleMgr::CpuObstacle* obstacle = *handle;
    if (obstacle != NULL) {
        obstacle->pos.x = pos->x;
        obstacle->pos.y = pos->y;
        obstacle->pos.z = pos->z;
    }
}
