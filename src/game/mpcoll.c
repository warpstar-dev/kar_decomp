#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/mpcoll.h"
#include "game/lbkdcoll.h"
#include "game/grglobal.h"

void mpInit(void) {
    mpcoll_Init();
}

HSD_ObjAllocData mpcoll_handle_pool;
HSD_ObjAllocData mpcoll_sphere_shape_pool;
HSD_ObjAllocData mpcoll_sphere_ctrl_seg_pool;
HSD_ObjAllocData mpcoll_sphere_rough_check_pool;
struct MpColl* mpcollFirstCollObj;
struct LbKdColl* mpcollKdColl;

void mpcoll_Init(void) {
    mpcollFirstCollObj = NULL;
    HSD_ObjAllocInit(&mpcoll_handle_pool, 0x350, 4);
    HSD_ObjAllocInit(&mpcoll_sphere_shape_pool, 0x4C, 4);
    HSD_ObjAllocInit(&mpcoll_sphere_ctrl_seg_pool, 0x16C, 4);
    HSD_ObjAllocInit(&mpcoll_sphere_rough_check_pool, 0x30, 4);
    mpcoll_InitReportPool();
    lbKdCollInit();
    mpcollKdColl = lbKdCollCreate();
}

MpColl* mpAllocColl(struct HSD_GObj* owner)
{
    MpColl* p = HSD_ObjAlloc(&mpcoll_handle_pool);
    p->next = mpcollFirstCollObj;
    mpcollFirstCollObj = p;
    p->owner = owner;
    p->contacts.report = mpcoll_AllocReport();
    return p;
}

void mpClearContacts(MpColl* p)
{
    mpcollreport_ClearAllContacts(p->contacts.report);
    mpcollreport_ClearFaceHistory(&p->contacts.report->history);
    p->var_broke_yaku = 0;
    p->break_speed_loss = 0.0f;
}

void mpResetAllContacts(MpColl* p)
{
    mpcollreport_ClearAllContacts(p->contacts.report);
    mpcollreport_ClearFaceHistory(&p->contacts.report->history);
    p->var_broke_yaku = 0;
    p->break_speed_loss = 0.0f;
    mpClearZoneContacts(p);
    mpClearSavedRailContact(p);
    mpClearCtrlSegHits(p);
    mpClearSphereRoughCheckHits(p);
}

void mpRollContacts(MpColl* p)
{
    mpcollreport_ResetContactsPreserveBest(p->contacts.report);
    mpcollreport_RollCurrentFaceToPrevious(&p->contacts.report->history);
    p->var_broke_yaku = 0;
    p->break_speed_loss = 0.0f;
    mpClearZoneContacts(p);
    mpClearSavedRailContact(p);
    mpClearCtrlSegHits(p);
    mpClearSphereRoughCheckHits(p);
}

void mpClearContactLists(MpColl* p)
{
    mpcollreport_ClearContactLists(p->contacts.report);

    p->var_broke_yaku = 0;
    p->break_speed_loss = 0.0f;
    mpClearZoneContacts(p);
    mpClearSavedRailContact(p);
    mpClearCtrlSegHits(p);
    mpClearSphereRoughCheckHits(p);
}

void mpFreeMpColl(MpColl* obj)
{
    MpColl* p;
    if (mpcollFirstCollObj == obj) {
        mpcollFirstCollObj = obj->next;
    } else {
        for (p = mpcollFirstCollObj; p != NULL; p = p->next) {
            if (p->next == obj) {
                p->next = obj->next;
                goto end;
            }
        }
        OSReport("not find FreeMpColl!! mcp = %x\n", obj);
        __assert("mpcoll.c", 0x116, "0");
    }
end:
    mpcoll_FreeReport(obj->contacts.report);
    HSD_ObjFree(&mpcoll_handle_pool, obj);
}

MpColl* mpcoll_GetFirstCollObj(void)
{
    return mpcollFirstCollObj;
}

void mpcoll_UpdateSphereAabb(MpColl* p)
{
    Vec3 t;
    MpCollSphere* q;
    q = mpCollGetSphere(p);
    t.x = p->pos.x + p->vel.x;
    t.y = p->pos.y + p->vel.y;
    t.z = p->pos.z + p->vel.z;
    mpresponse_BuildSweptSphereAabbCenterExtents(&p->pos, &t, &p->aabb, q->radius_start, q->radius_end);
}

BOOL mpIsBreakJointFace(MpColl* p, GrColl* coll, s32 face)
{
    BOOL r = FALSE;
    if (p->break_joint_enabled && coll->face[face].joint->type == 3) {
        r = TRUE;
    }
    return r;
}

static inline s32 isMoving(MpColl* c)
{
    MpCollSphere* q = mpCollGetSphere(c);
    return !(q->radius_start == q->radius_end);
}

f32 mpcoll_GetSphereRadius(MpColl* c, f32 t)
{
    MpCollSphere* r = mpCollGetSphere(c);
    f32 m = isMoving(c);
    if (m) {
        return t * (r->radius_end - r->radius_start) + r->radius_start;
    }
    return r->radius_start;
}
