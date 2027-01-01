#include "types.h"
#include "game/lbkdcoll.h"
#include "game/cmwork.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/spline.h"
#include "game/grlib.h"
#include "game/camera.h"
#include "game/plwork.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "game/grlib2.h"
#include "game/cmlib.h"
#include "dolphin/os/OSError.h"
#include "msl/math.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/lbbgflash.h"
#include "game/lbairride.h"
#include "game/lbcamera.h"
#include "msl/math_ppc.h"
#include "msl/string.h"

extern char String_Debug__numberShit_Cm_Camera_Max[];
extern char String__s_d_not_found_player_d_use_player_d[];
extern char String_Debug__NoSuchPLayerGOBJFormatStr[];

char String_Debug__numberShit_Cm_Camera_Max[] = "number>=0&&number<Cm_Camera_Max";
char String__s_d_not_found_player_d_use_player_d[] = "%s:%d: not found player%d -> use player%d\n";
char String_Debug__NoSuchPLayerGOBJFormatStr[] = "no such player%d gobj!\n";

f32 cmVec_Normalize(Vec3* in, Vec3* out)
{
    f32 len = PSVECMag(in);

    if (len < 0.0001f) {
        return 0.0f;
    }
    out->x = in->x * (1.0f / len);
    out->y = in->y * (1.0f / len);
    out->z = in->z * (1.0f / len);
    if (out->x >= 1.0f) {
        out->x = 1.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else if (out->x <= -1.0f) {
        out->x = -1.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else if (out->y >= 1.0f) {
        out->x = 0.0f;
        out->y = 1.0f;
        out->z = 0.0f;
    } else if (out->y <= -1.0f) {
        out->x = 0.0f;
        out->y = -1.0f;
        out->z = 0.0f;
    } else if (out->z >= 1.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 1.0f;
    } else if (out->z <= -1.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = -1.0f;
    }
    return len;
}

s32 camGetCameraMax(void)
{
    return 0x20;
}

s32 camIsActive(s32 i)
{
    CmCamera* s = cmGetCamera(i);
    if (s == NULL) {
        return 0;
    }
    if (s->disabled) {
        return 0;
    }
    if (s->viewport_kind == 0) {
        return 0;
    }
    return 1;
}

HSD_CObj* camGetCObj(s32 i)
{
    HSD_CObj* v;
    HSD_CObj* w;
    if (i < 0 || i >= 32) {
        return 0;
    }
    v = cmGlobal.inactive_cobj[i];
    w = cmGlobal.cobj[i];
    if (!camIsActive(i) && v != 0) {
        return v;
    }
    return w;
}

void camSetInactiveCObj(s32 number, HSD_CObj* v)
{

    s32 ok = 0;
    if (number >= 0 && number < 32) {
        ok = 1;
    }
    if (!ok) {
        __assert("cmlib.c", 0x80, String_Debug__numberShit_Cm_Camera_Max);
    }
    cmGlobal.inactive_cobj[number] = v;
}

CmCam* camGetRiderCam(s32 player)
{

    if (plGetRiderGObj(player) != NULL) {
        return plGetRiderCam(player);
    }
    return 0;
}

CmCam* CmCam_Alloc(void)
{

    CmCam* c = HSD_ObjAlloc(&cmGlobal.alloc2);
    if (c != NULL) {
        memset(c, 0, sizeof(CmCam));
        c->next = cmGlobal.list;
        cmGlobal.list = c;
        c->x4 = 1;
        c->cameras = 0;
        c->cam_sphere_radius = 1.0f;
        c->x98 = 1.0f;
        c->x9C = 1;
        c->var_machine_roll = 0.0f;
        c->x90 = 0.0f;
        c->wheel_steer = 0.0f;
        c->grounded = 1;
        c->var_updated = 0;
        c->charging = 0;
        c->player = 5;
        c->jumping = 0;
        c->airborne = 0;
        c->landing = 0;
        c->jump_cam_zone = 0;
        c->second_jump_cam_zone = 0;
        c->on_rail = 0;
        c->on_rough = 0;
        c->cannon_cam_zone = 0;
        c->in_cannon = 0;
        c->on_foot = 0;
        c->bump_offset.x = c->bump_offset.y = c->bump_offset.z = 0.0f;
        c->copy_kind = COPYKIND_NONE;
        c->pos.x = c->pos.y = c->pos.z = 0.0f;
        c->pos_delta.x = c->pos_delta.y = c->pos_delta.z = 0.0f;
        c->dash_accel.x = c->dash_accel.y = c->dash_accel.z = 0.0f;
        c->charge_boost.x = c->charge_boost.y = c->charge_boost.z = 0.0f;
        c->tail = 0;
        c->cur = -1;
        c->front.x = 0.0f;
        c->front.y = 0.0f;
        c->front.z = -1.0f;
        c->up.x = 0.0f;
        c->up.y = 1.0f;
        c->up.z = 0.0f;
        c->cannon_anim = 0;
    }
    return c;
}

void CmCam_Free(CmCam* c)
{

    s32 i;
    CmCam* p;
    if (c == NULL) {
        return;
    }
    for (i = 0; i < 32; i++) {
        if (c->cameras & (1 << i)) {
            CmMainData* o = cmGetMainData(i);
            if (o->node == c) {
                o->node = NULL;
            }
            if (o->x98 == c) {
                o->x98 = NULL;
            }
        }
    }
    if (cmGlobal.list == c) {
        cmGlobal.list = c->next;
    } else {
        for (p = cmGlobal.list; p != NULL; p = p->next) {
            if (p->next == c) {
                p->next = c->next;
                break;
            }
        }
    }
    HSD_ObjFree(&cmGlobal.alloc2, c);
}

void cmVec_Direction(Vec3* a, Vec3* b, Vec3* out)
{

    out->x = b->x - a->x;
    out->y = b->y - a->y;
    out->z = b->z - a->z;
    lbvector_NormalizeWithAxisFallback(out, out);
}

f32 cmVec_Distance(Vec3* a, Vec3* b)
{

    Vec3 d;
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    return PSVECMag(&d);
}

void cmVec_CrossNormalize(Vec3* a, Vec3* b, Vec3* out)
{

    Vec3 c;
    c.x = b->y * a->z - b->z * a->y;
    c.y = b->z * a->x - b->x * a->z;
    c.z = b->x * a->y - b->y * a->x;
    *out = c;
    lbvector_NormalizeWithAxisFallback(out, out);
}

s32 camGetFollowedPlayer(s32 i) {

    CmMainData* o = cmGetMainData(i);
    if (o == NULL) {
        return 5;
    }
    if (camIsSubjective(i) || camIsObjective(i)) {
        if (o->node != NULL) {
            return o->node->player;
        }
    }
    return 5;
}

s32 camGetNumberByPlayer(s32 i)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        CmCamera* q = p->cp;
        if (q != NULL) {
            return q->number;
        }
    }
    return -1;
}

s32 camGetFirstUsed(void)
{
    s32 i;
    for (i = 0; i < 32; i++) {
        if (cmGlobal.cobj[i] != 0) {
            return i;
        }
    }
    return -1;
}

s32 camGetFromControllerIndex(s32 id)
{
    s32 r = -1;
    s32 i;
    for (i = 0; i < 32; i++) {
        CmCamera* s = cmGetCamera(i);
        if (s != NULL && s->controller_idx == id) {
            r = s->number;
            break;
        }
    }
    return r;
}

static inline CmCameraParam* cmGetParam(s32 i)
{
    CmMainData* o = cmGetMainData(i);
    return o != NULL ? &o->blend.param : NULL;
}

s32 camGetViewDir(s32 i, Vec3* out)
{

    CmCameraParam* p = cmGetParam(i);
    if (p != NULL) {
        out->x = p->interest.x - p->eye.x;
        out->y = p->interest.y - p->eye.y;
        out->z = p->interest.z - p->eye.z;
        lbvector_NormalizeWithAxisFallback(out, out);
        return 1;
    }
    return 0;
}

s32 camGetEye(s32 i, Vec3* out)
{
    CmCameraParam* p = cmGetParam(i);
    if (p != NULL) {
        *out = p->eye;
        return 1;
    }
    return 0;
}

s32 camGetPlayerByNumber(s32 i)
{

    return camGetPlayer(cmGetMainData(i));
}

s32 camGetGoalEye(s32 i, Vec3* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        *out = p->goal_param.eye;
        return 1;
    }
    return 0;
}

s32 camGetGoalInterest(s32 i, Vec3* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        *out = p->goal_param.interest;
        return 1;
    }
    return 0;
}

s32 camGetGoalUp(s32 i, Vec3* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        *out = p->goal_param.up;
        return 1;
    }
    return 0;
}

s32 camGetKindEye(s32 i, Vec3* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        *out = p->kind_param.eye;
        return 1;
    }
    return 0;
}

s32 camGetKindInterest(s32 i, Vec3* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        *out = p->kind_param.interest;
        return 1;
    }
    return 0;
}

s32 camGetKindUp(s32 i, Vec3* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        *out = p->kind_param.up;
        return 1;
    }
    return 0;
}

s32 camGetKindFov(s32 i, f32* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        *out = p->kind_param.fov;
        return 1;
    }
    return 0;
}

s32 camGetAspect(s32 i, f32* out)
{

    CmMainData* p = camGetByPlayer(i);
    if (p != NULL) {
        CmCamera* q = p->cp;
        if (q != NULL && q->cobj != NULL) {
            *out = HSD_CObjGetAspect(q->cobj);
            return 1;
        }
    }
    return 0;
}

struct LbQuakeListener* cmGetQuakeListener(s32 i)
{
    CmCamera* s = cmGetCamera(i);
    if (s != NULL) {
        return s->quake_listener;
    }
    return 0;
}

void CmCam_SetPlayer(CmCam* p, s16 player)
{
    p->player = player;
}

void CmCam_SetFront(CmCam* p, Vec3* v)
{
    p->front = *v;
}

void CmCam_SetUp(CmCam* p, Vec3* v)
{
    p->up = *v;
}

void CmCam_SetPos(CmCam* p, Vec3* v)
{
    p->pos = *v;
}

void CmCam_SetBasePos(CmCam* p, Vec3* v)
{
    p->base_pos = *v;
}

void CmCam_SetPosDelta(CmCam* p, Vec3* v)
{
    p->pos_delta = *v;
}

void CmCam_AddMoveDelta(CmCam* p, Vec3* v)
{
    if (p->cur == -1) {
        p->cur++;
    } else {
        p->cur++;
        if (p->cur == 6) {
            p->cur = 0;
        }
        if (p->tail == p->cur) {
            p->tail++;
            if (p->tail == 6) {
                p->tail = 0;
            }
        }
    }
    p->hist[p->cur] = *v;
}

void CmCam_SetDashAccel(CmCam* p, Vec3* v)
{
    p->dash_accel = *v;
}

void CmCam_SetChargeBoost(CmCam* p, Vec3* v)
{
    p->charge_boost = *v;
}

void CmCam_SetMachineRoll(CmCam* p, f32 v)
{
    p->var_machine_roll = v;
}

void CmCam_SetCharge(CmCam* p, f32 charge)
{
    p->charge = charge;
}

void CmCam_SetCamSphereRadius(CmCam* p, f32 cam_sphere_radius)
{
    p->cam_sphere_radius = cam_sphere_radius;
}

void CmCam_SetGrounded(CmCam* p, s32 grounded)
{
    p->grounded = grounded;
}

void CmCam_SetJumping(CmCam* p, s32 jumping)
{
    p->jumping = jumping;
}

void CmCam_SetAirborne(CmCam* p, s32 airborne)
{
    p->airborne = airborne;
}

void CmCam_SetLanding(CmCam* p, s32 landing)
{
    p->landing = landing;
}

void CmCam_SetJumpCamZone(CmCam* p, s32 jump_cam_zone)
{
    p->jump_cam_zone = jump_cam_zone;
}

void CmCam_SetSecondJumpCamZone(CmCam* c, s32 second_jump_cam_zone)
{
    c->second_jump_cam_zone = second_jump_cam_zone;
}

void CmCam_SetOnRail(CmCam* c, s32 on_rail)
{
    c->on_rail = on_rail;
}

void CmCam_SetRail(CmCam* c, s32 rail_id, f32 rail_t)
{
    c->rail_id = rail_id;
    c->rail_t = rail_t;
}

void CmCam_SetOnRough(CmCam* c, s32 on_rough)
{
    c->on_rough = on_rough;
}

void CmCam_SetInGondola(CmCam* c, s32 in_gondola)
{
    c->in_gondola = in_gondola;
}

void CmCam_SetGondolaExit(CmCam* c, s32 gondola_exit)
{
    c->gondola_exit = gondola_exit;
}

void CmCam_SetCannonCamZone(CmCam* c, s32 cannon_cam_zone)
{
    c->cannon_cam_zone = cannon_cam_zone;
}

void CmCam_SetInCannon(CmCam* c, s32 in_cannon)
{
    c->in_cannon = in_cannon;
}

void CmCam_SetOnFoot(CmCam* c, s32 on_foot)
{
    c->on_foot = on_foot;
}

void CmCam_SetFalling(CmCam* c, s32 falling)
{
    c->falling = falling;
}

void CmCam_SetFallDeath(CmCam* c, s32 fall_death)
{
    c->fall_death = fall_death;
}

void CmCam_SetAdhered(CmCam* c, s32 adhered)
{
    c->adhered = adhered;
}

void CmCam_SetNoRoll(CmCam* c, s32 v)
{
    c->var_no_roll = v;
}

void CmCam_SetBumpOffset(CmCam* c, Vec3* v)
{
    c->bump_offset = *v;
}

void CmCam_SetUpdated(CmCam* c, s32 v)
{
    c->var_updated = v;
}

void CmCam_SetCharging(CmCam* c, s32 charging)
{
    c->charging = charging;
}

void CmCam_SetCopyKind(CmCam* c, s32 copy_kind)
{
    c->copy_kind = copy_kind;
}

void CmCam_SetWheelSteer(CmCam* c, f32 wheel_steer)
{
    c->wheel_steer = wheel_steer;
}

void CmCam_SetCannonAnim(CmCam* c, struct HSD_AnimJoint* cannon_anim)
{
    c->cannon_anim = cannon_anim;
}

void camSwitchToFixed(s32 i, CmCameraParam* p)
{

    CmMainData* obj = cmGetMainData(i);
    CmCameraParam params;
    if (obj != NULL) {
        if (p != NULL) {
            params = *p;
        } else {
            params.eye.x = 0.0f;
            params.eye.y = 0.0f;
            params.eye.z = 0.0f;
            params.interest.x = 0.0f;
            params.interest.y = 0.0f;
            params.interest.z = -1.0f;
            params.up.x = 0.0f;
            params.up.y = 1.0f;
            params.up.z = 0.0f;
            params.fov = 50.0f;
        }
        camSwitchKind(obj, 0, &params);
    }
}

void camSwitchToObjective(s32 i)
{

    CmMainData* obj = cmGetMainData(i);
    if (obj != NULL) {
        camSwitchKind(obj, 1, NULL);
    }
}

void camSwitchToReplay(s32 i, s32 fixed_player, s32 player, s16 shot_mask)
{

    CmMainData* obj = cmGetMainData(i);
    CmReplayArg arg;
    if (obj != NULL) {
        arg.fixed_player = fixed_player;
        arg.player = player;
        arg.shot_mask = shot_mask;
        arg.region = NULL;
        camSwitchKind(obj, 3, &arg);
    }
}

void camSwitchToReplayRegion(s32 i, s32 fixed_player, CmRegion* region)
{

    CmMainData* obj = cmGetMainData(i);
    CmReplayArg arg;
    if (obj != NULL) {
        arg.fixed_player = fixed_player;
        arg.region = region;
        arg.shot_mask = 30;
        camSwitchKind(obj, 3, &arg);
    }
}

s32 camFindFreeNumber(void)
{

    s32 number;
    for (number = 5; number < 32; number++) {
        if (cmGetMainData(number) == NULL) {
            return number;
        }
    }
    if (number >= 32) {
        __assert("cmlib.c", 0x4AB, "number < Cm_Camera_Max");
    }
    return 0;
}

void fn_camDestroyAnimCamera(s32 i)
{

    camDestroy(i);
}

static inline s32 cmFindFree(void)
{

    s32 i;
    for (i = 5; i < 32; i++) {
        if (cmGetMainData(i) == NULL) {
            return i;
        }
    }
    if (i >= 32) {
        __assert("cmlib.c", 0x4AB, "number < Cm_Camera_Max");
    }
    return 0;
}

static s32 camCreateReplay(s32 player, u8 controller_idx, s32 viewport_kind, s32 viewport_index, s32 mode)
{

    s32 idx;
    CmMainData* obj;
    CmCamera* s;
    s32 i;
    HSD_RectF32 vp;
    HSD_Scissor sc;
    f32 d;
    f32 k274;
    CmReplayArg arg;

    idx = cmFindFree();
    camCreate(idx);
    obj = cmGetMainData(idx);
    fn_800B5554(idx);
    s = cmGetCamera(idx);
    if (s != NULL) {
        s->controller_idx = controller_idx;
    }
    if (viewport_kind == 1) {
        camSetFullScreenView(idx);
    } else if (viewport_kind == 2) {
        camSetHalfScreenView(idx, viewport_index);
    } else if (viewport_kind == 3) {
        camSetQuarterScreenView(idx, viewport_index);
    }
    camGetViewport(obj, &vp);
    d = vp.ymax - vp.ymin;
    sc.left = vp.xmin;
    sc.right = vp.xmax;
    k274 = 0.083333336f;
    sc.top = vp.ymin + k274 * d;
    sc.bottom = vp.ymax - k274 * d;
    for (i = 0; i < 32; i++) {
        s = cmGetCamera(i);
        if (s != NULL && s->viewport_kind == viewport_kind && s->viewport_index == viewport_index) {
            if (i == idx || s->has_render_camera) {
                HSD_CObjSetScissor(s->cobj, &sc);
            } else {
                camSetDisabled(i, 1);
            }
        }
    }
    arg.fixed_player = 5;
    arg.player = player;
    arg.shot_mask = 0x1002;
    arg.region = NULL;
    arg.mode = mode;
    camSwitchKind(obj, 3, &arg);
    camTryClearBlendByNumber(idx);
    return idx;
}

void camCreateReplayInView(s32 i, s32 a, s32 b, s32 e)
{
    /* not the definition's types (u8 player port, s32 view kind and index): with those this function converts the arguments
     * itself and grows from 0x8C to 0x94 bytes */
    s32 camCreateReplay(s32 a, s32 b, u8 c, u8 d, s32 e);

    CmCamera* s = cmGetCamera(i);
    u8 c, d;
    if (s != NULL) {
        c = s->viewport_kind;
        d = s->viewport_index;
    } else {
        c = 1;
        d = 0;
    }
    camCreateReplay(a, b, c, d, e);
}

static inline void cmStartAnim(s32 i, CmAnimDesc* desc, s32 anim, s32 base_kind, s32 frame, s32 blend_len, Mtx* mtx)
{

    CmMainData* obj = cmGetMainData(i);
    CmAnimArg arg;
    if (obj != NULL) {
        arg.desc = desc;
        arg.anim = anim;
        arg.frame = frame;
        arg.blend_len = blend_len;
        arg.mtx = mtx;
        arg.base_kind = base_kind;
        arg.x4 = 0;
        camSwitchKind(obj, 4, &arg);
    }
}

void camStartFallDeathAnim(s32 i, Vec3* t, Vec3* b, Vec3* a)
{

    Vec3 s = { 1.0f, 1.0f, 1.0f };
    CmMainData* obj = cmGetMainData(i);
    Mtx m;
    f32 scale;
    if (obj != NULL) {
        scale = grGetStageScale();
        s.x *= scale;
        s.y *= scale;
        s.z *= scale;
        lbMakeOrientationMtx(m, a, b, t, &s);
        cmStartAnim(i, cmGlobal.anim_table->desc, cmGlobal.anim_table->anim, obj->base_kind, 0, 0x28, &m);
        camTryClearBlendByNumber(i);
    }
}

void camStartIntroAnim(s32 i, s32 n, s32 e, Vec3* t, Vec3* b, Vec3* a)
{

    Vec3 s = { 1.0f, 1.0f, 1.0f };
    CmMainData* obj;
    Mtx m;
    f32 scale;
    if (n != -1) {
        obj = cmGetMainData(i);
        if (obj != NULL) {
            scale = grGetStageScale();
            s.x *= scale;
            s.y *= scale;
            s.z *= scale;
            lbMakeOrientationMtx(m, a, b, t, &s);
            cmStartAnim(i, cmGlobal.anim_table[n].desc, cmGlobal.anim_table[n].anim, obj->base_kind, e, 0x1E, &m);
            camTryClearBlendByNumber(i);
        }
    }
}

static inline void cmAttachNode(s32 i, CmCam* node)
{

    CmMainData* o = cmGetMainData(i);
    if (o != NULL) {
        o->node = node;
        node->cameras |= 1 << i;
    }
}

static inline void cmStartFixed(s32 i, CmCameraParam* p)
{

    CmMainData* obj = cmGetMainData(i);
    CmCameraParam params;
    if (obj != NULL) {
        params = *p;
        camSwitchKind(obj, 0, &params);
    }
}

s32 camCreateAnimCamera(s32 player, HSD_JObj* jobj, CmAnimDesc* desc, s32 count, s32 restore_len)
{

    HSD_CObj* cobj;
    HSD_RectS16 vp;
    HSD_GObj* cam;
    s32 other;
    CmMainData* pd;
    s32 r;
    CmViewOffset rect;
    s32 j;
    CmCam* g;
    HSD_Scissor sc;
    CmCamera* s;
    Mtx m;
    CmCameraParam params;
    u8 bit;
    CmMainData* o;
    s32 idx;

    idx = cmFindFree();
    cam = camCreate(idx);
    HSD_GObjPLinkChange(cam, 0x12, 0);
    cam->render_cb = camAnimRender;
    if (plGetRiderGObj(player)) {
        g = plGetRiderCam(player);
        if (g != NULL) {
            cmAttachNode(idx, g);
        }
    } else {
        for (j = 0; j < 5; j++) {
            if (plGetRiderGObj(j) && (g = plGetRiderCam(j)) != NULL) {
                OSReport(String__s_d_not_found_player_d_use_player_d, "cmlib.c", 0x3DF, player, j);
                cmAttachNode(idx, g);
                goto done;
            }
        }
        OSReport(String_Debug__NoSuchPLayerGOBJFormatStr, player);
        __assert("cmlib.c", 0x3E5, "0");
    }
done:
    fn_800B5554(idx);
    pd = camGetByPlayer(player);
    if (pd != NULL && (s = pd->cp) != NULL) {
        other = s->number;
    } else {
        other = -1;
    }
    o = cmGetMainData(other);
    rect = o->offset;
    bit = o->sphere_pullback;
    params = o->kind_param;
    cmStartFixed(idx, &params);
    o = cmGetMainData(idx);
    o->offset = rect;
    o->sphere_pullback = bit;
    camTryClearBlendByNumber(idx);
    r = camGetAnimBlendFrames();
    PSMTXCopy(HSD_JObjGetMtxPtr(jobj), m);
    cmStartAnim(idx, desc, 0, 0, 0, r, &m);
    camStartFrameBlendByNumber(idx, r);
    if (camIsActive(other)) {
        s = cmGetCamera(other);
        if (s->viewport_kind == 1) {
            camSetFullScreenView(idx);
        } else if (s->viewport_kind == 2) {
            camSetHalfScreenView(idx, s->viewport_index);
        } else if (s->viewport_kind == 3) {
            camSetQuarterScreenView(idx, s->viewport_index);
        }
    } else {
        camSetFullScreenView(idx);
        vp.xmin = 0;
        vp.xmax = 1;
        vp.ymin = 0;
        vp.ymax = 1;
        sc.left = 0;
        sc.right = 1;
        sc.top = 0;
        sc.bottom = 1;
        cobj = camGetCObj(idx);
        HSD_CObjSetViewport(cobj, &vp);
        HSD_CObjSetScissor(cobj, &sc);
        lbcamera_UpdateViewportAspect(cobj);
    }
    PlyView_GetFullscreenViewport(&vp);
    PlyView_GetFullscreenScissor(&sc);
    camStartViewportLerp(idx, &vp, &sc, count);
    o = cmGetMainData(idx);
    o->u.anim.restore = 1;
    o->u.anim.restore_param = params;
    o->u.anim.restore_len = restore_len;
    o->u.anim.restore_camera = other;
    return idx;
}

s32 camIsSubjective(s32 i)
{
    CmMainData* obj = cmGetMainData(i);
    if (obj != NULL && obj->kind == 2) {
        return 1;
    }
    return 0;
}

s32 camIsObjective(s32 i)
{
    CmMainData* obj = cmGetMainData(i);
    if (obj != NULL && obj->kind == 1) {
        return 1;
    }
    return 0;
}

s32 camIsReplay(s32 i)
{
    CmMainData* obj = cmGetMainData(i);
    if (obj != NULL && obj->kind == 3) {
        return 1;
    }
    return 0;
}

void camTryClearBlendByNumber(s32 i)
{

    CmMainData* obj = cmGetMainData(i);
    if (obj != NULL) {
        camClearBlend(obj);
    }
}

static inline void cmSetControllerIdx(s32 i, u8 controller_idx)
{

    CmCamera* s = cmGetCamera(i);
    if (s != NULL) {
        s->controller_idx = controller_idx;
    }
}

void camCreatePlayerView(s32 i, s32 player, s32 v)
{

    CmCam* g;
    s32 j;

    camCreate(i);
    if (plGetRiderGObj(player)) {
        g = plGetRiderCam(player);
        if (g != NULL) {
            cmAttachNode(i, g);
        }
    } else {
        for (j = 0; j < 5; j++) {
            if (plGetRiderGObj(j) && (g = plGetRiderCam(j)) != NULL) {
                OSReport(String__s_d_not_found_player_d_use_player_d, "cmlib.c", 0x3DF, player, j);
                cmAttachNode(i, g);
                goto done;
            }
        }
        OSReport(String_Debug__NoSuchPLayerGOBJFormatStr, player);
        __assert("cmlib.c", 0x3E5, "0");
    }
done:
    cmSetControllerIdx(i, v);
    camSwitchToObjective(i);
    camTryClearBlendByNumber(i);
    fn_800B5554(i);
}

void camClearBlendByNumber(s32 i)
{

    camClearBlend(cmGetMainData(i));
}

void camStartFrameBlendByNumber(s32 i, s32 v)
{

    camStartFrameBlend(cmGetMainData(i), v);
}

void camSetDisabled(s32 i, s32 disabled)
{
    CmCamera* s = cmGetCamera(i);
    if (s != NULL) {
        s->disabled = disabled;
    }
}

void camSetFullScreenView(s32 i)
{

    CmCamera* s = cmGetCamera(i);
    if (s != NULL && s->cobj != NULL) {
        lbcamera_SetFullScreenView(s->cobj);
        s->viewport_kind = 1;
        s->viewport_index = 0;
    }
}

void camSetHalfScreenView(s32 i, s32 viewport_index)
{
    CmCamera* s = cmGetCamera(i);
    if (s != NULL && s->cobj != NULL) {
        lbcamera_SetHalfScreenView(s->cobj, viewport_index);
        s->viewport_kind = 2;
        s->viewport_index = viewport_index;
    }
}

void camSetQuarterScreenView(s32 i, s32 viewport_index)
{
    CmCamera* s = cmGetCamera(i);
    if (s != NULL && s->cobj != NULL) {
        lbcamera_SetQuarterScreenView(s->cobj, viewport_index);
        s->viewport_kind = 3;
        s->viewport_index = viewport_index;
    }
}

f32 camCalcProjectedSize(HSD_CObj* cobj, Vec3* pos, f32 dist)
{

    Vec3 eye;
    Vec3 v;
    Vec3 diff;
    f32 d;
    f32 t;
    HSD_CObjGetEyeVector(cobj, &v);
    HSD_CObjGetEyePosition(cobj, &eye);
    diff.x = pos->x - eye.x;
    diff.y = pos->y - eye.y;
    diff.z = pos->z - eye.z;
    d = diff.x * v.x + diff.y * v.y + diff.z * v.z;
    if (d < -dist) {
        return 0.0f;
    }
    if (d > dist) {
        t = tan(0.5f * (0.017453292f * HSD_CObjGetFov(cobj)));
        return (dist * (cobj->viewport.ymax - cobj->viewport.ymin)) / (d * t);
    }
    return cobj->viewport.ymax - cobj->viewport.ymin;
}

f32 camCalcFocalLength(HSD_CObj* cobj)
{

    f32 t = tan(0.5f * (0.017453292f * HSD_CObjGetFov(cobj)));
    return (cobj->viewport.ymax - cobj->viewport.ymin) / (2.0f * t);
}

f32 camCalcProjectedHeight(HSD_CObj* cobj, Vec3* pos, Vec3* v, Vec3* eye, f32 dist, f32 scale)
{

    Vec3 diff;
    f32 d;
    f32 r;
    diff.x = pos->x - eye->x;
    diff.y = pos->y - eye->y;
    diff.z = pos->z - eye->z;
    d = diff.x * v->x + diff.y * v->y + diff.z * v->z;
    if (d < -dist) {
        return 0.0f;
    }
    if (d > dist) {
        r = 2.0f * dist;
        return r * scale / d;
    }
    return cobj->viewport.ymax - cobj->viewport.ymin;
}

HSD_CObj* camGetNodeCObj(CmCam* p)
{
    s32 i;
    CmCamera* s;
    for (i = 0; i < 32; i++) {
        s = cmGetCamera(i);
        if (s != NULL && s->maindata != NULL && s->maindata->node == p) {
            return s->cobj;
        }
    }
    return NULL;
}

static inline f32 my_fabsf_w(f32 x)
{
    return x < 0.0f ? -x : x;
}

f32 cmCalcApproachVel(f32 d, f32 vel, f32 mspd, f32 accel)
{
    f32 v = vel;
    if (!(accel >= 0.0f)) {
        __assert("cmlib.c", 0x770, "accel>=0.0F");
    }
    if (!(mspd >= 0.0f)) {
        __assert("cmlib.c", 0x771, "mspd>=0.0F");
    }
    if (0.0f != d) {
        if ((d > 0.0f && v >= 0.0f) ||
            (d < 0.0f && v <= 0.0f))
        {
            if (accel > 0.0f) {
                f32 stop = 0.5f * (v * (my_fabsf_w(v) / accel));
                if (d > 0.0f) {
                    if (d < stop) {
                        v -= accel;
                        if (d > 0.5f * (v * (my_fabsf_w(v) / accel))) {
                            v = sqrtf(2.0f * (d * accel));
                        }
                    } else {
                        v += accel;
                        if (d < 0.5f * (v * (my_fabsf_w(v) / accel))) {
                            v = sqrtf(2.0f * (d * accel));
                        }
                    }
                } else {
                    if (d > stop) {
                        v += accel;
                        if (d < 0.5f * (v * (my_fabsf_w(v) / accel))) {
                            v = -sqrtf(2.0f * (-d * accel));
                        }
                    } else {
                        v -= accel;
                        if (d > 0.5f * (v * (my_fabsf_w(v) / accel))) {
                            v = -sqrtf(2.0f * (-d * accel));
                        }
                    }
                }
            }
        } else {
            v *= 0.5f;
            if (d > 0.0) {
                v += accel;
            } else {
                v -= accel;
            }
        }
    }
    if (v > mspd) {
        v = mspd;
    } else if (v < -mspd) {
        v = -mspd;
    }
    return v;
}

static inline HSD_Spline* getConnectSpl(s32 id) { return grGetConnectSpline(id); }
static inline void findFarthestResult(s32 id, f32 t, GrCameraSplineResult* list, s32 n, HSD_Spline** outSpl, f32* outT)
{
    Vec3 pos;
    Vec3 p;
    s32 i;
    f32 d;
    f32 best;
    best = -1.0f;
    splArcLengthPoint(&pos, getConnectSpl(id), t);
    for (i = 0; i < n; i++) {
        HSD_Spline* spl = grGetCameraSplineResultSpl(list, i);
        f32 pt = grGetCameraSplineResultT(list, i);
        splArcLengthPoint(&p, spl, pt);
        d = PSVECSquareDistance(&pos, &p);
        if (best < d) {
            *outSpl = spl;
            best = d;
            *outT = pt;
        }
    }
}
s32 camGetCoursePointAhead(s32 id, Vec3* dv, HSD_Spline** outSpl, f32* outT, f32 t, f32 d)
{
    GrCameraSplineResult list;
    s32 n;

    grGetCameraSplines(id, &list, t, d);
    n = list.num;
    if (n > 0) {
        if (n == 1) {
            *outSpl = grGetCameraSplineResultSpl(&list, 0);
            *outT = grGetCameraSplineResultT(&list, 0);
        } else {
            findFarthestResult(id, t, &list, n, outSpl, outT);
        }
        return 1;
    }
    return 0;
}

s32 camGetPosition(s32 i, Vec3* out)
{
    CmMainData* o = cmGetMainData(i);
    if (o != NULL) {
        *out = o->cur;
        return 1;
    }
    return 0;
}

s32 camGetPrevPosition(s32 i, Vec3* out)
{
    CmMainData* o = cmGetMainData(i);
    if (o != NULL) {
        *out = o->prev;
        return 1;
    }
    return 0;
}

s32 camGetDirection(s32 i, Vec3* out)
{
    CmMainData* o = cmGetMainData(i);
    if (o != NULL) {
        out->x = o->blend.param.interest.x - o->blend.param.eye.x;
        out->y = o->blend.param.interest.y - o->blend.param.eye.y;
        out->z = o->blend.param.interest.z - o->blend.param.eye.z;
        if (cmVec_Normalize(out, out) > 0.0001f) {
            return 1;
        }
    }
    return 0;
}

s32 camGetUp(s32 i, Vec3* out)
{
    CmCameraParam* p = cmGetParam(i);
    if (p != NULL) {
        *out = p->up;
        return 1;
    }
    return 0;
}

static inline void* cmGetCObj(s32 i)
{
    void* v;
    void* w;
    if (i < 0 || i >= 32) {
        return 0;
    }
    v = cmGlobal.inactive_cobj[i];
    w = cmGlobal.cobj[i];
    if (!camIsActive(i) && v != 0) {
        return v;
    }
    return w;
}

s32 camStartViewportLerp(s32 i, HSD_RectS16* vp, HSD_Scissor* sc, s32 count)
{

    HSD_GObj* cam = cmGetGObj(i);
    void* cobj;
    CmCamera* s;
    GObj_RenderFunc x;
    if (cam == NULL) {
        return 0;
    }
    cobj = cmGetCObj(i);
    if (cobj == 0) {
        return 0;
    }
    s = cmGetCamera(i);
    if (s == NULL) {
        return 0;
    }
    HSD_CObjGetViewport(cobj, &s->viewport);
    HSD_CObjGetScissor(cobj, &s->scissor);
    lbcamera_StartViewportLerp(&s->lerp, cobj, vp, sc, count);
    x = cam->render_cb;
    HSD_GObjGXLinkRemove(cam);
    GObj_SetupGXLinkMax(cam, x, 1);
    return 1;
}

s32 camStartViewportRestore(s32 i, s32 a)
{

    void* cobj;
    CmCamera* s;
    if (cmGetGObj(i) == NULL) {
        return 0;
    }
    cobj = cmGetCObj(i);
    if (cobj == 0) {
        return 0;
    }
    s = cmGetCamera(i);
    if (s == NULL) {
        return 0;
    }
    lbcamera_StartViewportLerp(&s->lerp, cobj, &s->viewport, &s->scissor, a);
    return 1;
}

s32 camUpdateViewportLerp(s32 i)
{
    CmCamera* s = cmGetCamera(i);
    if (s == NULL) {
        return 1;
    }
    return lbcamera_UpdateViewportLerp(&s->lerp);
}

s32 camGetCObjPlayer(HSD_CObj* o)
{
    HSD_GObj* c = o->gobj;
    if (c != NULL) {
        CmCam* p = ((CmCamera*)c->user_data)->maindata->node;
        if (p != NULL) {
            return p->player;
        }
    }
    return 5;
}

f32 cmGetQuakeEfScaleS(void)
{
    return cmGlobal.param->quake_ef_scale_s;
}

f32 cmGetQuakeEfScaleM(void)
{
    return cmGlobal.param->quake_ef_scale_m;
}

f32 cmGetQuakeEfScaleL(void)
{
    return cmGlobal.param->quake_ef_scale_l;
}

f32 cmGetQuakeEfScaleLoop(void)
{
    return cmGlobal.param->quake_ef_scale_loop;
}

f32 cmGetAspectMult(CmMainData* o)
{
    switch (o->cp->viewport_kind) {
    case 0:
    case 1:
    default:
        return cmGlobal.param->aspect_mult_1p;
    case 2:
        return cmGlobal.param->aspect_mult_2p;
    case 3:
    case 4:
        return cmGlobal.param->aspect_mult_4p;
    }
}

static inline s32 cmApplyFlash(s32 i, s32 a, s32 b)
{
    CmCamera* s = cmGetCamera(i);
    s32 ok = 0;
    if (s != NULL) {
        if (s->fog == NULL) {
            LbBgFlashDesc d;
            d.cobj = s->cobj;
            d.rect.left = 0.0f;
            d.rect.top = 0.0f;
            d.rect.right = 640.0f;
            d.rect.bottom = 480.0f;
            d.color_scale = 1.0f;
            d.render_priority = 1;
            s->fog = lbBgFlashCreate(&d);
        }
        if (s->fog != NULL) {
            ok = lbBgFlashApply(s->fog, a, b);
        }
    }
    return ok;
}

s32 camApplyFlash(CmCam* c, s32 a, s32 b)
{

    s32 i;
    s32 result;
    result = 1;
    for (i = 0; i < 32; i++) {
        if (c->cameras & (1 << i)) {
            if (cmApplyFlash(i, a, b) == 0) {
                result = 0;
            }
        }
    }
    return result;
}

s32 camApplyFlashAll(s32 a, s32 b)
{

    s32 i;
    s32 ok = 1;
    for (i = 0; i < 32; i++) {
        if (cmApplyFlash(i, a, b) == 0) {
            ok = 0;
        }
    }
    return ok;
}

void camResetFlash(CmCam* o)
{

    s32 i;
    for (i = 0; i < 32; i++) {
        if (o->cameras & (1 << i)) {
            CmCamera* s = cmGetCamera(i);
            if (s != NULL && s->fog != NULL) {
                lbBgFlashReset(s->fog);
            }
        }
    }
}

void camResetFlashAll(void)
{

    s32 i;
    for (i = 0; i < 32; i++) {
        CmCamera* s = cmGetCamera(i);
        if (s != NULL && s->fog != NULL) {
            lbBgFlashReset(s->fog);
        }
    }
}

static inline void cmStartPause(s32 i)
{

    CmCamera* s = cmGetCamera(i);
    s32 z;
    if (s != NULL && s->mode == 0) {
        if (s->maindata->kind == 1 || s->maindata->kind == 2 || s->maindata->kind == 6 || s->maindata->kind == 9) {
            z = 0;
        } else if (s->maindata->kind == 4 || s->maindata->kind == 5 || s->maindata->kind == 7 || s->maindata->kind == 8) {
            z = 1;
        } else {
            return;
        }
        if (s->maindata != NULL) {
            camPauseStart(s);
            s->mode = 1;
            s->pause_roll = z;
            s->blend_frame = 0;
            s->blend_len = 5;
        }
    }
}

void camStartPauseAll(void)
{

    s32 i;
    for (i = 0; i < 32; i++) {
        cmStartPause(i);
    }
}

void camEndPauseAll(void)
{
    s32 i;
    for (i = 0; i < 32; i++) {
        CmCamera* s = cmGetCamera(i);
        if (s != NULL && s->mode != 0) {
            s->mode = 3;
            s->blend_frame = 0;
            s->blend_len = 3;
        }
    }
}

s32 camCObjIsPaused(HSD_CObj* o)
{
    if (o != NULL) {
        HSD_GObj* c = o->gobj;
        if (c != NULL && ((CmCamera*)c->user_data)->mode != 0) {
            return 1;
        }
    }
    return 0;
}

s32 camCObjIsReplay(HSD_CObj* o)
{
    if (o != NULL) {
        HSD_GObj* c = o->gobj;
        if (c != NULL) {
            CmMainData* co = ((CmCamera*)c->user_data)->maindata;
            if (co != NULL && co->kind == 3) {
                return 1;
            }
        }
    }
    return 0;
}

s32 camCObjIsAnimRestoring(HSD_CObj* o)
{
    if (o != NULL) {
        HSD_GObj* c = o->gobj;
        if (c != NULL) {
            CmMainData* co = ((CmCamera*)c->user_data)->maindata;
            if (co != NULL && co->kind == 4 && co->u.anim.restore) {
                return 1;
            }
        }
    }
    return 0;
}

s32 camCObjGetSplitCount(HSD_CObj* o)
{
    if (o != NULL) {
        HSD_GObj* c = o->gobj;
        if (c != NULL) {
            u8 v = ((CmCamera*)c->user_data)->viewport_kind;
            if (v == 1) {
                return 1;
            }
            if (v == 2) {
                return 2;
            }
            if (v == 3) {
                return 4;
            }
        }
    }
    return 1;
}

void camSetRenderCamera(s32 i, s32 render_camera)
{
    CmCamera* s = cmGetCamera(i);
    if (s != NULL) {
        s->has_render_camera = 1;
        s->no_input = 1;
        s->render_camera = render_camera;
    }
}

void fn_800BC3DC(void)
{
}
