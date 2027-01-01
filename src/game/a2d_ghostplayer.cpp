/*
 * GhostPlayer: the ctor, GhostPlayer_FinishLap, GhostPlayer_Update, Vec3_Lerp, and the Vector<GhostPoint> members the file
 * instantiates (assign, insert, reserve). The GameCamera and Singleton<GhostPlayer> records GhostPlayer_Update's cast needs
 * are written out.
 */
#include "types.h"
#include "game/a2d_vec3.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "msl/math.h"
#include "game/fl_jobj.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_texture.h"
#include "game/fl_scene.h"
#include "game/a2d_effector.h"
#include "game/a2d_ghostplayer.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/kar_cpp.h"
#include "game/mnglobal.h"

/* Heading of the lerped forward vector; built field by field (x, then z through a local) for the target's load order and colours. */
static inline void setHeading(Vec3* d, const Vec3& o)
{
    f32 z;
    d->x = o.x;
    z = o.z;
    d->y = o.y;
    d->z = z;
}

/* GhostPlayer: game/a2d_ghostplayer.h */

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
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void HSD_JObjSetTranslate(HSD_JObj* jobj, Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate = *translate;
    HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetScale(HSD_JObj* jobj, Vec3* scale)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x316, "jobj");
    }
    if (scale == NULL) {
        __assert("jobj.h", 0x317, "scale");
    }
    jobj->scale = *scale;
    HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetRotationY(HSD_JObj* jobj, f32 y)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2B8, "jobj");
    }
    if (jobj->flags & 0x20000) {
        __assert("jobj.h", 0x2B9, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    }
    jobj->rotate.y = y;
    HSD_JObjSetMtxDirty(jobj);
}

GhostPlayer::GhostPlayer(ArcHdr* arc) : model(0) {
    x2C = 0; frame = 0; bestFrame = -1; var_discardLap = 0;
    record.reserve(0x2d0);
    best.reserve(0x2d0);
    cursor = best.data;
    SceneDesc* h = FL_LoadScene(FL_ArchiveFindData(arc, "GHOST.tm"));
    model = kar::auto_ptr<FL_JObj>(new FL_JObj(FL_GetSceneModel(h, 0)));
    FL_JObj_AddAnimByIndex(model.get(), 0, 1);
    HSD_ForeachAnim(((void**)model.get())[1], 6, 0xffff, (void*)HSD_AObjSetRate, 1, 1.0);
    {
        HSD_JObjSetScale(FL_JObj_FindJoint(model.get(), 0), (Vec3*)&Vec(0.2f, 0.2f, 0.2f));
    }
    consDirJoint = FL_JObj_FindJoint(model.get(), "CONS_DIR_NULL");
    arrowJoint = FL_JObj_FindJoint(model.get(), "arrow_null");
}

/* a lap ends (Update__14GameModeNormalFv, when the rider's lap count went up): a faster lap replaces `best`, then the record restarts
 * and the cursor goes back to best's start */
extern "C" void GhostPlayer_FinishLap(GhostPlayer* s)
{
    if (s->var_discardLap == 0 && s->frame < s->bestFrame) {
        s->best.clear();
        s->best = s->record;
        s->bestFrame = s->frame;
    }
    s->record.clear();
    s->cursor = s->best.data;
    s->frame = 0;
    s->var_discardLap = 0;
}

/* the GameCamera RTTI names (GhostPlayer_Update's dynamic_cast; the records sit at .sdata 0x805D9580 / 0x805D9588) */

static inline void addPt(GhostPlayer* t, const Vec3* pos, const Vec3* dir)
{
    if (t->frame % 5 == 0 && t->record.size < t->record.cap) {
        t->record.push_back(GhostPoint(*pos, atan2(dir->x, dir->z)));
    }
}

static inline const Vec3* rotv(const Vec3& v, Mtx m, const Vec3* up, GhostPoint* p, f32 ang)
{
    PSMTXRotAxisRad(m, up, ang);
    PSMTXMultVec(m, (Vec3*)&v, (Vec3*)&v);
    return &v;
}

extern "C" void GhostPlayer_Update(GhostPlayer* t, const Vec3* pos, const Vec3* dir)
{
    if (t->best.size != 0) {
        if (t->cursor < t->best.data + t->best.size) {
            Mtx m2;
            Mtx m1;
            if (t->frame % 5 == 0 && t->record.size < t->record.cap) {
                t->record.push_back(GhostPoint(*pos, atan2(dir->x, dir->z)));
                t->cursor++;
            }
            if (t->cursor != t->best.data) {
                f32 f = (f32)(t->frame - t->frame / 5 * 5) / 5.0f;
                Vec cur;
                Vec up(0.0f, 1.0f, 0.0f);
                cur = Vec3_Lerp(t->cursor[-1].pos, t->cursor->pos, f);
                Vec3 d;
                setHeading(&d, Vec3_Lerp(*rotv(Vec(0.0f, 0.0f, 1.0f), m2, &up, t->cursor, t->cursor[-1].ang), *rotv(Vec(0.0f, 0.0f, 1.0f), m1, &up, t->cursor, t->cursor->ang), f));
                HSD_JObjSetTranslate((HSD_JObj*)FL_JObj_FindJoint(t->model.get(), 0), &cur);
                Vec eye;
                HSD_CObjGetEyePosition((dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance))->cobj, &eye);
                HSD_JObjSetTranslate(t->consDirJoint, &eye);
                HSD_JObjSetRotationY(t->arrowJoint, 3.1415927f + (f32)atan2(d.x, d.z));
            }
        }
    } else {
        addPt(t, pos, dir);
    }
    t->model->anim();
    t->frame++;
}

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

static inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

Vec Vec3_Lerp(const Vec3& a, const Vec3& b, f32 t)
{
    return b * t + a * (1.0f - t);
}

/* the dtors: out of line in the game-mode file; here they bring GhostPlayer's tables, which the linker drops as duplicates */
inline GhostPlayer::~GhostPlayer() {}
