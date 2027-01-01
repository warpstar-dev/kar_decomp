/* ItemMgr, the items lying on the course: the ItemMgr::Item / ItemMgr::Absorber ctors, the ItemMgr ctor, the spawn rolls,
 * the per-frame update and the pooled item list's helpers */
#include "types.h"
#include "game/a2d_vec3.h"
#include "msl/vector_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/pobjdesc.h"
#include "game/colldobjdesc.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/a2d_effector.h"
#include "game/a2d_topride.h"
#include "msl/MWRTTI.h"
#include "game/heap.h"
#include "sysdolphin/baselib/debug.h"
#include "game/fl_jobj.h"
#include "game/a2d_gamesession.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_dvd.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_base.h"
#include "game/a2d_effect.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_shadow.h"
#include "sysdolphin/baselib/object.h"
#include "game/a2d_itemmgr.h"
#include "sysdolphin/baselib/random.h"
#include "msl/stdlib.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_sector.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/kar_list.h"
#include "msl/math.h"
#include "game/kar_cpp.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "game/fl_texture.h"
#include "game/fl_scene.h"
#include "game/mnglobal.h"   /* SceneDesc */
#include "msl/ansi_files.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_grindrail.h"
#include "game/a2d_constantcurve.h"

typedef ItemMgr::List::iterator ItemIt;
typedef ItemMgr::List::node ItemNode;

inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline ItemMgr* GetItemMgr() { return dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance); }

ItemMgr::Absorber::Absorber(F32Value radius) : mode(0), takenKind(0xFFFF), x10(0), boost(0.0f), sphere(1)
{
    sphere.active = 0;
    sphere.hitMask &= ~2;
    sphere.SetCenter(Vec(0.0f, 0.0f, 0.0f));
    sphere.velocity.x = 0.0f;
    sphere.velocity.y = 0.0f;
    sphere.velocity.z = 0.0f;
    sphere.SetRadius(radius.v / unitM());
}

extern "C" {
void ItemMgr_Absorber_SetMode(ItemMgr::Absorber* self, u32 mode)
{
    self->mode = mode;
    self->sphere.active = 1;
    if (mode == 1) {
        self->sphere.hitMask |= 1;
    } else {
        self->sphere.hitMask &= ~1;
    }
}
}

extern "C" s32 ItemMgr_Absorber_Update(ItemMgr::Absorber* self, const Vec* center, const Vec* v, f32 farg0) {
    s32 result;
    self->boost = farg0;
    self->sphere.SetCenter(*center);
    result = -1;
    {
        Vec3* pos = &self->sphere.velocity;
        f32 x = v->x, y = v->y;
        pos->x = x;
        f32 z = v->z;
        pos->y = y;
        pos->z = z;
    }
    if (self->mode == 0) {
        result = self->takenKind;
    }
    self->takenKind = 0xFFFF;
    return result;
}

/* the RTTI records of the dynamic_casts to Course / ItemMgr (the ItemMgr::Item ctor first), each next to its name and
 * base list */

/* per item kind (__ct__Q27ItemMgr4ItemFlRC3VecRC3VeclUcUc: index kind + 1, 0 when setting.itemKind is 1): the model joint name in
 * the ItemMgr archive, then an AC_ name */
struct NameAD08 { char* model; char* anim; };
NameAD08 var_itModelAnimNames[23] = {
    { "a2dIT21*", "AC_hatena" }, { "a2dIT1e*", "AC_hammer" }, { "a2dIT01*", "AC_macron" },
    { "a2dIT02*", "AC_speedUp" }, { "a2dIT03*", "AC_speedDown" }, { "a2dIT04*", "AC_BoostUp_Missile" },
    { "a2dIT0c*", "AC_chargeUp" }, { "a2dIT0d*", "AC_muteki" }, { "a2dIT0a*", "AC_Sdrill_kusdama_niseron" },
    { "a2dIT05*", "AC_FrontSpeer" }, { "a2dIT1b*", "AC_ice" }, { "a2dIT07*", "AC_BoostUp_Missile" },
    { "a2dIT06*", "AC_AfterFlame" }, { "a2dIT0b*", "AC_Sdrill_kusdama_niseron" }, { "a2dIT08*", "AC_bomb" },
    { "a2dIT10*", "AC_landbomb" }, { "a2dIT11*", "AC_lanthanum" }, { "a2dIT16*", "AC_mike" },
    { "a2dIT12*", "AC_clakko" }, { "a2dIT13*", "AC_meta" }, { "a2dIT17*", "AC_kemuron" },
    { "a2dIT18*", "AC_piyo" }, { "a2dIT20*", "AC_usiro" }
};

static inline void setItemScale(ItemMgr::Item* self, f32 k) { Vec3 s; Vec3* sp = &s; HSD_JObj* j; s.x = k; s.y = k; s.z = k; j = FL_JObj_FindJoint(&self->model, 0); HSD_JObjSetScale(j, sp); }
inline SimpleShadowMgr::Shadow::~Shadow() {}
inline ItemMgr::Item::~Item() {}

static inline ItemMgr* getItemMgr() { return GetItemMgr(); }

static inline Vec Add(Vec a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }
ItemMgr::Item::Item(s32 idx, const Vec& in, const Vec& pos, s32 delay, u8 noSw, u8 ray)
    : CollSphere(0),
      kind(idx),
      delay(delay), landed(0), var_noPickup(noSw), visible(0),
      model(FL_FindModelByName(getItemMgr()->archive_root, var_itModelAnimNames[getItemMgr()->course_info->setting.itemKind == 1 ? 0 : kind + 1].model))
{
    ItemInfoHead* p;

    if (ray) {
        CollKeyGround key;
        CollHit res(GetCourse()->coll.get(), Add(in, Vec(0.0f, 10.0f, 0.0f)), Add(in, Vec(0.0f, -1000.0f, 0.0f)), &key, 0.0f);
        if (res.hit == NULL) {
            life = 0;
            return;
        }
        SetCenter(Add(res.pos, Vec(0.0f, 2.0f, 0.0f)));
    } else {
        SetCenter(in);
    }
    FL_JObj_AddAnimByIndex(&model, 0, 1);
    setItemScale(this, 0.15f);
    velocity.x = pos.x; velocity.y = pos.y; velocity.z = pos.z;
    radius = 1.0f;
    friction = TopRideItem_GetDataBase()->common.groundFriction;
    elasticity = TopRideItem_GetDataBase()->common.groundElasticity;
    if (!noSw) {
        switch (idx) {
        case TOPRIDE_ITEM_HAMMER: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->hammer; break;
        case TOPRIDE_ITEM_DEBRON: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->debron; break;
        case TOPRIDE_ITEM_SPEEDUP: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->speedUp; break;
        case TOPRIDE_ITEM_SPEEDDOWN: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->speedDown; break;
        case TOPRIDE_ITEM_FOOTBAS: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->footbas; break;
        case TOPRIDE_ITEM_CHARGEUP: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->chargeUp; break;
        case TOPRIDE_ITEM_CANDY: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->candy; break;
        case TOPRIDE_ITEM_GIKONOKO: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->gikonoko; break;
        case TOPRIDE_ITEM_DRILL: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->drill; break;
        case TOPRIDE_ITEM_COOLEN: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->coolen; break;
        case TOPRIDE_ITEM_MISSILE: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->missile; break;
        case TOPRIDE_ITEM_FIRE: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->fire; break;
        case TOPRIDE_ITEM_KUSDAMA: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->kusdama; break;
        case TOPRIDE_ITEM_BOMB: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->bomb; break;
        case TOPRIDE_ITEM_FUMDON: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->fumdon; break;
        case TOPRIDE_ITEM_LANTERN: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->lantern; break;
        case TOPRIDE_ITEM_MIKE: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->mike; break;
        case TOPRIDE_ITEM_CLACCO: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->clacco; break;
        case TOPRIDE_ITEM_DAREYANEN: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->dareyanen; break;
        case TOPRIDE_ITEM_SMOKE: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->smoke; break;
        case TOPRIDE_ITEM_PIYORIN: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->piyorin; break;
        case TOPRIDE_ITEM_USHIROYURERUN: p = (ItemInfoHead*)&TopRideItem_GetDataBase()->ushiroyurerun; break;
        }
        life = p->life;
    } else {
        life = 0x3c;
        this->delay = 0;
        active = 0;
    }
}

/* __ct__Q27ItemMgr4ItemFRCQ27ItemMgr4Item = ItemMgr::Item::Item(const ItemMgr::Item&), a real C++ copy ctor (on a2d_effector.h's ItemMgr::Item). */

/* the center is copied word by word (lwz / stw), not as a Vec3 */
/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93). */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc) {
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        if (j->object.ref_count == HSD_OBJ_NOREF) __assert("object.h", 0x5D, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}

ItemMgr::Item::Item(const ItemMgr::Item& o)
    : CollSphere(o),
      kind(o.kind),
      life(o.life), delay(o.delay), landed(o.landed), var_noPickup(o.var_noPickup), visible(o.visible), model(o.model), shadow(o.shadow)
{
    if (delay != 0) {
        EffectPos t = *(EffectPos*)&GetCenter();
        EffectHandle_Kill(&effect, 0);
        EffectSetAt(&effect, 0x18, 3, t);
    }
}

/* ItemMgr::ItemMgr(ArcHdr* arc, const RaceInfo* d) (vtable __vt__7ItemMgr, see game/a2d_itemmgr.h): a real C++ ctor. on
 * the header class; the Singleton<ItemMgr> base (game/singleton.h) takes its vtable / instance overloads from here. The
 * default kind set reads the desc back through the member, as the target does. */

ItemMgr::ItemMgr(ArcHdr* arg1, const RaceInfo* d)
    : course_info(d), probScale(1.0f), drawFrame(0)
{
    u32 i;

    if (d->setting.mode == 1) {
        randSeed = TopRideItem_GetDataBase()->common.randSeed[d->setting.course];
    } else {
        randSeed = 0;
    }
    archive_root = FL_LoadScene(FL_ArchiveGetData(arg1, 0));
    for (i = 0; i < TOPRIDE_ITEM_NUM; i++) {
        onCourse[i] = 0;
    }
    if (d->setting.itemKind == 2) {
        enabledKinds.reset();
        enabledKinds.set(TOPRIDE_ITEM_HAMMER);
        enabledKinds.set(TOPRIDE_ITEM_DEBRON);
        enabledKinds.set(TOPRIDE_ITEM_GIKONOKO);
        enabledKinds.set(TOPRIDE_ITEM_DRILL);
        enabledKinds.set(TOPRIDE_ITEM_COOLEN);
        enabledKinds.set(TOPRIDE_ITEM_MISSILE);
        enabledKinds.set(TOPRIDE_ITEM_BOMB);
    } else if (d->setting.mode == 1) {
        enabledKinds.reset();
        enabledKinds.set(TOPRIDE_ITEM_DEBRON);
        enabledKinds.set(TOPRIDE_ITEM_SPEEDUP);
        enabledKinds.set(TOPRIDE_ITEM_SPEEDDOWN);
        enabledKinds.set(TOPRIDE_ITEM_CHARGEUP);
        enabledKinds.set(TOPRIDE_ITEM_CANDY);
        enabledKinds.set(TOPRIDE_ITEM_FUMDON);
        enabledKinds.set(TOPRIDE_ITEM_LANTERN);
        enabledKinds.set(TOPRIDE_ITEM_MIKE);
        enabledKinds.set(TOPRIDE_ITEM_SMOKE);
    } else {
        enabledKinds.set();
        if (course_info->setting.piyorinOn == 0) {
            enabledKinds.reset(TOPRIDE_ITEM_PIYORIN);
        }
        if (course_info->setting.dareyanenOn == 0) {
            enabledKinds.reset(TOPRIDE_ITEM_DAREYANEN);
        }
        if (course_info->setting.lanternOn == 0) {
            enabledKinds.reset(TOPRIDE_ITEM_LANTERN);
        }
    }
}

/* TopRideItem_SpawnTimed = ItemMgr's item spawn roll at a route position (sibling of ItemMgr_Spawn): the rate from
 * ItemInfoCommon (amount option, player count, course / time-attack scale, place rate), a weighted kind among those
 * below their max, a distance from the place curve; the new ItemMgr::Item goes into the ItemMgr list. */

extern "C" {
/* called with a stray third float (the definition, __ct__11ResultRouteFff, takes two) */
}

inline LinearCurveCP& at(ConstantCurve* a, s32 i) { return a->curve[i]; }

static inline f32 __ir26(f32 v) { return v; }
/* ItemMgr keeps the RaceInfo it was built with (game/a2d_raceinfo.h) */
static inline const RaceInfo* info(ItemMgr* m) { return m->course_info; }
/* in braces: as a plain extern "C" definition mwcc emits it after the next function */
extern "C" {
void TopRideItem_SpawnTimed(ItemMgr* self, s32 idx, const Vec* u)
{
    u32 j;
    ConstantCurve a;
    Vec3 v;
    void* saved;
    s8 st;

    if (info(self)->setting.itemAmount == 3 || (st = info(self)->setting.mode) == 2) {
        return;
    }
    saved = NULL;
    if (st == 1) {
        saved = HSD_RandSeedPtr;
        HSD_RandSeedPtr = &self->randSeed;
    }
    if (0x50 - self->list.size() != 0) {
        f32 rate = 0.0f;
        const RaceInfo* g = info(self);
        s8 m = g->setting.mode;
        if (m != 1) {
            s32 n;
            s32 i;
            if (m != 3) {
                switch (g->setting.itemAmount) {
                case 2:
                    rate = TopRideItem_GetDataBase()->common.amountOption[0];
                    break;
                case 0:
                    rate = TopRideItem_GetDataBase()->common.amountOption[1];
                    break;
                case 1:
                    rate = TopRideItem_GetDataBase()->common.amountOption[2];
                    break;
                }
            } else {
                rate = TopRideItem_GetDataBase()->common.amountOption[2];
            }
            n = 0;
            for (i = 0; i < 4; i++) {
                if (info(self)->setting.players[i].kind < 2) n++;
            }
            switch (n) {
            case 1:
                break;
            case 2:
                rate *= TopRideItem_GetDataBase()->common.playerOption[2];
                break;
            case 3:
                rate *= TopRideItem_GetDataBase()->common.playerOption[1];
                break;
            case 4:
                rate *= TopRideItem_GetDataBase()->common.playerOption[0];
                break;
            }
            rate *= TopRideItem_GetDataBase()->common.courseScale[self->course_info->setting.course];
        } else {
            rate = TopRideItem_GetDataBase()->common.courseOptionTA[self->course_info->setting.course];
        }
        {
            f32 d = TopRideItem_GetDataBase()->common.placeRate[idx];
            d = d / 60.0f / 60.0f;
            rate *= self->probScale * d;
        }
        if (HSD_Randf() < rate) {
            f32 acc;
            f32 pick;
            f32 sum;
            f32 t;
            u32 i;

            if ((s32)(u8)info(self)->setting.mode == 1) {
                idx = 3;
            }
            sum = 0.0f;
            for (i = 0; i < TOPRIDE_ITEM_NUM; i++) {
                if (self->enabledKinds.test(i) && (f32)self->onCourse[i] < ((ItemInfoHead*)TopRideItem_GetDataByIndex(i))->scale[5]) {
                    sum += ((ItemInfoHead*)TopRideItem_GetDataByIndex(i))->scale[idx];
                }
            }
            pick = sum * HSD_Randf();
            acc = 0.0f;
            for (j = 0; j < TOPRIDE_ITEM_NUM; j++) {
                if (self->enabledKinds.test(j) && (f32)self->onCourse[j] < ((ItemInfoHead*)TopRideItem_GetDataByIndex(j))->scale[5]) {
                    acc += ((ItemInfoHead*)TopRideItem_GetDataByIndex(j))->scale[idx];
                    if (acc > pick) break;
                }
            }
            if (j < TOPRIDE_ITEM_NUM) {
                f32 tgt;
                a.curve = TopRideItem_GetDataBase()->common.placeCurve[idx];
                a.n = 10;
                tgt = a.Integrate(at(&a, 0).x, at(&a, a.CountKeys() - 1).x) * HSD_Randf();
                {
                    f32 acc;
                    acc = 0.0f;
                    for (i = 0; i < a.CountKeys() - 1; i++) {
                        LinearCurveCP& q = at(&a, i);
                        LinearCurveCP& q1 = at(&a, i + 1);
                        f32 area = q.y * (q1.x - q.x);
                        if (tgt < acc + area) {
                            t = FL_Lerp(q.x, q1.x, (tgt - acc) / area);
                            break;
                        }
                        acc += area;
                    }
                }
                ResultRoute o(*u);
                f32 x14 = o.route_dist;
                f32 x28 = o.width;
                ResultRoute o2(0.4f * ((HSD_Randf() - 0.5f) * __ir26(x28)), x14 + t);
                v.x = 0.0f;
                v.y = 0.1f;
                v.z = 0.0f;
                self->list.push_back(ItemMgr::Item(j, o2.pos, v, 0x28, 0, 1));
                self->onCourse[j]++;
            }
        }
    } else {
        OSReport("\203A\203C\203e\203\200\203o\203b\203t\203@\202\252\202\240\202\350\202\334\202\271\202\361.\n"); /* Shift-JIS "no item buffer left." */
    }
    if (saved != NULL) {
        HSD_RandSeedPtr = (u32*)saved;
    }
}
}

extern "C" void ItemMgr_Spawn(ItemMgr* self, u32 kind, const Vec& pos, const Vec& vel, u8 noPickup, u8 ray)
{

    if (info(self)->setting.itemAmount == 3 || info(self)->setting.mode == 2) {
        return;
    }
    if (0x50 - self->list.size() != 0) {
        self->list.push_back(ItemMgr::Item(kind, pos, vel, 0, noPickup, ray));
        self->onCourse[kind]++;
    }
}

/* ItemMgr_Update: ItemMgr's per-frame item update. Every live item lying on the course falls (gravity / 3600, speed
 * decay), its model joint gets a camera-facing billboard matrix at the item's centre, an item that cannot be picked up
 * re-sets its effect in the last frame of its life; an item the absorbers (Kirby::absorber) come close enough to is
 * taken (its takenKind = the item kind). Dead items release their kind's count and are erased (remove_if the PMF of
 * ItemMgr::Item's dead test, ItemMgr::Item::IsDead). */

#define FRAMES_SQ 3600.0f
#define BILLBOARD_K 0.15f
#define BILLBOARD_SCALE 1.3f
#define FLOOR_Y (-50.0f)

/* MSL's inline sqrtf (three Newton steps on frsqrte) over this file's 0.5 / 3.0 */
static inline f32 Sqrtf(f32 x)
{
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        volatile f32 y;
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

inline Vec3& operator*=(Vec3& a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

/* kill the item's effect and set it again (0x1B, mode 3) at pos */
static inline void ItemRestartEffect(EffectHandle* e, const EffectPos& pos)
{
    EffectHandle_Kill(e, 0);
    EffectSetAt(e, 0x1B, 3, pos);
}

/* Sphere slot 0 (getCenter) through the Sphere base at the start of an Item / of the Absorber's sphere */
static inline const Vec* CenterOf(Sphere* sphere) { return &sphere->GetCenter(); }

static inline bool ItemDead(ItemMgr::Item* it)
{
    bool r = false;
    if ((it->life == 0 && !EffectHandle_IsActive(&it->effect)) || it->var_dead != 0) {
        r = true;
    }
    return r;
}

static inline bool ItemDead(const ItemIt& it) { return ItemDead(&*it); }
static inline f32 __ir1(f32 v) { return v; }
/* ahead of ItemMgr_Update: the member pointer stands in front of the casts' records in .data */
static inline kar::mem_fun_ref_t<bool, ItemMgr::Item> isDead() { return kar::mem_fun_ref_t<bool, ItemMgr::Item>(&ItemMgr::Item::IsDead); }
/* in braces: as a plain extern "C" definition mwcc emits it after the next function */
extern "C" {
void ItemMgr_Update(ItemMgr* self)
{
    ItemIt end = self->list.end();
    ItemIt it;

    for (it = self->list.begin(); it != end; ++it) {
        ItemNode* n = it.get(); /* the members are addressed from the node, not from the item */
        if (n->data_.life == 0) {
            continue;
        }
        if (n->data_.delay != 0) {
            n->data_.delay--;
            n->data_.shadow.visible = 0;
        } else {
            n->data_.velocity.y -= TopRideItem_GetDataBase()->common.gravity / FRAMES_SQ;
            n->data_.velocity *= TopRideItem_GetDataBase()->common.speedDecay;
            {
                Vec side;
                Vec dir;
                HSD_CObjGetEyeVector(dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance)->cobj, &dir);
                dir = -dir;
                Vec3 t;
                t.x = 0.0f;
                t.y = 1.0f;
                t.z = t.x;
                PSVECCrossProduct(&t, &dir, &t);
                side = t;
                PSVECNormalize(&side, &side);
                Vec u = dir;
                PSVECCrossProduct(&u, &side, &u);
                Vec up = u;
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[0][0] = BILLBOARD_SCALE * (BILLBOARD_K * side.x);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[1][0] = BILLBOARD_SCALE * (BILLBOARD_K * side.y);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[2][0] = BILLBOARD_SCALE * (BILLBOARD_K * side.z);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[0][1] = BILLBOARD_SCALE * (BILLBOARD_K * up.x);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[1][1] = BILLBOARD_SCALE * (BILLBOARD_K * up.y);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[2][1] = BILLBOARD_SCALE * (BILLBOARD_K * up.z);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[0][2] = BILLBOARD_SCALE * (BILLBOARD_K * dir.x);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[1][2] = BILLBOARD_SCALE * (BILLBOARD_K * dir.y);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[2][2] = BILLBOARD_SCALE * (BILLBOARD_K * dir.z);
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[0][3] = dir.x + n->data_.GetCenter().x;
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[1][3] = dir.y + n->data_.GetCenter().y - 0.5f;
                FL_JObj_FindJoint(&n->data_.model, 0)->mtx[2][3] = dir.z + n->data_.GetCenter().z;
                HSD_JObj* j;
                MtxPtr m = FL_JObj_FindJoint(&n->data_.model, 0)->mtx;
                j = FL_JObj_FindJoint(&n->data_.model, 0);
                HSD_JObjCopyMtx(j, m);
            }
            if (n->data_.var_noPickup != 0 && n->data_.life == 1) {
                EffectPos pos = *(EffectPos*)CenterOf(&n->data_);
                EffectHandle* e = &n->data_.effect;
                ItemRestartEffect(e, pos);
            }
            n->data_.life--;
            n->data_.model.anim();
            if (CenterOf(&n->data_)->y < FLOOR_Y) {
                n->data_.life = 0;
            }
            n->data_.shadow.visible = 1;
            {
                const Vec* c = CenterOf(&n->data_);
                n->data_.shadow.pos.x = c->x;
                n->data_.shadow.pos.y = c->y;
                n->data_.shadow.pos.z = c->z;
                n->data_.shadow.scale = 2.0f;
                n->data_.visible = 1;
            }
        }
        if (n->data_.var_noPickup == 0 && n->data_.delay == 0) {
            ItemMgr::Absorber* a;
            for (a = dynamic_cast<ItemMgr::Absorber*>(ObjCollect<ItemMgr::Absorber>::head);
                 a != NULL; a = a->nextT()) {
                bool hit = false;
                if (a->mode == 0 && !ItemDead(it) && (s16)a->takenKind == -1) {
                    const Vec* ac = CenterOf(&a->sphere);
                    Vec d = *CenterOf(&n->data_);
                    PSVECSubtract(&d, ac, &d);
                    f32 dy = d.y;
                    f32 dz = d.z;
                    f32 dx;
                    f32 len = Sqrtf((dx = d.x) * dx + dz * dz);
                    f32 radius = __ir1(a->boost);
                    HermitCurve curve;
                    curve.key = TopRideItem_GetDataBase()->common.boostRadiusCurve;
                    curve.n = 5;
                    if (len < 1.0f + curve.Eval(radius) && (f32)__fabs(dy) < 2.0f) {
                        hit = true;
                        a->takenKind = n->data_.kind;
                        n->data_.life = 0;
                        a->x10 = 3;
                    }
                }
                if ((u32)a->sphere.hitSphere != 0) {
                    hit = true;
                }
                if (hit) {
                    a->x10 = 4;
                } else {
                    a->x10 = 0;
                }
            }
        }
    }

    for (it = self->list.begin(); it != end; ++it) {
        ItemNode* n = it.get();
        if (ItemDead(&n->data_)) {
            self->onCourse[n->data_.kind]--;
        }
    }
    self->list.remove_if(isDead());
}
}

/* ItemMgr::Item's dead test (the PMF ItemMgr_Update hands remove_if) */
bool ItemMgr::Item::IsDead()
{
    bool r = false;
    if ((life == 0 && !EffectHandle_IsActive(&effect)) || var_dead != 0) {
        r = true;
    }
    return r;
}

/* ItemMgr_Draw: ItemMgr's per-frame step: a member function (the .data PMF ItemMgr_Item_Draw_pmf) of every item on the course
 * (the pooled std::list<ItemMgr::Item> `list`, its sentinel node `head`), then drawFrame counts the call (the item draw tests
 * its bit 0). */

/* MSL for_each over the list's nodes */
static inline kar::mem_fun_ref_t<void, ItemMgr::Item> for_each(ItemIt first, ItemIt last,
                                                               kar::mem_fun_ref_t<void, ItemMgr::Item> f)
{
    for (; first != last; ++first) {
        f(*first);
    }
    return f;
}

/* in braces: as a plain extern "C" definition mwcc emits it after the next function */
extern "C" {
void ItemMgr_Draw(ItemMgr* self)
{
    for_each(self->list.begin(), self->list.end(), kar::mem_fun_ref_t<void, ItemMgr::Item>(&ItemMgr::Item::Draw));
    self->drawFrame++;
}
}

/* ItemMgr::Item's per-frame member: the PMF ItemMgr_Item_Draw_pmf that ItemMgr's step (ItemMgr_Draw) runs on every item on the
 * course */
void ItemMgr::Item::Draw()
{
    if (visible != 0 && delay == 0) {
        if (life >= 0x78 || (GetItemMgr()->drawFrame & 1)) {
            model.disp();
        }
    }
}
