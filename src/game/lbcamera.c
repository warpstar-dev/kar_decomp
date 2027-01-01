#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "game/lbcamera.h"
#include "sysdolphin/baselib/cobj.h"
#include "msl/math.h"
#include "game/vecinline.h"

/* .data */
static HSD_RectS16 PlyView_HalfViewports[2] = { { 4, 0x27C, 0x14, 0xE4 }, { 4, 0x27C, 0xFC, 0x1CC } };
static HSD_Scissor PlyView_HalfScissors[2] = { { 4, 0x27C, 0x14, 0xE4 }, { 4, 0x27C, 0xFC, 0x1CC } };
static HSD_RectS16 var_lbcamera_HudHalfViewports[2] = { { 0, 0x280, 0, 0xE4 }, { 0, 0x280, 0xFC, 0x1E0 } };
static HSD_RectS16 PlyView_QuarterViewports[4] = {
    { 0xA, 0x13E, 0x14, 0xE4 }, { 0xA, 0x13E, 0xFC, 0x1CC },
    { 0x142, 0x276, 0x14, 0xE4 }, { 0x142, 0x276, 0xFC, 0x1CC },
};
static HSD_Scissor PlyView_QuarterScissors[4] = {
    { 0xA, 0x13E, 0x14, 0xE4 }, { 0xA, 0x13E, 0xFC, 0x1CC },
    { 0x142, 0x276, 0x14, 0xE4 }, { 0x142, 0x276, 0xFC, 0x1CC },
};
static HSD_RectS16 var_lbcamera_HudQuarterViewports[4] = {
    { 0xA, 0x13E, 0x14, 0xE4 }, { 0xA, 0x13E, 0xFC, 0x1CC },
    { 0x142, 0x276, 0x14, 0xE4 }, { 0x142, 0x276, 0xFC, 0x1CC },
};
static HSD_RectS16 var_lbcamera_RadarQuarterViewports[4] = {
    { 0, 0x13E, 0x14, 0xE4 }, { 0, 0x13E, 0xFC, 0x1CC },
    { 0x142, 0x280, 0x14, 0xE4 }, { 0x142, 0x280, 0xFC, 0x1CC },
};
static HSD_Scissor var_lbcamera_RadarQuarterScissors[4] = {
    { 0, 0x13E, 0x14, 0xE4 }, { 0, 0x13E, 0xFC, 0x1CC },
    { 0x142, 0x280, 0x14, 0xE4 }, { 0x142, 0x280, 0xFC, 0x1CC },
};

/* .sdata */
static HSD_RectS16 PlyView_FullscreenViewport = { 0, 0x280, 0, 0x1E0 };
static HSD_Scissor PlyView_FullscreenScissor = { 0, 0x280, 0, 0x1E0 };
static HSD_RectS16 var_hudFullscreenViewport = { 0, 0x280, 0, 0x1E0 };
static HSD_RectS16 var_mapRaceViewport = { 0x20B, 0x276, 0x23, 0x73 };
static HSD_Scissor var_mapRaceScissor = { 0x20B, 0x276, 0x23, 0x73 };
static HSD_RectS16 var_mapCityViewport = { 0, 0xA0, 0x154, 0x1CC };
static HSD_Scissor var_mapCityScissor = { 0, 0xA0, 0x154, 0x1CC };
static HSD_RectS16 var_mapHalfScreenViewport = { 0x37, 0xD7, 0x69, 0xE1 };
static HSD_Scissor var_mapHalfScreenScissor = { 0x37, 0xD7, 0x69, 0xE1 };

/* .bss */
static ProjParams var_lbCamera_pvParam;

/* lbcamera_CalcViewportAspect */
f32 lbcamera_CalcViewportAspect(HSD_CObj* cobj) {
    HSD_RectF32 vp;
    HSD_CObjGetViewportf(cobj, &vp);
    return 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F);
}

/* lbcamera_UpdateViewportAspect */
void lbcamera_UpdateViewportAspect(HSD_CObj* cobj) {
    HSD_RectF32 vp;
    HSD_CObjGetViewportf(cobj, &vp);
    HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
}

/* lbcamera_LoadDescUpdateAspect */
HSD_CObj* lbcamera_LoadDescUpdateAspect(void* desc) {
    HSD_RectF32 vp;
    HSD_CObj* cobj = HSD_CObjLoadDesc(desc);
    HSD_CObjGetViewportf(cobj, &vp);
    HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    return cobj;
}

/* lbcamera_SetFullScreenView */
void lbcamera_SetFullScreenView(HSD_CObj* cobj) {
    HSD_RectF32 vp;
    {
        HSD_CObjSetViewport(cobj, &PlyView_FullscreenViewport);
        HSD_CObjSetScissor(cobj, &PlyView_FullscreenScissor);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetHudFullScreenView */
void lbcamera_SetHudFullScreenView(HSD_CObj* cobj) {
    HSD_RectF32 vp;
    {
        HSD_CObjSetViewport(cobj, &var_hudFullscreenViewport);
        HSD_CObjSetScissor(cobj, &PlyView_FullscreenScissor);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetHalfScreenView */
void lbcamera_SetHalfScreenView(HSD_CObj* cobj, s32 idx) {
    HSD_RectF32 vp;
    if (cobj != NULL && idx >= 0 && idx < sizeof(PlyView_HalfViewports) / sizeof(PlyView_HalfViewports[0])) {
        HSD_CObjSetViewport(cobj, &PlyView_HalfViewports[idx]);
        HSD_CObjSetScissor(cobj, &PlyView_HalfScissors[idx]);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetHudHalfScreenView */
void lbcamera_SetHudHalfScreenView(HSD_CObj* cobj, s32 idx) {
    HSD_RectF32 vp;
    if (cobj != NULL && idx >= 0 && idx < sizeof(var_lbcamera_HudHalfViewports) / sizeof(var_lbcamera_HudHalfViewports[0])) {
        HSD_CObjSetViewport(cobj, &var_lbcamera_HudHalfViewports[idx]);
        HSD_CObjSetScissor(cobj, &PlyView_HalfScissors[idx]);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetQuarterScreenView */
void lbcamera_SetQuarterScreenView(HSD_CObj* cobj, s32 idx) {
    HSD_RectF32 vp;
    if (cobj != NULL && idx >= 0 && idx < sizeof(PlyView_QuarterViewports) / sizeof(PlyView_QuarterViewports[0])) {
        HSD_CObjSetViewport(cobj, &PlyView_QuarterViewports[idx]);
        HSD_CObjSetScissor(cobj, &PlyView_QuarterScissors[idx]);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetHudQuarterScreenView */
void lbcamera_SetHudQuarterScreenView(HSD_CObj* cobj, s32 idx) {
    HSD_RectF32 vp;
    if (cobj != NULL && idx >= 0 && idx < sizeof(var_lbcamera_HudQuarterViewports) / sizeof(var_lbcamera_HudQuarterViewports[0])) {
        HSD_CObjSetViewport(cobj, &var_lbcamera_HudQuarterViewports[idx]);
        HSD_CObjSetScissor(cobj, &PlyView_QuarterScissors[idx]);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetRadarQuarterScreenView */
void lbcamera_SetRadarQuarterScreenView(HSD_CObj* cobj, s32 idx) {
    HSD_RectF32 vp;
    if (cobj != NULL && idx >= 0 && idx < sizeof(var_lbcamera_RadarQuarterViewports) / sizeof(var_lbcamera_RadarQuarterViewports[0])) {
        HSD_CObjSetViewport(cobj, &var_lbcamera_RadarQuarterViewports[idx]);
        HSD_CObjSetScissor(cobj, &var_lbcamera_RadarQuarterScissors[idx]);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetMapRaceView */
void lbcamera_SetMapRaceView(HSD_CObj* cobj) {
    HSD_RectF32 vp;
    if (cobj != NULL) {
        HSD_CObjSetViewport(cobj, &var_mapRaceViewport);
        HSD_CObjSetScissor(cobj, &var_mapRaceScissor);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetMapCityView */
void lbcamera_SetMapCityView(HSD_CObj* cobj) {
    HSD_RectF32 vp;
    if (cobj != NULL) {
        HSD_CObjSetViewport(cobj, &var_mapCityViewport);
        HSD_CObjSetScissor(cobj, &var_mapCityScissor);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_SetMapHalfScreenView */
void lbcamera_SetMapHalfScreenView(HSD_CObj* cobj) {
    HSD_RectF32 vp;
    if (cobj != NULL) {
        HSD_CObjSetViewport(cobj, &var_mapHalfScreenViewport);
        HSD_CObjSetScissor(cobj, &var_mapHalfScreenScissor);
        HSD_CObjGetViewportf(cobj, &vp);
        HSD_CObjSetAspect(cobj, 1.255375F * (((vp.xmax - vp.xmin) / (vp.ymax - vp.ymin)) / 1.3333334F));
    }
}

/* lbcamera_ProjectWorldToScreenChecked */
s32 lbcamera_ProjectWorldToScreenChecked(HSD_CObj* cobj, Vec3* pos, Vec3* out, s32 check) {
    HSD_Scissor sc;
    Vec3 scr;
    s32 x;
    s32 y;

    if ((u32)lbvector_ProjectWorldToScreen(cobj, pos, &scr, 0) == 0) {
        return 0;
    }
    if (out != NULL) {
        *out = scr;
    }
    if (check != 0) {
        if (scr.x > 2147483647.0f || scr.x < -2147483647.0f ||
            scr.y > 2147483647.0f || scr.y < -2147483647.0f) {
            return 0;
        }
        x = scr.x;
        y = scr.y;
        HSD_CObjGetScissor(cobj, &sc);
        if (x < sc.left || x >= sc.right || y < sc.top || y >= sc.bottom) {
            return 0;
        }
    }
    return 1;
}

/* lbcamera_IsSphereVisible */
s32 lbcamera_IsSphereVisible(HSD_CObj* cobj, Vec3* pos, f32 r0, f32 r1) {
    Vec3 eye;
    Vec3 interest;
    Vec3 near;
    Vec3 d;
    Vec3 scr;
    HSD_Scissor sc;
    f32 r;
    s32 y;
    s32 x;
    f32 dist;

    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetInterest(cobj, &interest);
    dist = lbvector_ClosestPointOnLine(&interest, &eye, pos, &near);
    r = r0 + r1;
    if (dist < r) {
        return 1;
    }
    d.x = near.x - pos->x;
    d.y = near.y - pos->y;
    d.z = near.z - pos->z;
    lbvector_NormalizeWithAxisFallback(&d, &d);
    d.x *= r;
    d.y *= r;
    d.z *= r;
    d.x += pos->x;
    d.y += pos->y;
    d.z += pos->z;
    if (lbvector_ProjectWorldToScreenPV(cobj, &d, &scr, 0, &var_lbCamera_pvParam) == NULL) {
        return 0;
    }
    if (scr.x > 2147483647.0f || scr.x < -2147483647.0f ||
        scr.y > 2147483647.0f || scr.y < -2147483647.0f) {
        return 0;
    }
    x = scr.x;
    y = scr.y;
    HSD_CObjGetScissor(cobj, &sc);
    if (x < sc.left || x >= sc.right || y < sc.top || y >= sc.bottom) {
        return 0;
    }
    return 1;
}

void lbcamera_GetFrustum(HSD_CObj* cobj, LbFrustum* f) {
    Vec3 c[4];
    s32 i;
    Vec3 fwd;
    Vec3 up;
    Vec3 right;
    Vec3 b0;
    Vec3 a0;
    Vec3 b1;
    Vec3 a1;
    Vec3 b2;
    Vec3 a2;
    Vec3 b3;
    Vec3 a3;
    f32 (*m)[4];
    f32 w;
    f32 t;
    Vec3 rv;
    Vec3 uv;
    Vec3 ctr;
    Vec3 nrv;

    HSD_CObjGetEyePosition(cobj, &f->eye);
    if (!HSD_CObjGetEyeVector(cobj, &fwd)) {
        __assert("lbcamera.c", 0x21E, "ret");
    }
    m = HSD_CObjGetViewingMtxPtr(cobj);
    up.x = m[1][0];
    up.y = m[1][1];
    up.z = m[1][2];
    lbvector_CrossNormalize(&up, &fwd, &right);
    t = 0.017453292F * HSD_CObjGetFov(cobj);
    t = tan(0.5F * t);
    w = t * HSD_CObjGetAspect(cobj);
    rv.x = right.x * w; rv.y = right.y * w; rv.z = right.z * w;
    uv.x = up.x * t; uv.y = up.y * t; uv.z = up.z * t;
    ctr.x = f->eye.x + fwd.x; ctr.y = f->eye.y + fwd.y; ctr.z = f->eye.z + fwd.z;
    vecSet(&c[0], ctr.x + (rv.x + uv.x), ctr.y + (rv.y + uv.y), ctr.z + (rv.z + uv.z));
    vecSet(&c[1], ctr.x + (-rv.x + uv.x), ctr.y + (-rv.y + uv.y), ctr.z + (-rv.z + uv.z));
    vecSet(&c[2], ctr.x + (-rv.x - uv.x), ctr.y + (-rv.y - uv.y), ctr.z + (-rv.z - uv.z));
    vecSet(&c[3], ctr.x + (rv.x - uv.x), ctr.y + (rv.y - uv.y), ctr.z + (rv.z - uv.z));

    for (i = 0; i < 4; i++) {
        vecSubTo(&c[i], &f->eye, &f->rel[i]);
    }
    vecSubTo(&c[0], &f->eye, &a0);
    vecSubTo(&c[1], &f->eye, &b0);
    lbvector_CrossNormalize(&b0, &a0, &f->planes[0].n);
    f->planes[0].d = vlInner(&f->planes[0].n, &f->eye);
    vecSubTo(&c[1], &f->eye, &a1);
    vecSubTo(&c[2], &f->eye, &b1);
    lbvector_CrossNormalize(&b1, &a1, &f->planes[1].n);
    f->planes[1].d = vlInner(&f->planes[1].n, &f->eye);
    vecSubTo(&c[2], &f->eye, &a2);
    vecSubTo(&c[3], &f->eye, &b2);
    lbvector_CrossNormalize(&b2, &a2, &f->planes[2].n);
    f->planes[2].d = vlInner(&f->planes[2].n, &f->eye);
    vecSubTo(&c[3], &f->eye, &a3);
    vecSubTo(&c[0], &f->eye, &b3);
    lbvector_CrossNormalize(&b3, &a3, &f->planes[3].n);
    f->planes[3].d = vlInner(&f->planes[3].n, &f->eye);
}

/* lbcamera_ClassifyBoxByPlane */
static inline f32 planeDist(LbPlane* p, Vec3* v) {
    return p->n.x * v->x + p->n.y * v->y + p->n.z * v->z - p->d;
}
f32 lbcamera_ClassifyBoxByPlane(LbPlane* p, Vec3* min, Vec3* max) {
    Vec3 pv;
    Vec3 nv;
    f32 dist;
    f32 zero;

    if (p->n.x > 0.0f) {
        if (p->n.y > 0.0f) {
            if (p->n.z > 0.0f) {
                pv.x = max->x; pv.y = max->y; pv.z = max->z;
                nv.x = min->x; nv.y = min->y; nv.z = min->z;
            } else {
                pv.x = max->x; pv.y = max->y; pv.z = min->z;
                nv.x = min->x; nv.y = min->y; nv.z = max->z;
            }
        } else {
            if (p->n.z > 0.0f) {
                pv.x = max->x; pv.y = min->y; pv.z = max->z;
                nv.x = min->x; nv.y = max->y; nv.z = min->z;
            } else {
                pv.x = max->x; pv.y = min->y; pv.z = min->z;
                nv.x = min->x; nv.y = max->y; nv.z = max->z;
            }
        }
    } else {
        if (p->n.y > 0.0f) {
            if (p->n.z > 0.0f) {
                pv.x = min->x; pv.y = max->y; pv.z = max->z;
                nv.x = max->x; nv.y = min->y; nv.z = min->z;
            } else {
                pv.x = min->x; pv.y = max->y; pv.z = min->z;
                nv.x = max->x; nv.y = min->y; nv.z = max->z;
            }
        } else {
            if (p->n.z > 0.0f) {
                pv.x = min->x; pv.y = min->y; pv.z = max->z;
                nv.x = max->x; nv.y = max->y; nv.z = min->z;
            } else {
                pv.x = min->x; pv.y = min->y; pv.z = min->z;
                nv.x = max->x; nv.y = max->y; nv.z = max->z;
            }
        }
    }
    zero = 0.0f;
    dist = planeDist(p, &nv);
    if (dist > zero) {
        return dist;
    }
    dist = planeDist(p, &pv);
    if (dist < zero) {
        return dist;
    }
    return zero;
}

/* lbcamera_IntersectRayBox */
static inline f32 fabsf_(f32 x) {
    return x < 0.0f ? -x : x;
}
s32 lbcamera_IntersectRayBox(Vec3* org, Vec3* dir, Vec3* min, Vec3* max) {
    f32 tmin;
    f32 tmax;
    f32 d;
    f32 t1;
    f32 t2;

    tmin = -3.4028235e38f;
    tmax = 3.4028235e38f;
#define SLAB(c)                                                         \
    if (fabsf_(dir->c) < 1e-5f) { \
        if (org->c < min->c || max->c < org->c) {                       \
            return 0;                                                   \
        }                                                               \
    } else {                                                            \
        t1 = (min->c - org->c) / dir->c;                                     \
        t2 = (max->c - org->c) / dir->c;                                     \
        if (t2 > t1) {                                                  \
            if (t1 > tmin) {                                            \
                tmin = t1;                                              \
            }                                                           \
            if (t2 < tmax) {                                            \
                tmax = t2;                                              \
            }                                                           \
        } else {                                                        \
            if (t2 > tmin) {                                            \
                tmin = t2;                                              \
            }                                                           \
            if (t1 < tmax) {                                            \
                tmax = t1;                                              \
            }                                                           \
        }                                                               \
        if (!(tmin <= tmax)) {                                          \
            return 0;                                                   \
        }                                                               \
    }
    SLAB(x)
    SLAB(y)
    SLAB(z)
    if (tmin >= 0.0f || tmax >= 0.0f) {
        return 1;
    }
    return 0;
}

/* lbcamera_SegmentCrossesFrustumPlanes */
s32 lbcamera_SegmentCrossesFrustumPlanes(Vec3* p0, Vec3* p1, LbPlane* planes) {
    f32 denom;
    f32 dist;
    f32 t;
    f32 a;
    s32 i;
    LbPlane* p;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 oy;
    f32 ox;
    f32 oz;
    f32 tmin;
    f32 tmax;

    dx = p1->x - (ox = p0->x);
    dy = p1->y - (oy = p0->y);
    dz = p1->z - (oz = p0->z);
    tmin = -3.4028235e38f;
    tmax = 3.4028235e38f;
    for (i = 0, p = planes; i < 4; i++, p++) {
        denom = p->n.x * dx + p->n.y * dy + p->n.z * dz;
        dist = p->n.x * ox + p->n.y * oy + p->n.z * oz;
        a = denom < 0.0f ? -denom : denom;
        if (a < 1e-5f) {
            if (dist > p->d) {
                return 0;
            }
        } else {
            t = (p->d - dist) / denom;
            if (denom < 0.0f) {
                if (t > tmin) {
                    tmin = t;
                }
            } else {
                if (t < tmax) {
                    tmax = t;
                }
            }
        }
        if (tmin > tmax) {
            return 0;
        }
    }
    if ((0.0f <= tmin && tmin <= 1.0f) ||
        (0.0f <= tmax && tmax <= 1.0f)) {
        return 1;
    }
    return 0;
}

/* lbcamera_IsBoxVisible */
s32 lbcamera_IsBoxVisible(LbFrustum* f, Vec3* min, Vec3* max) {
    Vec3 a;
    Vec3 b;
    s32 inside;
    s32 i;
    f32 d;

    inside = 1;
    for (i = 0; i < 4; i++) {
        d = lbcamera_ClassifyBoxByPlane(&f->planes[i], min, max);
        if (d > 0.0F) {
            return 0;
        }
        if (0.0F == d) {
            inside = 0;
        }
    }
    if (inside) {
        return 1;
    }
    for (i = 0; i < 4; i++) {
        if (lbcamera_IntersectRayBox(&f->eye, &f->rel[i], min, max)) {
            return 1;
        }
    }
    vecSet(&a, max->x, max->y, max->z);
    vecSet(&b, max->x, max->y, min->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, min->x, max->y, max->z);
    vecSet(&b, min->x, max->y, min->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, min->x, min->y, max->z);
    vecSet(&b, min->x, min->y, min->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, max->x, min->y, max->z);
    vecSet(&b, max->x, min->y, min->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, max->x, max->y, max->z);
    vecSet(&b, max->x, min->y, max->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, max->x, min->y, max->z);
    vecSet(&b, min->x, min->y, max->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, min->x, min->y, max->z);
    vecSet(&b, min->x, max->y, max->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, min->x, max->y, max->z);
    vecSet(&b, max->x, max->y, max->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, max->x, max->y, min->z);
    vecSet(&b, max->x, min->y, min->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, max->x, min->y, min->z);
    vecSet(&b, min->x, min->y, min->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, min->x, min->y, min->z);
    vecSet(&b, min->x, max->y, min->z);
    if (lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes)) {
        return 1;
    }
    vecSet(&a, min->x, max->y, min->z);
    vecSet(&b, max->x, max->y, min->z);
    return lbcamera_SegmentCrossesFrustumPlanes(&a, &b, f->planes) != 0;
}

/* lbcamera_SetPVParam */
void lbcamera_SetPVParam(HSD_CObj* a) {
    lbvector_GetPVParam(a, &var_lbCamera_pvParam);
}

/* PlyView_GetFullscreenViewport */
void PlyView_GetFullscreenViewport(HSD_RectS16* out) {
    *out = PlyView_FullscreenViewport;
}

/* PlyView_GetFullscreenScissor */
void PlyView_GetFullscreenScissor(HSD_Scissor* out) {
    *out = PlyView_FullscreenScissor;
}

/* PlyView_GetHalfScissor */
void PlyView_GetHalfScissor(s32 i, HSD_Scissor* out) {
    *out = PlyView_HalfScissors[i];
}

/* PlyView_GetQuarterScissor */
void PlyView_GetQuarterScissor(s32 i, HSD_Scissor* out) {
    *out = PlyView_QuarterScissors[i];
}

/* lbcamera_StartViewportLerp */
void lbcamera_StartViewportLerp(LbCamLerp* c, HSD_CObj* cobj, HSD_RectS16* vp, HSD_Scissor* sc, s32 count) {
    HSD_Scissor s;

    c->cobj = cobj;
    c->vp_dst.xmin = vp->xmin;
    c->vp_dst.ymin = vp->ymin;
    c->vp_dst.xmax = vp->xmax;
    c->vp_dst.ymax = vp->ymax;
    c->sc_dst[0] = sc->left;
    c->sc_dst[2] = sc->top;
    c->sc_dst[1] = sc->right;
    c->sc_dst[3] = sc->bottom;
    HSD_CObjGetViewportf(c->cobj, &c->vp);
    HSD_CObjGetScissor(c->cobj, &s);
    c->sc[0] = s.left;
    c->sc[2] = s.top;
    c->sc[1] = s.right;
    c->sc[3] = s.bottom;
    c->count = count;
}

s32 lbcamera_UpdateViewportLerp(LbCamLerp* c) {
    HSD_Scissor sc;

    if (c->count == 0) {
        return 1;
    }
    if (c->count == 1) {
        HSD_CObjSetViewportf(c->cobj, &c->vp_dst);
        sc.left = c->sc_dst[0];
        sc.top = c->sc_dst[2];
        sc.right = c->sc_dst[1];
        sc.bottom = c->sc_dst[3];
        HSD_CObjSetScissor(c->cobj, &sc);
        lbcamera_UpdateViewportAspect(c->cobj);
        c->count--;
        return 1;
    }
    c->vp.xmin += (c->vp_dst.xmin - c->vp.xmin) / c->count;
    c->vp.ymin += (c->vp_dst.ymin - c->vp.ymin) / c->count;
    c->vp.xmax += (c->vp_dst.xmax - c->vp.xmax) / c->count;
    c->vp.ymax += (c->vp_dst.ymax - c->vp.ymax) / c->count;
    HSD_CObjSetViewportf(c->cobj, &c->vp);
    c->sc[0] += (c->sc_dst[0] - c->sc[0]) / c->count;
    c->sc[2] += (c->sc_dst[2] - c->sc[2]) / c->count;
    c->sc[1] += (c->sc_dst[1] - c->sc[1]) / c->count;
    c->sc[3] += (c->sc_dst[3] - c->sc[3]) / c->count;
    if (c->sc[0] < 0.0F) {
        c->sc[0] = 0.0F;
    }
    if (c->sc[2] < 0.0F) {
        c->sc[2] = 0.0F;
    }
    if (c->sc[1] < 0.0F) {
        c->sc[1] = 0.0F;
    }
    if (c->sc[3] < 0.0F) {
        c->sc[3] = 0.0F;
    }
    sc.left = c->sc[0];
    sc.top = c->sc[2];
    sc.right = c->sc[1];
    sc.bottom = c->sc[3];
    HSD_CObjSetScissor(c->cobj, &sc);
    lbcamera_UpdateViewportAspect(c->cobj);
    c->count--;
    return 0;
}
