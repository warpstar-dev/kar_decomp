#include "types.h"
#include "game/cmwork.h"
#include "game/cmlib.h"
#include "game/camera.h"

s32 camFollowThink(CmMainData* cam, u8 port) {
    return 0;
}

/* camera kind 11's update_goal (CmKindDesc): follow camera u.k11.camera's current view */
static inline HSD_GObj* getEntry(s32 i) {
    if (i < 0 || i >= 0x20) {
        return NULL;
    }
    return cmGlobal.gobj[i];
}

static inline CmCamera* getP(HSD_GObj* e) {
    if (e != NULL) {
        return e->user_data;
    }
    return NULL;
}

static inline CmMainData* getV(CmCamera* q) {
    if (q != NULL) {
        return q->maindata;
    }
    return 0;
}

static inline CmCameraParam* getS(CmMainData* v) {
    if (v != NULL) {
        return &v->blend.param;
    }
    return NULL;
}

void camFollowUpdateGoal(CmMainData* cam, s32 reset) {
    CmCameraParam* s = getS(getV(getP(getEntry(cam->u.k11.camera))));
    if (s != NULL) {
        cam->goal_param = *s;
    }
}

/* camera kind 11's CmKindDesc.update_view */
void camFollowUpdateView(CmMainData* cam) {
    Vec3 v;

    cam->kind_param = cam->goal_param;
    camCalcListenerPos(&cam->kind_param.interest, &cam->node->pos, &v);
    camSetListenerPos(cam, &v);
}

/* camera kind 11's init (CmKindDesc.init): follow camera `*arg` */
void camFollowInit(CmMainData* cam, s32* arg) {
    CmCamera* cp;
    cam->u.k11.camera = *arg;
    cp = cam->cp;
    cp->render_camera = *arg;
    camSetEyeHitsEnabled(&cam->cp->eye_hits, 0);
}

void camFollowDestroy(CmMainData* cam) {
}
