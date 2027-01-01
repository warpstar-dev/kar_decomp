#include "types.h"
#include "game/sfxid.h"
#include "game/a2d_vec3.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/a2d_effector.h"
#include "game/a2d_topride.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/a2d_kirby.h" /* F32ValueOut */
#include "game/a2d_sound.h"
#include "game/fl_jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/singleton.h"
#include "game/a2d_effect.h"
#include "game/kar_cpp.h"
#include "game/kar_vec.h"
#include "game/mnglobal.h"
#include "game/fl_scene.h"
#include "game/fl_texture.h"
#include "game/colldobjdesc.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline ItemMgr* GetItemMgr() { return dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance); }
inline ItemMgr::Item* FirstItem() { return dynamic_cast<ItemMgr::Item*>(ObjCollect<ItemMgr::Item>::head); }

/* the members' dtors and ItemBall's: out of line in the game-mode file; here they bring the classes' tables, which the linker drops
 * as duplicates */
inline EffectHandle::~EffectHandle() { EffectHandle_Stop(this, 0); }
inline ItemBall::~ItemBall() {}

/* ItemBall::ItemBall(void*, s32, u8), a real C++ ctor. */

inline bool HSD_JObjMtxIsDirty(HSD_JObj* jobj)
{
    bool result;
    if (jobj == NULL) __assert("jobj.h", 0x25D, "jobj");
    result = false;
    if (!(jobj->flags & 0x800000) && (jobj->flags & 0x40)) result = true;
    return result;
}
inline void HSD_JObjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) HSD_JObjSetMtxDirtySub(jobj);
}
inline void HSD_JObjSetScale(HSD_JObj* jobj, Vec3* scale)
{
    if (jobj == NULL) __assert("jobj.h", 0x316, "jobj");
    if (scale == NULL) __assert("jobj.h", 0x317, "scale");
    jobj->scale = *scale;
    if (!(jobj->flags & 0x02000000)) HSD_JObjSetMtxDirty(jobj);
}
inline void HSD_JObjSetTranslate(HSD_JObj* jobj, Vec3* translate)
{
    if (jobj == NULL) __assert("jobj.h", 0x3A9, "jobj");
    if (translate == NULL) __assert("jobj.h", 0x3AA, "translate");
    jobj->translate = *translate;
    if (!(jobj->flags & 0x02000000)) HSD_JObjSetMtxDirty(jobj);
}

ItemBall::ItemBall(ArcHdr* arc, s32 a2, s32 a3) : model(0), timer(0), course(a2), cameraKind(a3) {
    SceneDesc* h = FL_LoadScene(FL_ArchiveFindData(arc, "OB0b00.tm"));
    model = kar::auto_ptr<FL_JObj>(new FL_JObj(FL_GetSceneModel(h, 0)));
    HSD_JObjSetScale(FL_JObj_FindJoint(model.get(), 0), (Vec3*)&Vec(0.2f, 0.2f, 0.2f));
    {
        Vec3 t;
        t.x = 0.0f;
        t.y = 100.0f;
        t.z = 0.0f;
        HSD_JObjSetTranslate(FL_JObj_FindJoint(model.get(), 0), &t);
    }
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(model.get(), 0), 0x10);
    model->anim();
}

/* TopRideItem_PartyBallUpdate: ItemBall's per-frame update. While the ball's timer runs: frames 10..80 fade the
 * standard camera's followBlend out, 80..150 lower the ball model onto the course (height per Top Ride course), 150 /
 * 191 / 255 / 317 start the model's anim sets; at 255 the ball bursts (effect 0x44 at its joint, sound 0x70019) and
 * scatters kusdama.itemCount random items (kind weighted by each kind's Kusudama probability, scale[4]) in a cone of
 * scatterAngle at scatterSpeed; 325..395 raise it again and fade the camera back, then the ball hides and stops. */

inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

/* turn v about axis by rad */
static inline void rotate(Vec* v, const Vec& axis, f32 rad)
{
    Mtx m;
    PSMTXRotAxisRad(m, &axis, rad);
    PSMTXMultVec(m, v, v);
}

/* a random item kind, weighted by each kind's Kusudama probability (scale[4]) */
static inline void RandomKind(u32& k)
{
    f32 sum;
    f32 total = 0.0f;
    for (k = 0; k < TOPRIDE_ITEM_NUM; k++) {
        total += ((ItemInfoHead*)TopRideItem_GetDataByIndex(k))->scale[4];
    }
    total *= HSD_Randf();
    sum = 0.0f;
    for (k = 0; k < TOPRIDE_ITEM_NUM; k++) {
        sum += ((ItemInfoHead*)TopRideItem_GetDataByIndex(k))->scale[4];
        if (sum > total) {
            break;
        }
    }
}

/* n items from at, each thrown at speed in a random direction within half of angle of straight down */
static void ItemBallScatter(Vec at, F32Value speed, u32 n, F32Value angle)
{
    u32 i;
    u32 k;
    for (i = 0; i < n; i++) {
        Vec vel(0.0f, -1.0f, 0.0f);
        f32 one = 1.0f;
        f32 unit = one * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f)));
        f32 r = HSD_Randf();
        r *= angle.v / unit;
        rotate(&vel, Vec(1.0f, 0.0f, 0.0f), 0.5f * r);
        rotate(&vel, Vec(0.0f, 1.0f, 0.0f), 2.0f * (3.1415927f * HSD_Randf()));
        PSVECScale(&vel, &vel, speed.v / unitMPerFrame());
        RandomKind(k);
        ItemMgr_Spawn(dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance), k, at, vel, 0, 0);
    }
}

static inline FL_JObj* BallModel(ItemBall* b) { return b->model.ptr; }

static inline bool JObjMtxIsDirty(HSD_JObj* jobj)
{
    bool result;
    if (jobj == 0) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    result = false;
    if (!(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY)) {
        result = true;
    }
    return result;
}

static inline void JObjSetTranslate(HSD_JObj* jobj, Vec* translate)
{
    if (jobj == 0) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (translate == 0) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate.x = translate->x;
    jobj->translate.y = translate->y;
    jobj->translate.z = translate->z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        if (jobj != 0 && !JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void JObjSetupMatrix(HSD_JObj* jobj)
{
    if (jobj == 0 || !JObjMtxIsDirty(jobj)) {
        return;
    }
    HSD_JObjSetupMatrixSub(jobj);
}

/* kill the ball's effect and set the burst (0x44, mode 3) at pos */
static inline void ItemBallBurstEffect(EffectHandle* e, const EffectPos& pos)
{
    EffectHandle_Kill(e, 0);
    EffectSetAt(e, 0x44, 3, pos);
}

static inline GameCameraStd* CameraStd(void)
{
    return dynamic_cast<GameCameraStd*>(Singleton<GameCameraStd>::instance);
}

extern "C" void TopRideItem_PartyBallUpdate(ItemBall* self, bool paused)
{
    if (self->timer != 0) {
        ItemInfo* info;
        u32 t;
        self->timer++;
        info = TopRideItem_GetDataBase();
        f32 height[7] = {
            info->kusdama.course[0].height, info->kusdama.course[1].height, info->kusdama.course[2].height,
            info->kusdama.course[3].height, info->kusdama.course[4].height, info->kusdama.course[5].height,
            info->kusdama.course[6].height,
        };
        t = self->timer;
        if (t < 10) {
        } else if (t < 80) {
            if (!paused && self->cameraKind == 0) {
                CameraStd()->followBlend = 1.0f - (f32)(t - 10) / 70.0f;
            }
        } else if (t < 150) {
            Vec pos(0.0f, height[self->course], 0.0f);
            pos.y += 20.0f * (1.0f - (f32)(t - 80) / 70.0f);
            JObjSetTranslate(FL_JObj_FindJoint(BallModel(self), 0), &pos);
            HSD_JObjClearFlagsAll(FL_JObj_FindJoint(BallModel(self), 0), 0x10);
        } else if (t == 150) {
            FL_JObj_AddAnimByName(BallModel(self), "AC_OB0B_PURUPURU_LOOP", 1);
            HSD_ForeachAnim(BallModel(self)->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
        } else if (t == 191) {
            FL_JObj_AddAnimByName(BallModel(self), "AC_OB0B_FLASH", 1);
        } else if (t < 255) {
        } else if (t == 255) {
            FL_JObj_AddAnimByName(BallModel(self), "AC_OB0B_START", 1);
            HSD_ForeachAnim(BallModel(self)->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
            JObjSetupMatrix(FL_JObj_FindJoint(BallModel(self), "PTCL*"));
            {
                HSD_JObj* j = FL_JObj_FindJoint(BallModel(self), "PTCL*");
                EffectPos at;
                at.x = j->mtx[0][3];
                at.y = j->mtx[1][3];
                at.z = j->mtx[2][3];
                ItemBallBurstEffect(&self->effect, at);
            }
            SoundHandle_Play(&self->sound, SFX_a2d_it_kusudama_ware, 0);
            {
                f32 angle[7] = {
                    info->kusdama.course[0].scatterAngle, info->kusdama.course[1].scatterAngle,
                    info->kusdama.course[2].scatterAngle, info->kusdama.course[3].scatterAngle,
                    info->kusdama.course[4].scatterAngle, info->kusdama.course[5].scatterAngle,
                    info->kusdama.course[6].scatterAngle,
                };
                f32 speed[7] = {
                    info->kusdama.course[0].scatterSpeed, info->kusdama.course[1].scatterSpeed,
                    info->kusdama.course[2].scatterSpeed, info->kusdama.course[3].scatterSpeed,
                    info->kusdama.course[4].scatterSpeed, info->kusdama.course[5].scatterSpeed,
                    info->kusdama.course[6].scatterSpeed,
                };
                ItemBallScatter(Vec(0.0f, height[self->course], 0.0f) + Vec(0.0f, -8.0f, 0.0f),
                                UnitKmPerHour(speed[self->course]), (u32)info->kusdama.itemCount, UnitDeg(angle[self->course]));
            }
        } else if (t == 317) {
            FL_JObj_AddAnimByName(BallModel(self), "AC_OB0B_LOOP", 1);
        } else if (t < 325) {
        } else if (t < 395) {
            if (!paused && self->cameraKind == 0) {
                CameraStd()->followBlend = (f32)(t - 325) / 70.0f;
            }
            f32 h = height[self->course];
            Vec pos(0.0f, h, 0.0f);
            pos.y = pos.y + 20.0f * (f32)(self->timer - 325) / 70.0f;
            JObjSetTranslate(FL_JObj_FindJoint(BallModel(self), 0), &pos);
        } else {
            self->timer = 0;
            HSD_JObjSetFlagsAll(FL_JObj_FindJoint(BallModel(self), 0), 0x10);
        }
        BallModel(self)->anim();
    }
}

/* starts the item ball (KirbyKusdama's ctor): its timer leaves 0 (TopRideItem_PartyBallUpdate steps it from here) and the model's
 * "AC_OB0B_START" anims are set up held at frame 0 */
extern "C" void ItemBall_Start(ItemBall* self)
{
    self->timer++;
    FL_JObj_AddAnimByName(BallModel(self), "AC_OB0B_START", 1);
    HSD_ForeachAnim(BallModel(self)->jobj, 6, 0xffff, HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(BallModel(self)->jobj, 6, 0xffff, HSD_AObjSetCurrentFrame, 1, 0.0);
}
