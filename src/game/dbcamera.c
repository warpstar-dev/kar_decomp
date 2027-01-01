#include "types.h"
#include "dolphin/os.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gx.h"
#include "dolphin/os/OSThread.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/dbcamera.h"
#include "game/lbvector.h"
#include "msl/math.h"
#include "game/cmlib.h"
#include "game/camera.h"
#include "game/cmglobal.h"
#include "game/cmwork.h"
#include "game/cmreplay.h"
#include "msl/runtime.h"
#include "game/plwork.h"
#include "game/dbtext.h"
#include "game/lbdebug.h"
#include "game/lbnet.h"
#include "game/gcpmemcard.h"
#include "game/gmglobal.h"
#include "game/ifwork.h"
#include "game/dbmap.h"
#include "game/plclearchecker.h"
#include "game/grlib.h"
#include "msl/stdio.h"
#include "game/lbmemcard.h"
#include "msl/string.h"
#include "game/grcoll.h"
#include "game/vecinline.h"

static s32 dbCameraEditStep;
static DbCameraEntry* dbCameraBlockTable;
static DbCameraSplineRange* dbCameraSplineRanges;
static McDesc* dbCameraCardDescs;
static u8* dbCameraCardBuffer;
static s32 dbCameraSaveTimer;
static s32 dbCameraLoadTimer;
static u8 var_dbCameraSplineBlinkTimer;

/* .data (pooled behind one base register) */

char* var_dbCameraErrorMessages[15] = {
    "",
    "unknown map",
    "long filename",
    "no usb",
    "can not open",
    "write buff over",
    "weite error",
    "memory full (system)",
    "memory full (lib)",
    "no card",
    "no file",
    "broken card",
    "broken data",
    "please format",
    "card full",
};
char* var_dbCameraCardResultNames[17] = {
    "Ready",
    "NoCheck",
    "BrokenRegion",
    "OldData",
    "NoRegion",
    "BrokenFile",
    "NoFile",
    "NoMemory",
    "FileMax",
    "Encoding",
    "Format",
    "Busy",
    "Other",
    "Fatal",
    "NoCard",
    "WrongDevice",
    "Illegal",
};
NameEntry dbCameraMenuCommands[7] = {
    { NULL, NULL },
    { "edit replay", dbCameraEditReplay },
    { "replay 1", (void (*)(s32, s32))dbCameraReplay1 },
    { "replay demo", (void (*)(s32, s32))dbCameraReplayDemo },
    { "replay all", (void (*)(s32, s32))dbCameraReplayAll },
    { "replay spec", (void (*)(s32, s32))dbCameraReplaySpec },
    { "replay spec2", (void (*)(s32, s32))dbCameraReplaySpec2 },
};
char* dbCameraModeText[9] = {
    "exit",
    "    new",
    "       remove",
    "             sort",
    "                 test",
    "                     save",
    "                         load",
    "                             usb-conv",
    "                                     usb-save",
};
char* dbCameraFollowText[3] = {
    "none",
    "target",
    "flip",
};
char* dbCameraMoveText[4] = {
    "none",
    "rail",
    "move",
    "shift",
};
GXColor dbCameraInterestBackColor = { 0x80, 0x80, 0x80, 0xFF };
GXColor dbCameraInterestColor = { 0xFF, 0xFF, 0xFF, 0xFF };
GXColor dbCameraRange0Color = { 0xFF, 0x40, 0x40, 0x80 };
GXColor dbCameraRange1Color = { 0x40, 0x40, 0xFF, 0x80 };
DbCamera var_dbCameraSlotInit = { 0 };
s32 var_dbCameraEditHoldFrames[4] = { 0 };
CmRegion dbCameraDefaultBlock = {
    { -1, 0.0f, 0.0f }, 0.0f, 0.0f, { -1, 0.0f, 0.0f }, 0.0f, 0.0f,
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 30.0f },
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 30.0f },
    0x1000000, 0, 0, 0, 200, 10, 1, 180, 180, 180, 180, 0, 100,
};
char String__Thread_info[0x40] = "------ Thread info ------\n\0\0base:%x, end:%x, size:%d peak:%d \n";
char String__camera__d[0x200] = "camera (%d)\0objective\0\0\0 es%8.4f\0\0\0\0  /%8.4f\0\0\0\0 ar%8.4f\0\0\0\0 da%8.4f\0\0\0\0 ca%8.4f\0\0\0\0 uo%8.4f\0\0\0\0 tp%8.4f\0\0\0\0 sl%8.4f\0\0\0\0 cr%8.4f\0\0\0\0 fv%8.4f\0\0\0\0 %s%s%s%s\0\0\0 %s%s%s%s%s%s%s%s%s%s\0\0\0subjective\0\0 be2 %2d %2d %2d\0\0\0\0 be1 %2d %2d %2d\0\0\0\0 now %2d %2d %2d\0\0\0\0 nex %2d %2d %2d\0\0\0\0 pl f%d p%d\0 fr %d/%d\0\0\0 sh %d/%d\0\0\0 frame%d\0\0\0\0 ex%8.2f\0\0\0\0 ey%8.2f\0\0\0\0 ez%8.2f\0\0\0\0 ax%8.2f\0\0\0\0 ay%8.2f\0\0\0\0 az%8.2f\0\0\0\0 ux%8.2f\0\0\0\0 uy%8.2f\0\0\0\0 uz%8.2f\0\0\0\0 fv%8.2f\0\0\0\0 mg%8.4f\0\0\0\0 vm%8.4f\0\0\0\0 ls%8.4f\0\0\0\0 gs%8.4f\0\0\0\0 %s%s%s%s%s%s%s%s%s%s%s";

DbCamera dbCameraSlots[32];
DbCameraMenu dbCameraMenu;
DbCameraData dbCameraData;
CmRegion dbCameraEditBlock;

extern u8 _stack_end[];

void dbCameraInit(void) {
    u8* p;
    int i;
    DbCamera* arr;

    OSGetCurrentThread();
    for (p = _stack_end + 4; (u32)p < OSGetStackPointer(); p++) {
        *p = 0xAA;
    }
    for (i = 0; i < 32; i++) {
        dbCameraSlots[i] = var_dbCameraSlotInit;
    }
    dbCameraMenu.menu = 0;
    dbCameraMenu.edit = 0;
    dbCameraMenu.active = 0;
    dbCameraMenu.editMode = 0;
    dbCameraMenu.camera = -1;
    dbCameraMenu.cursor = 0;
    dbCameraMenu.timer = 0;
    dbCameraCreateGObj();
    dbCameraCreateWindows();
    dbCameraInitData();
    dbCameraBlockTable = NULL;
    dbCameraSplineRanges = NULL;
    dbCameraCardDescs = NULL;
    dbCameraInitCard();
}

/* A plain static: compiled here, so its 0.0f / 1.0f / 0.05f open the pool ahead of dbCameraTranslate's literals;
 * auto-inlined into its callers, the unreferenced copy stripped by mwld. */
static void dolly(Vec3* eye, Vec3* interest, f32 amount) {
    Vec3 d;
    f32 f;

    if (0.0f != amount) {
        cmVec_Direction(eye, interest, &d);
        f = cmVec_Distance(eye, interest);
        f *= 1.0f - 0.05f * amount;
        d.x *= f;
        d.y *= f;
        d.z *= f;
        eye->x = interest->x - d.x;
        eye->y = interest->y - d.y;
        eye->z = interest->z - d.z;
    }
}

void dbCameraTranslate(s32 idx, f32 dx, f32 dy) {
    Vec3* interest;
    Vec3* eye;
    f32 dist;
    f32 scale;
    Vec3 dir2;
    Vec3 side2;
    Vec3 up;
    Vec3 dir;
    Vec3 side;
    Vec3 tmp;

    eye = &dbCameraSlots[idx].p.eye;
    interest = &dbCameraSlots[idx].p.interest;
    dist = cmVec_Distance(eye, interest);
    scale = 0.017453292f * dbCameraSlots[idx].p.fov;
    { f32 h = 0.5f; scale = (f32)tan(scale * h); }
    scale = 0.03f * (2.0f * (dist * scale));
    if (0.0f != dx) {
        cmVec_Direction(eye, interest, &dir);
        cmVec_CrossNormalize(&dir, &dbCameraSlots[idx].p.up, &side);
        lbvector_NormalizeWithAxisFallback(&side, &side);
        side.x *= scale * dx;
        side.y *= scale * dx;
        side.z *= scale * dx;
        dbCameraSlots[idx].p.interest.x += side.x;
        dbCameraSlots[idx].p.interest.y += side.y;
        dbCameraSlots[idx].p.interest.z += side.z;
        dbCameraSlots[idx].p.eye.x += side.x;
        dbCameraSlots[idx].p.eye.y += side.y;
        dbCameraSlots[idx].p.eye.z += side.z;
    }
    if (0.0f != dy) {
        cmVec_Direction(eye, interest, &dir2);
        cmVec_CrossNormalize(&dir2, &dbCameraSlots[idx].p.up, &side2);
        tmp.x = dir2.y * side2.z - dir2.z * side2.y;
        tmp.y = dir2.z * side2.x - dir2.x * side2.z;
        tmp.z = dir2.x * side2.y - dir2.y * side2.x;
        up = tmp;
        lbvector_NormalizeWithAxisFallback(&up, &up);
        up.x *= -scale * dy;
        up.y *= -scale * dy;
        up.z *= -scale * dy;
        dbCameraSlots[idx].p.interest.x += up.x;
        dbCameraSlots[idx].p.interest.y += up.y;
        dbCameraSlots[idx].p.interest.z += up.z;
        dbCameraSlots[idx].p.eye.x += up.x;
        dbCameraSlots[idx].p.eye.y += up.y;
        dbCameraSlots[idx].p.eye.z += up.z;
    }
}

static inline DbCamera* getCamera(s32 idx) { return &dbCameraSlots[idx]; }
void dbCameraTranslateFollow(s32 idx, Vec3* off, f32 dx, f32 dy) {
    DbCamera* cam;
    Vec3* eye;
    f32 dist;
    Vec3* interest;
    f32 scale;
    Vec3 dir2;
    Vec3 side2;
    Vec3 up;
    Vec3 dir;
    Vec3 side;
    Vec3 tmp;

    if (off != 0) {
        cam = getCamera(idx);
        interest = &cam->eye2;
        eye = &cam->interest2;
        dist = cmVec_Distance(interest, eye);
        scale = 0.017453292f * dbCameraSlots[idx].p.fov;
        { f32 h = 0.5f; scale = (f32)tan(scale * h); }
        scale = 0.03f * ((dist * scale) * 2.0f);
        if (0.0f != dx) {
            cmVec_Direction(interest, eye, &dir);
            cmVec_CrossNormalize(&dir, &cam->p.up, &side);
            lbvector_NormalizeWithAxisFallback(&side, &side);
            side.x *= scale * dx;
            side.y *= scale * dx;
            side.z *= dx * scale;
            { f32 t = dbCameraSlots[idx].interest2.x; dbCameraSlots[idx].interest2.x = t + side.x; }
            dbCameraSlots[idx].interest2.y += side.y;
            dbCameraSlots[idx].interest2.z += side.z;
            dbCameraSlots[idx].eye2.x += side.x;
            dbCameraSlots[idx].eye2.y += side.y;
            dbCameraSlots[idx].eye2.z += side.z;
        }
        if (0.0f != dy) {
            cmVec_Direction(interest, eye, &dir2);
            cmVec_CrossNormalize(&dir2, &cam->p.up, &side2);
            tmp.x = dir2.y * side2.z - dir2.z * side2.y;
            tmp.y = dir2.z * side2.x - dir2.x * side2.z;
            tmp.z = dir2.x * side2.y - dir2.y * side2.x;
            up = tmp;
            lbvector_NormalizeWithAxisFallback(&up, &up);
            up.x = up.x * (-scale * dy);
            up.y *= -scale * dy;
            up.z *= -scale * dy;
            { f32 t = dbCameraSlots[idx].interest2.x; dbCameraSlots[idx].interest2.x = t + up.x; }
            dbCameraSlots[idx].interest2.y += up.y;
            dbCameraSlots[idx].interest2.z += up.z;
            dbCameraSlots[idx].eye2.x += up.x;
            dbCameraSlots[idx].eye2.y += up.y;
            dbCameraSlots[idx].eye2.z += up.z;
        }
        dbCameraSlots[idx].p.eye = dbCameraSlots[idx].eye2;
        dbCameraSlots[idx].p.eye.x += off->x;
        dbCameraSlots[idx].p.eye.y += off->y;
        dbCameraSlots[idx].p.eye.z += off->z;
        dbCameraSlots[idx].p.interest = dbCameraSlots[idx].interest2;
        dbCameraSlots[idx].p.interest.x += off->x;
        dbCameraSlots[idx].p.interest.y += off->y;
        dbCameraSlots[idx].p.interest.z += off->z;
    } else {
        dbCameraTranslate(idx, dx, dy);
    }
}

void dbCameraOrbit(Vec3* eye, Vec3* interest, Vec3* up, f32 dx, f32 dy)
{
    Vec3 dir;
    Vec3 axis;
    Mtx m;
    f32 ang;
    f32 dist;

    if (0.0f == dx && 0.0f == dy) {
        return;
    }
    cmVec_Direction(eye, interest, &dir);
    ang = acos(dir.x * up->x + dir.y * up->y + dir.z * up->z);
    ang = 57.29578f * ang;
    dy = 2.0f * dy;
    if (ang + dy > 179.0f) {
        dy = 179.0f - ang;
    }
    if (ang + dy < 1.0f) {
        dy = 1.0f - ang;
    }
    axis = vecCross(up, &dir);
    if (PSVECMag(&axis) < 1e-05f) {
        axis.x = 1.0f;
        axis.y = 0.0f;
        axis.z = 0.0f;
    } else {
        lbvector_NormalizeWithAxisFallback(&axis, &axis);
    }
    PSMTXRotAxisRad(m, &axis, 0.017453292f * dy);
    PSMTXMultVec(m, &dir, &dir);
    dist = cmVec_Distance(eye, interest);
    PSMTXRotAxisRad(m, up, 0.017453292f * (2.0f * dx));
    PSMTXMultVec(m, &dir, &dir);
    dir.x *= dist;
    dir.y *= dist;
    dir.z *= dist;
    eye->x = interest->x - dir.x;
    eye->y = interest->y - dir.y;
    eye->z = interest->z - dir.z;
}

static inline void orbit(Vec3* eye, Vec3* interest, Vec3* up, f32 dx, f32 dy) {
    Mtx m;
    Vec3 tmp;
    Vec3 dir;
    Vec3 axis;
    f32 angle;
    f32 dist;

    if (0.0f != dx || 0.0f != dy) {
        cmVec_Direction(eye, interest, &dir);
        angle = 57.29578f * (f32)acos(dir.x * up->x + dir.y * up->y + dir.z * up->z);
        dy = 2.0f * dy;
        if (angle + dy > 179.0f) {
            dy = 179.0f - angle;
        }
        if (angle + dy < 1.0f) {
            dy = 1.0f - angle;
        }
        tmp.x = up->y * dir.z - up->z * dir.y;
        tmp.y = up->z * dir.x - up->x * dir.z;
        tmp.z = up->x * dir.y - up->y * dir.x;
        axis = tmp;
        if (PSVECMag(&axis) < 1e-05f) {
            axis.x = 1.0f;
            axis.y = 0.0f;
            axis.z = 0.0f;
        } else {
            lbvector_NormalizeWithAxisFallback(&axis, &axis);
        }
        PSMTXRotAxisRad(m, &axis, 0.017453292f * dy);
        PSMTXMultVec(m, &dir, &dir);
        dist = cmVec_Distance(eye, interest);
        PSMTXRotAxisRad(m, up, 0.017453292f * (2.0f * dx));
        PSMTXMultVec(m, &dir, &dir);
        dir.x *= dist;
        dir.y *= dist;
        dir.z *= dist;
        eye->x = interest->x - dir.x;
        eye->y = interest->y - dir.y;
        eye->z = interest->z - dir.z;
    }
}

void dbCameraOrbitFollow(s32 idx, Vec3* ofs, f32 dx, f32 dy) {
    if (ofs != NULL) {
        orbit(&dbCameraSlots[idx].eye2, &dbCameraSlots[idx].interest2, &dbCameraSlots[idx].p.up, dx, dy);
        dbCameraSlots[idx].p.eye = dbCameraSlots[idx].eye2;
        dbCameraSlots[idx].p.eye.x += ofs->x;
        dbCameraSlots[idx].p.eye.y += ofs->y;
        dbCameraSlots[idx].p.eye.z += ofs->z;
        dbCameraSlots[idx].p.interest = dbCameraSlots[idx].interest2;
        dbCameraSlots[idx].p.interest.x += ofs->x;
        dbCameraSlots[idx].p.interest.y += ofs->y;
        dbCameraSlots[idx].p.interest.z += ofs->z;
    } else {
        orbit(&dbCameraSlots[idx].p.eye, &dbCameraSlots[idx].p.interest, &dbCameraSlots[idx].p.up, dx, dy);
    }
}

static inline DbCamera* getCam(s32 idx) {
    return &dbCameraSlots[idx];
}
#define C dbCameraSlots[idx]

static inline void tilt(Vec3* eye, Vec3* interest, Vec3* up, f32 amount) {
    Vec3 d;

    if (0.0f != amount) {
        cmVec_Direction(eye, interest, &d);
        lbvector_NormalizeWithAxisFallback(&d, &d);
        lbvector_RotateAboutAxis(up, &d, 0.017453292f * amount);
        if (PSVECMag(up) > 1e-05f) {
            lbvector_NormalizeWithAxisFallback(up, up);
        } else {
            up->z = 0.0f;
            up->x = 0.0f;
            up->y = 1.0f;
        }
    }
}

/* Plain static for the same reason: its 170.0f is pooled ahead of dbCameraFreeInput's -1.0f. */
static void clampf(f32* v)
{
    if (*v < 1.0f) *v = 1.0f; else if (*v > 170.0f) *v = 170.0f;
}

void dbCameraFreeInput(s32 idx, u32 btn, s32 unused, f32 dx, f32 dy) {
    f32 zoom;
    f32 dist;
    DbCamera* c;

    if (btn & 1) {
        if ((btn & 0x100000) || (btn & 0x200000)) {
            zoom = 0.0f;
        } else if ((btn & 0x400000) || (btn & 0x800000)) {
            if (btn & 0x400000) {
                zoom = -1.0f;
            } else if (btn & 0x800000) {
                zoom = 1.0f;
            } else {
                zoom = 0.0f;
            }
            dy = 0.0f;
        }
        dolly(&C.p.eye, &C.p.interest, dy);
        dbCameraSlots[idx].p.fov += zoom;
        clampf(&dbCameraSlots[idx].p.fov);
    } else if (btn & 2) {
        dbCameraTranslate(idx, -dx, -dy);
    } else if (dbCameraMenu.editMode != 0 && (btn & 0xC00)) {
        if ((btn & 0xC00) == 0xC00) {
            c = getCam(idx);
            dbCameraMenu.lock = 30;
            c->p.up.x = 0.0f;
            c->p.up.y = 1.0f;
            c->p.up.z = 0.0f;
        } else {
            if (btn & 0x400) {
                dx = 1.0f;
            } else if (btn & 0x800) {
                dx = -1.0f;
            } else {
                dx = 0.0f;
            }
            tilt(&C.p.eye, &C.p.interest, &C.p.up, dx);
        }
    } else {
        orbit(&dbCameraSlots[idx].p.eye, &dbCameraSlots[idx].p.interest, &dbCameraSlots[idx].p.up, dx, dy);
    }
}

#define C dbCameraSlots[idx]

void dbCameraFollowInput(s32 idx, u32 buttons, s32 unused, s32 trig, f32 x, f32 y)
{
    f32 d;
    Vec3 dz;
    Vec3 dd;
    Vec3 dl;
    Vec3 dt;
    DbCamera* c;
    DbCameraFlags* fl;
    Vec3* up2;
    Vec3* up;
    s32 i;

    if ((buttons & 0x40) && (trig & 0x20)) {
        i = C.slot + 1;
        for (; i < 5; i++) {
            if (camGetRiderCam(i) != NULL) {
                break;
            }
        }
        if (i == 5) {
            for (i = 0; i < 5; i++) {
                if (camGetRiderCam(i) != NULL) {
                    break;
                }
            }
        }
        if (i == 5) {
            i = 0;
        }
        C.slot = i;
    }
    {
        c = &C;
        fl = &c->flags;
        if (!fl->var_no_follow_rider) {
            CmCam* p = camGetRiderCam(c->slot);
            if (p != NULL) {
                C.ofs = p->pos;
            }
        }
        if (buttons & 1) {
            f32* fov;
            if ((buttons & 0x100000) || (buttons & 0x200000)) {
                d = 0.0f;
            } else if ((buttons & 0x400000) || (buttons & 0x800000)) {
                if (buttons & 0x400000) {
                    d = -1.0f;
                } else if (buttons & 0x800000) {
                    d = 1.0f;
                } else {
                    d = 0.0f;
                }
                y = 0.0f;
            }
            if (&c->ofs != NULL) {
                f32 f;

                if (0.0f != y) {
                    cmVec_Direction(&C.eye2, &C.interest2, &dz);
                    f = cmVec_Distance(&C.eye2, &C.interest2);
                    f *= -(0.05f * y - 1.0f);
                    dz.x *= f;
                    dz.y *= f;
                    dz.z *= f;
                    C.eye2.x = C.interest2.x - dz.x;
                    C.eye2.y = C.interest2.y - dz.y;
                    C.eye2.z = C.interest2.z - dz.z;
                }
                C.p.eye = C.eye2;
                C.p.eye.x += C.ofs.x;
                C.p.eye.y += C.ofs.y;
                C.p.eye.z += C.ofs.z;
                C.p.interest = C.interest2;
                C.p.interest.x += C.ofs.x;
                C.p.interest.y += C.ofs.y;
                C.p.interest.z += C.ofs.z;
            } else {
                f32 f;

                if (0.0f != y) {
                    cmVec_Direction(&C.p.eye, &C.p.interest, &dl);
                    f = cmVec_Distance(&C.p.eye, &C.p.interest);
                    f *= -(0.05f * y - 1.0f);
                    dl.x *= f;
                    dl.y *= f;
                    dl.z *= f;
                    C.p.eye.x = C.p.interest.x - dl.x;
                    C.p.eye.y = C.p.interest.y - dl.y;
                    C.p.eye.z = C.p.interest.z - dl.z;
                }
            }
            C.p.fov += d;
            clampf(&C.p.fov);
            return;
        }
        if (!fl->var_no_translate && (buttons & 2)) {
            dbCameraTranslateFollow(idx, &c->ofs, -x, -y);
            return;
        }
        if (dbCameraMenu.editMode != 0 && (buttons & 0xC00)) {
            if ((buttons & 0xC00) == 0xC00) {
                C.p.up.x = 0.0f;
                C.p.up.y = 1.0f;
                C.p.up.z = 0.0f;
                dbCameraMenu.lock = 30;
                return;
            }
            if (buttons & 0x400) {
                d = 1.0f;
            } else if (buttons & 0x800) {
                d = -1.0f;
            } else {
                d = 0.0f;
            }
        if (&c->ofs != NULL) {
            if (0.0f != d) {
                cmVec_Direction(&C.eye2, &C.interest2, &dd);
                lbvector_NormalizeWithAxisFallback(&dd, &dd);
                up = &C.p.up;
                lbvector_RotateAboutAxis(up, &dd, 0.017453292f * d);
                if (PSVECMag(up) > 1e-05f) {
                    lbvector_NormalizeWithAxisFallback(up, up);
                } else {
                    C.p.up.z = 0.0f;
                    C.p.up.x = 0.0f;
                    C.p.up.y = 1.0f;
                }
            }
            C.p.eye = C.eye2;
            C.p.eye.x += C.ofs.x;
            C.p.eye.y += C.ofs.y;
            C.p.eye.z += C.ofs.z;
            C.p.interest = C.interest2;
            C.p.interest.x += C.ofs.x;
            C.p.interest.y += C.ofs.y;
            C.p.interest.z += C.ofs.z;
        } else {
            if (0.0f != d) {
                cmVec_Direction(&C.p.eye, &C.p.interest, &dt);
                lbvector_NormalizeWithAxisFallback(&dt, &dt);
                up2 = &C.p.up;
                lbvector_RotateAboutAxis(up2, &dt, 0.017453292f * d);
                if (PSVECMag(up2) > 1e-05f) {
                    lbvector_NormalizeWithAxisFallback(up2, up2);
                } else {
                    C.p.up.z = 0.0f;
                    C.p.up.x = 0.0f;
                    C.p.up.y = 1.0f;
                }
            }
        }
        return;
        }
        dbCameraOrbitFollow(idx, &c->ofs, x, y);
    }
}

void dbCameraInput(s32 idx, s32 buttons, s32 trig, s32 rep, f32 x, f32 y) {
    DbCamera* cam;
    f32 ax;

    if (idx == 0) {
        dbCameraCardSave();
        dbCameraCardLoad();
    }
    if ((!(buttons & 0x40) || !(buttons & 0x20)) &&
        (dbCameraMenu.editMode == 0 || !(buttons & 0xC00)) && (buttons & 0xC60))
    {
        y = 0.0f;
        rep = 0;
        trig = 0;
        buttons = 0;
        x = y;
    }
    if (dbCameraMenu.lock > 0) {
        buttons &= ~0xC00;
        dbCameraMenu.lock--;
    }
    if (idx == -1) {
        return;
    }
    if (x < 0.0f) {
        ax = -x;
    } else {
        ax = x;
    }
    if (ax < 0.3f) {
        x = 0.0f;
    }
    if (y < 0.0f) {
        ax = -y;
    } else {
        ax = y;
    }
    if (ax < 0.3f) {
        y = 0.0f;
    }
    if ((trig & 8) && !(buttons & 0xC60)) {
        if (dbCameraSlots[idx].state == 0) {
            dbCameraStartFree(idx);
        } else if (dbCameraSlots[idx].state == 1) {
            dbCameraStartFollow(idx);
        } else {
            dbCameraStop(idx);
        }
    }
    cam = &dbCameraSlots[idx];
    if (cam->state == 0) {
        return;
    }
    switch (cam->state) {
    case 1:
        dbCameraFreeInput(idx, buttons, rep, x, y);
        break;
    case 2:
        dbCameraFollowInput(idx, buttons, rep, trig, x, y);
        break;
    }
    camSetCObjParam(camGetCObj(idx), &cam->p);
    if (0.0f != x || 0.0f != y || (buttons & 0xC00)) {
        dbCameraMenu.timer = 300;
    }
}

BOOL dbCameraIsActive(HSD_GObj* gobj) {
    return dbCameraSlots[((CmCamera*)gobj->user_data)->number].state != 0;
}

void dbCameraStop(s32 idx) {
    HSD_GObj* gobj;
    CmCamera* cp;
    CmMainData* p;
    CmCameraParam* q;

    if (idx == -1) {
        return;
    }
    if (dbCameraSlots[idx].state == 0) {
        return;
    }
    dbCameraSlots[idx].state = 0;
    if (camGetCObj(idx) == NULL) {
        return;
    }
    if (idx < 0 || idx >= 32) {
        gobj = NULL;
    } else {
        gobj = cmGlobal.gobj[idx];
    }
    if (gobj != NULL) {
        cp = gobj->user_data;
    } else {
        cp = NULL;
    }
    if (cp != NULL) {
        p = cp->maindata;
    } else {
        p = NULL;
    }
    if (p != NULL) {
        q = &p->blend.param;
    } else {
        q = NULL;
    }
    camSetCObjParam(camGetCObj(idx), q);
}

static inline HSD_GObj* GetGObj(s32 i) {
    if (i < 0 || i >= 32) {
        return NULL;
    }
    return cmGlobal.gobj[i];
}

static inline CmMainData* GetData(s32 i) {
    HSD_GObj* gobj = GetGObj(i);
    CmCamera* cp;
    if (gobj != NULL) {
        cp = gobj->user_data;
    } else {
        cp = NULL;
    }
    if (cp != NULL) {
        return cp->maindata;
    }
    return NULL;
}

static inline CmCameraParam* GetParams(s32 i) {
    CmMainData* p = GetData(i);
    if (p != NULL) {
        return &p->blend.param;
    }
    return NULL;
}

#define C dbCameraSlots[idx]

static inline s32 __ir1(s32 v) { return v; }
void dbCameraStartFree(s32 idx)
{
    s32 state;
    CmCameraParam* src;
    Vec3 d;
    f32 len;
    f32 ay;

    if (idx == -1) {
        return;
    }
    state = __ir1(C.state);
    if (state == 1) {
        return;
    }
    if (GetData(idx) == NULL) {
        return;
    }
    C.state = 1;
    if (idx != -1 && camGetCObj(idx) != NULL) {
        camSetCObjParam(camGetCObj(idx), GetParams(idx));
    }
    if (state != 0) {
        return;
    }
    src = GetParams(idx);
    if (src == NULL) {
        return;
    }
    C.p = *src;
    C.p.up.x = 0.0f;
    C.p.up.y = 1.0f;
    C.p.up.z = 0.0f;
    d.x = C.p.interest.x - C.p.eye.x;
    d.y = C.p.interest.y - C.p.eye.y;
    d.z = C.p.interest.z - C.p.eye.z;
    len = PSVECMag(&d);
    if (len > 0.01f) {
        lbvector_NormalizeWithAxisFallback(&d, &d);
        ay = d.y;
        if (ay < 0.0f) {
            ay = -d.y;
        }
        if (ay > 0.99f) {
            C.p.eye.x = len;
            C.p.eye.y = 0.0f;
            C.p.eye.z = 0.0f;
        }
    } else {
        C.p.eye = C.p.interest;
        C.p.eye.z += 100.0f;
    }
}

static inline s32 FindSlot(CmCam* x) {
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetRiderGObj(i) != 0 && x == plGetRiderCam(i)) {
            return i;
        }
    }
    return 0;
}

#define C dbCameraSlots[idx]

static inline f32 Abs(f32 x) {
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

static inline void Setup(s32 idx, CmCameraParam* params) {
    f32 len;
    Vec3 v;

    C.p = *params;
    C.p.up.x = 0.0f;
    C.p.up.y = 1.0f;
    C.p.up.z = 0.0f;
    v.x = C.p.interest.x - C.p.eye.x;
    v.y = C.p.interest.y - C.p.eye.y;
    v.z = C.p.interest.z - C.p.eye.z;
    len = PSVECMag(&v);
    if (len > 0.01f) {
        lbvector_NormalizeWithAxisFallback(&v, &v);
        if (Abs(v.y) > 0.99f) {
            C.p.eye.x = len;
            C.p.eye.y = 0.0f;
            C.p.eye.z = 0.0f;
        }
    } else {
        C.p.eye = C.p.interest;
        C.p.eye.z += 100.0f;
    }
}

static inline Vec3* Eye2(DbCamera* cam) {
    Vec3* eye2 = &cam->eye2;
    return eye2;
}

void dbCameraStartFollow(s32 idx) {
    DbCamera* cam;
    s32 state;
    CmCameraParam* params;
    CmMainData* data;
    CmCam* x;
    CmCam* p;

    if (idx == -1) {
        return;
    }
    cam = &C;
    state = C.state;
    if (state == 2) {
        return;
    }
    if (GetData(idx) == NULL) {
        return;
    }
    cam->state = 2;
    if (idx != -1 && camGetCObj(idx) != NULL) {
        params = GetParams(idx);
        camSetCObjParam(camGetCObj(idx), params);
    }
    if (state == 0) {
        params = GetParams(idx);
        if (params != NULL) {
            Setup(idx, params);
        }
    }
    data = GetData(idx);
    if (data != NULL && (x = data->node) != NULL) {
        C.slot = FindSlot(x);
    } else {
        C.slot = 0;
    }
    p = camGetRiderCam(C.slot);
    if (p != NULL) {
        C.ofs = p->pos;
    }
    C.interest2.z = 0.0f;
    C.interest2.y = 0.0f;
    C.interest2.x = 0.0f;
    C.eye2.x = C.p.eye.x - C.p.interest.x;
    C.eye2.y = C.p.eye.y - C.p.interest.y;
    C.eye2.z = C.p.eye.z - C.p.interest.z;
    {
        Vec3* eye2 = Eye2(cam);
        lbvector_NormalizeWithAxisFallback(eye2, eye2);
    }
    C.eye2.x *= 10.0f;
    C.eye2.y *= 10.0f;
    C.eye2.z *= 10.0f;
    cam->flags.var_no_follow_rider = 0;
    cam->flags.var_no_translate = 0;
}

#define SHOW(m)                                                                                        \
    if ((m) != NULL) {                                                                                 \
        (m)->flags |= 0x40;                                                                            \
        (m)->flags |= 0x80;                                                                            \
    }

void dbCameraMenuInput(s32 port) {
    s32 held;
    s32 rep;
    s32 trig;
    s32 i;
    s32 idx;

    if (dbIsModeCamera() != 0) {
        if (dbCameraMenu.active == 0) {
            dbCameraMenu.active = 1;
            dbCameraData.windows_hidden = 0;
            if (dbCameraMenu.editMode == 0) {
                if (dbCameraMenu.menu != NULL) {
                    dbCameraMenu.menu->flags &= ~0x40;
                    dbCameraMenu.menu->flags &= ~0x80;
                }
                SHOW(dbCameraMenu.edit)
            } else {
                SHOW(dbCameraMenu.menu)
                if (dbCameraMenu.edit != NULL) {
                    if (!dbCameraData.windows_hidden) {
                        dbCameraMenu.edit->flags &= ~0x40;
                        dbCameraMenu.edit->flags &= ~0x80;
                    } else {
                        dbCameraMenu.edit->flags |= 0x40;
                        dbCameraMenu.edit->flags |= 0x80;
                    }
                }
            }
            if (dbCameraMenu.card != NULL) {
                if (dbCameraData.memcard_step != 0 && !dbCameraData.windows_hidden) {
                    dbCameraMenu.card->flags &= ~0x40;
                    dbCameraMenu.card->flags &= ~0x80;
                } else {
                    dbCameraMenu.card->flags |= 0x40;
                    dbCameraMenu.card->flags |= 0x80;
                }
            }
            if (dbCameraMenu.error != NULL) {
                if (dbCameraData.err != 0 && !dbCameraData.windows_hidden) {
                    dbCameraMenu.error->flags &= ~0x40;
                    dbCameraMenu.error->flags &= ~0x80;
                } else {
                    dbCameraMenu.error->flags |= 0x40;
                    dbCameraMenu.error->flags |= 0x80;
                }
            }
        }
        if (dbCameraMenu.editMode == 0) {
            held = db_ButtonsPressed(port);
            rep = db_ButtonsRepeat(port);
            trig = db_ButtonsDown(port);
            if (held & 0x20) {
                idx = dbCameraMenu.camera;
                for (i = 0; i < 33; i++) {
                    idx = (idx + 1) % 32;
                    if ((u32)camGetCObj(idx) != 0) {
                        dbCameraMenu.camera = idx;
                        break;
                    }
                }
            } else if ((trig & 0x40) && !(trig & 0x20)) {
                if (rep & 2) {
                    dbCameraMenu.cursor++;
                    if ((u32)dbCameraMenu.cursor >= 7) {
                        dbCameraMenu.cursor = 0;
                    }
                } else if (rep & 1) {
                    dbCameraMenu.cursor--;
                    if (dbCameraMenu.cursor < 0) {
                        dbCameraMenu.cursor = 6;
                    }
                } else if (held & 0x100) {
                    if (dbCameraMenuCommands[dbCameraMenu.cursor].func != NULL) {
                        dbCameraMenuCommands[dbCameraMenu.cursor].func(
                            dbCameraMenu.camera, port);
                    }
                }
            }
        } else {
            dbCameraEditInput(port);
        }
        dbCameraPrintMenu();
    } else if (dbCameraMenu.active != 0) {
        dbCameraMenu.active = 0;
        SHOW(dbCameraMenu.menu)
        SHOW(dbCameraMenu.edit)
        SHOW(dbCameraMenu.card)
        SHOW(dbCameraMenu.error)
    }
}

/* One debug-camera window: the two colours are initialised locals passed by value. */
#define DBCAMERA_WINDOW(dst, x, y, cols, rows, b0, b1, b2, b3, t0, t1, t2, t3, cw, ch) \
    w = dbCreateTextWindow(0, x, y, cols, rows, NULL);                                  \
    if (w != NULL) {                                                                  \
        GXColor bg = { b0, b1, b2, b3 };                                              \
        GXColor text = { t0, t1, t2, t3 };                                            \
        w->flags &= ~0x10;                                                            \
        dbSetBGColor(w, bg);                                                          \
        dbSetTextColor(w, text);                                                      \
        dbSetCellSize(w, cw, ch);                                                     \
        w->flags |= 0x40;                                                             \
        w->flags |= 0x80;                                                             \
    }                                                                                 \
    dst = w;

void dbCameraCreateWindows(void)
{
    DbgWin* w;

    if (dbCameraMenu.menu == NULL) {
        DBCAMERA_WINDOW(dbCameraMenu.menu, 0, 0x14, 0x66, 0xE, 0x00, 0x00, 0x00, 0x48, 0xC8, 0xC8, 0xFF, 0xFF, 12.0f, 16.0f)
        DBCAMERA_WINDOW(dbCameraMenu.edit, 0, 0x14, 0x34, 0x17, 0x00, 0x00, 0x20, 0x48, 0xFF, 0xC0, 0xC0, 0xFF, 12.0f, 16.0f)
        DBCAMERA_WINDOW(dbCameraMenu.param, 0x21C, 0xC8, 0xA, 0xA, 0x00, 0x00, 0x00, 0x48, 0xC8, 0xC8, 0xFF, 0xFF, 9.0f, 12.0f)
        DBCAMERA_WINDOW(dbCameraMenu.error, 0xC0, 0xD0, 0x23, 3, 0x80, 0x20, 0x20, 0xC0, 0xFF, 0xFF, 0xFF, 0xFF, 12.0f, 16.0f)
        DBCAMERA_WINDOW(dbCameraMenu.card, 0xB4, 0xA0, 0x23, 5, 0x20, 0x20, 0x80, 0xC0, 0xFF, 0xFF, 0xFF, 0xFF, 12.0f, 16.0f)
    }
}

void dbCameraPrintMenu(void) {
    s32 i;
    HSD_GObj* gobj;
    CmCamera* cp;
    CmMainData* p;

    if (dbCameraMenu.active == 0) {
        return;
    }
    if (dbCameraMenu.editMode == 0) {
        if (dbCameraMenu.menu == NULL) {
            return;
        }
        dbEraseAllText(dbCameraMenu.menu);
        dbSetCursor(dbCameraMenu.menu, 0, 0);
        dbPutString(dbCameraMenu.menu, String__camera__d, dbCameraMenu.camera);
        if (dbCameraMenuCommands[dbCameraMenu.cursor].name != NULL) {
            dbPutString(dbCameraMenu.menu, "->%s",
                           dbCameraMenuCommands[dbCameraMenu.cursor].name);
        }
        dbSetCursor(dbCameraMenu.menu, 30, 0);
        for (i = 0; i < 32; i++) {
            gobj = GetGObj(i);
            if (gobj == NULL) {
                dbPutString(dbCameraMenu.menu, "-");
            } else if (camIsActive(i) != 0) {
                dbPutString(dbCameraMenu.menu, "o");
            } else {
                dbPutString(dbCameraMenu.menu, "x");
            }
        }
        if (dbCameraMenu.camera != -1) {
            gobj = GetGObj(dbCameraMenu.camera);
            if (gobj != NULL) {
                cp = gobj->user_data;
            } else {
                cp = NULL;
            }
            if (cp != NULL) {
                p = cp->maindata;
            } else {
                p = NULL;
            }
            if (p != NULL) {
                dbCameraPrintData(p, 0);
            }
        }
    } else if (dbCameraMenu.edit != NULL) {
        dbCameraPrintEdit();
    }
}

typedef struct ModeEntry {
    s32 (*fn)(s32, s32, s32, f32, f32);
    s32 type;
} ModeEntry;

/* The compiler numbers the ...data.0 / ...bss.0 base registers of a function in the order the file first pooled the sections
 * (the section pooled first gets the higher register). dbCameraPrintEdit needs .data pooled first, but no function of this
 * file that reached the DOL pools .data before dbCameraEditReplay pools .bss: the code that did was dead-stripped.
 * tu_data_order_ stands in for it (three .data references); nothing calls it, so the linker strips it. */
static void tu_data_order_(void) {
    dbPutString((DbgWin*)"unknown map", "long filename", "can not open");
}

s32 dbCameraPrintBlend(CmBlend* item, s32 x);

#define POS(r) dbSetCursor(dbCameraMenu.menu, x, r)
#define S(o) (str + (o))
#define YN(c, s) ((c) ? (s) : "-")

s32 dbCameraPrintData(CmMainData* p, s32 x) {
    CmCam* node;
    char* str;

    str = "unknown map";
    node = p->node;
    if (p->blend.next != NULL) {
        x = dbCameraPrintData(p->blend.next, x);
        x = dbCameraPrintBlend(&p->blend, x);
    }
    switch (p->kind) {
    case 0:
        POS(1);
        dbPutString(dbCameraMenu.menu, "none");
        break;
    case 1:
        POS(1);
        dbPutString(dbCameraMenu.menu, S(0x458));
        POS(2);
        dbPutString(dbCameraMenu.menu, S(0x464), p->u.k1.x200);
        POS(3);
        dbPutString(dbCameraMenu.menu, S(0x470), p->u.k1.x204);
        POS(4);
        dbPutString(dbCameraMenu.menu, S(0x47C), p->u.k1.x448);
        POS(5);
        dbPutString(dbCameraMenu.menu, S(0x488), PSVECMag(&node->dash_accel));
        POS(6);
        dbPutString(dbCameraMenu.menu, S(0x494), PSVECMag(&node->charge_boost));
        POS(7);
        dbPutString(dbCameraMenu.menu, S(0x4A0), p->u.k1.up_ofs);
        POS(8);
        dbPutString(dbCameraMenu.menu, S(0x4AC), p->u.k1.tilt);
        POS(9);
        dbPutString(dbCameraMenu.menu, S(0x4B8), 57.29578f * p->u.k1.slip_angle);
        POS(10);
        dbPutString(dbCameraMenu.menu, S(0x4C4), 57.29578f * p->u.k1.pitch);
        POS(11);
        dbPutString(dbCameraMenu.menu, S(0x4D0), p->goal_param.fov);
        POS(12);
        dbPutString(dbCameraMenu.menu, S(0x4DC), YN(p->u.k1.charging_timer, "P"), YN(p->u.k1.airborne, "F"),
                       YN(p->u.k1.var_looping, "L"), YN(p->u.k1.x40C, "B"));
        POS(13);
        dbPutString(dbCameraMenu.menu, S(0x4E8), YN(node->airborne, "F"), YN(node->jumping, "J"),
                       YN(node->landing, "L"), YN(node->charging, "P"),
                       YN(node->on_rough, "R"), YN(node->jump_cam_zone, "1"),
                       YN(node->second_jump_cam_zone, "2"), YN(node->on_rail, "T"),
                       YN(node->in_gondola, "W"), YN(node->in_cannon, "C"));
        break;
    case 2:
        POS(1);
        dbPutString(dbCameraMenu.menu, S(0x500));
        POS(2);
        dbPutString(dbCameraMenu.menu, " zoom");
        POS(3);
        dbPutString(dbCameraMenu.menu, " %f", p->u.k2.zoom);
        POS(4);
        dbPutString(dbCameraMenu.menu, " pan");
        POS(5);
        dbPutString(dbCameraMenu.menu, " %f", p->u.k2.pan);
        break;
    case 3:
        POS(1);
        dbPutString(dbCameraMenu.menu, "replay");
        POS(2);
        dbPutString(dbCameraMenu.menu, S(0x50C), p->u.replay.prev2.type, p->u.replay.prev2.a, p->u.replay.prev2.b);
        POS(3);
        dbPutString(dbCameraMenu.menu, S(0x520), p->u.replay.prev1.type, p->u.replay.prev1.a, p->u.replay.prev1.b);
        POS(4);
        dbPutString(dbCameraMenu.menu, S(0x534), p->u.replay.now.type, p->u.replay.now.a, p->u.replay.now.b);
        POS(5);
        dbPutString(dbCameraMenu.menu, S(0x548), p->u.replay.next.type, p->u.replay.next.a, p->u.replay.next.b);
        POS(6);
        dbPutString(dbCameraMenu.menu, S(0x55C), p->u.replay.fixed_player, p->u.replay.player);
        POS(7);
        dbPutString(dbCameraMenu.menu, S(0x568), p->u.replay.frame, p->u.replay.total_frame);
        POS(8);
        dbPutString(dbCameraMenu.menu, S(0x574), p->u.replay.blend, p->u.replay.blend_len);
        break;
    case 4:
        POS(1);
        dbPutString(dbCameraMenu.menu, "anim");
        POS(2);
        dbPutString(dbCameraMenu.menu, S(0x580), p->u.anim.frame);
        POS(3);
        dbPutString(dbCameraMenu.menu, S(0x58C), p->coll_param.eye.x);
        POS(4);
        dbPutString(dbCameraMenu.menu, S(0x598), p->coll_param.eye.y);
        POS(5);
        dbPutString(dbCameraMenu.menu, S(0x5A4), p->coll_param.eye.z);
        POS(6);
        dbPutString(dbCameraMenu.menu, S(0x5B0), p->coll_param.interest.x);
        POS(7);
        dbPutString(dbCameraMenu.menu, S(0x5BC), p->coll_param.interest.y);
        POS(8);
        dbPutString(dbCameraMenu.menu, S(0x5C8), p->coll_param.interest.z);
        POS(9);
        dbPutString(dbCameraMenu.menu, S(0x5D4), p->coll_param.up.x);
        POS(10);
        dbPutString(dbCameraMenu.menu, S(0x5E0), p->coll_param.up.y);
        POS(11);
        dbPutString(dbCameraMenu.menu, S(0x5EC), p->coll_param.up.z);
        POS(12);
        dbPutString(dbCameraMenu.menu, S(0x5F8), p->coll_param.fov);
        break;
    case 5:
        POS(1);
        dbPutString(dbCameraMenu.menu, "jump");
        break;
    case 9:
        POS(1);
        dbPutString(dbCameraMenu.menu, "rail");
        POS(2);
        dbPutString(dbCameraMenu.menu, "id  %d", p->u.k9.id);
        POS(3);
        dbPutString(dbCameraMenu.menu, "ang %f", 57.29578f * p->u.k9.angle);
        break;
    case 6:
        POS(1);
        dbPutString(dbCameraMenu.menu, "walk");
        POS(2);
        dbPutString(dbCameraMenu.menu, S(0x604), PSVECMag(&p->u.k6.anchor_ofs));
        POS(3);
        dbPutString(dbCameraMenu.menu, S(0x610), p->u.k6.anchor_v_ofs);
        POS(4);
        dbPutString(dbCameraMenu.menu, S(0x61C), PSVECMag(&p->node->hist[p->node->tail]));
        POS(5);
        dbPutString(dbCameraMenu.menu, S(0x628), PSVECMag(&p->node->pos_delta));
        POS(13);
        dbPutString(dbCameraMenu.menu, S(0x634), YN(node->airborne, "F"), YN(node->falling, "A"),
                       YN(node->jumping, "J"), YN(node->landing, "L"),
                       YN(node->charging, "P"), YN(node->on_rough, "R"),
                       YN(node->jump_cam_zone, "1"), YN(node->second_jump_cam_zone, "2"),
                       YN(node->on_rail, "T"), YN(node->in_gondola, "W"),
                       YN(node->in_cannon, "C"));
        break;
    default:
        POS(1);
        dbPutString(dbCameraMenu.menu, "other");
        break;
    }
    return x + 11;
}

s32 dbCameraPrintBlend(CmBlend* item, s32 x) {
    dbSetCursor(dbCameraMenu.menu, x, 1);
    dbPutString(dbCameraMenu.menu, " ->");
    switch (item->state) {
    case 0:
        dbSetCursor(dbCameraMenu.menu, x, 2);
        dbPutString(dbCameraMenu.menu, "none");
        break;
    case 1:
        dbSetCursor(dbCameraMenu.menu, x, 2);
        dbPutString(dbCameraMenu.menu, "frame");
        dbSetCursor(dbCameraMenu.menu, x, 3);
        dbPutString(dbCameraMenu.menu, "%d", item->steps - item->step);
        break;
    case 2:
        dbSetCursor(dbCameraMenu.menu, x, 2);
        dbPutString(dbCameraMenu.menu, "rate");
        dbSetCursor(dbCameraMenu.menu, x, 3);
        dbPutString(dbCameraMenu.menu, "%f", item->ease.t);
        break;
    case 4:
        dbSetCursor(dbCameraMenu.menu, x, 2);
        dbPutString(dbCameraMenu.menu, "helmite");
        break;
    case 5:
        dbSetCursor(dbCameraMenu.menu, x, 2);
        dbPutString(dbCameraMenu.menu, "spd");
        dbSetCursor(dbCameraMenu.menu, x, 3);
        dbPutString(dbCameraMenu.menu, "%f", item->ease.rate);
        break;
    case 6:
        dbSetCursor(dbCameraMenu.menu, x, 2);
        dbPutString(dbCameraMenu.menu, "stop");
        dbSetCursor(dbCameraMenu.menu, x, 3);
        dbPutString(dbCameraMenu.menu, "e%f", item->split.eye);
        dbSetCursor(dbCameraMenu.menu, x, 4);
        dbPutString(dbCameraMenu.menu, "a%f", item->split.interest);
        dbSetCursor(dbCameraMenu.menu, x, 5);
        dbPutString(dbCameraMenu.menu, "u%f", item->split.up);
        dbSetCursor(dbCameraMenu.menu, x, 6);
        dbPutString(dbCameraMenu.menu, "f%f", item->split.fov);
        break;
    case 7:
        dbSetCursor(dbCameraMenu.menu, x, 2);
        dbPutString(dbCameraMenu.menu, "merge");
        break;
    }
    return x + 6;
}

typedef s32 (*ModeFn)(s32, s32, s32, f32, f32);

ModeEntry dbCameraEditRowTable[25] = {
    { NULL, 0 },
    { (ModeFn)dbCameraEditMode, 0 },
    { (ModeFn)dbCameraEditNo, 1 },
    { (ModeFn)dbCameraEditRange0, 1 },
    { (ModeFn)dbCameraEditRange0Path, 2 },
    { (ModeFn)dbCameraEditRange1, 1 },
    { (ModeFn)dbCameraEditRange1Path, 3 },
    { (ModeFn)dbCameraEditRadius, 2 },
    { (ModeFn)dbCameraEditMove, 1 },
    { (ModeFn)dbCameraEditSpeed, 1 },
    { (ModeFn)dbCameraEditCam0, 4 },
    { (ModeFn)dbCameraEditCam1, 5 },
    { (ModeFn)dbCameraEditFollow, 1 },
    { (ModeFn)dbCameraEditZoom, 1 },
    { (ModeFn)dbCameraEditMaxDist, 1 },
    { (ModeFn)dbCameraEditCamDist, 1 },
    { (ModeFn)dbCameraEditLimitUp, 1 },
    { (ModeFn)dbCameraEditLimitDown, 1 },
    { (ModeFn)dbCameraEditLimitLeft, 1 },
    { (ModeFn)dbCameraEditLimitRight, 1 },
    { (ModeFn)dbCameraEditTimeout, 1 },
    { (ModeFn)dbCameraEditProb, 1 },
    { (ModeFn)dbCameraEditProgram, 1 },
    { NULL, 0 },
    { NULL, 0 },
};

/* aligned(8) (not 32): the target object's .data is sh_addralign 8. With aligned(32) mwcc emits the whole .data with
 * align 32. dbCameraEditRowTable ends at .data+0x75C, so 8-alignment still emits the same 4 zero pad bytes and
 * dbCameraCardIconImage stays at .data+0x760. */
u8 dbCameraCardIconImage[0x1000] __attribute__((aligned(8))) = {
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x77,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x08, 0x77, 0x08, 0x77, 0x08, 0x77,
    0x08, 0x77, 0x07, 0x88, 0x06, 0x89, 0x06, 0x89, 0x05, 0x89, 0x92, 0x9C, 0x8E, 0xFE, 0x8F, 0x3E,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x77, 0x08, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x06, 0x89, 0x07, 0x88, 0x08, 0x77, 0x08, 0x77, 0x93, 0x7E, 0x9B, 0x3B, 0xA2, 0xB7, 0x07, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88,
    0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0xB1, 0x8C,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x77, 0xA6, 0x13, 0x08, 0x88, 0x08, 0x77, 0x05, 0x78, 0x86, 0x5C,
    0x07, 0x66, 0x07, 0x88, 0x8E, 0x7B, 0xAF, 0x3F, 0x8C, 0x63, 0xBE, 0x53, 0xF3, 0xFF, 0xFF, 0xFF,
    0x82, 0x9D, 0x82, 0xFF, 0x83, 0x3F, 0x87, 0x7F, 0x82, 0xBF, 0x87, 0x1F, 0x8B, 0x5F, 0x8F, 0x7F,
    0xBB, 0x7F, 0xD3, 0xBF, 0xDB, 0xDF, 0xDB, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0x8B, 0xBF, 0x8B, 0xBF, 0x87, 0x9F, 0x96, 0xDA, 0x8B, 0x9F, 0x8B, 0xBF, 0x8F, 0xDF, 0x83, 0x5F,
    0xDB, 0xFF, 0xC3, 0xBE, 0x8E, 0x75, 0x8B, 0x5E, 0xF7, 0x7B, 0xAD, 0x4A, 0x88, 0x21, 0xA9, 0xCF,
    0x07, 0x78, 0x08, 0x77, 0x07, 0x77, 0x07, 0x77, 0xA6, 0x56, 0x08, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x8A, 0xDD, 0x06, 0x78, 0x08, 0x77, 0x07, 0x77, 0xBB, 0x9F, 0xBA, 0x75, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88,
    0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0xA9, 0x29, 0x07, 0x77, 0x07, 0x77, 0xD6, 0xF7, 0xBE, 0x73,
    0x07, 0x77, 0x08, 0x88, 0xDF, 0xBD, 0xEF, 0xFF, 0x07, 0x77, 0xC6, 0x95, 0xDB, 0xFF, 0xE7, 0xFF,
    0x80, 0x00, 0x90, 0x84,
    0xE7, 0x18, 0xFF, 0xFF, 0xA5, 0x6B, 0x84, 0x21, 0x94, 0xA5, 0xEB, 0x5A, 0xF3, 0xFF, 0xAD, 0xAD,
    0x80, 0x00, 0xCA, 0x52, 0xF7, 0xFF, 0xB1, 0xAD, 0x80, 0x00, 0xC6, 0x31, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xEB, 0x5A, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xDE, 0xA5, 0x08, 0xFF, 0xFF, 0xFF, 0xFF,
    0xE7, 0x39, 0x84, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xEB, 0x5A, 0xA5, 0x29, 0x9C, 0xC6, 0x80, 0x00,
    0x84, 0x21, 0x98, 0xA5, 0x88, 0x21, 0x9C, 0xE7, 0xB9, 0xAD, 0xCA, 0x31, 0x90, 0x84, 0xEF, 0x7B,
    0xFF, 0xFF, 0xFF, 0xFF, 0x88, 0x42, 0xE7, 0x39, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xBD,
    0xD2, 0x94, 0x07, 0x77, 0xF7, 0xBD, 0xFF, 0xFF, 0xF7, 0xBD, 0xCA, 0x52, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xEB, 0x5A, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0xCE, 0x73, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x77, 0x08, 0x88, 0x07, 0x77, 0x08, 0x77, 0x07, 0x78, 0x07, 0x77, 0xC6, 0xB6,
    0xCF, 0x9E, 0xDB, 0xFF, 0x07, 0x77, 0xC6, 0x95, 0xCF, 0x7D, 0xCF, 0x9D, 0x08, 0x77, 0xC2, 0x31,
    0xCF, 0x5B, 0xCF, 0x7C, 0x07, 0x88, 0x07, 0x89, 0xBE, 0xD8, 0xCF, 0x7D, 0xDF, 0xDE, 0xCE, 0xB5,
    0xAD, 0x8C, 0xC2, 0x10, 0xD7, 0xBE, 0xB1, 0xEF, 0x8C, 0x63, 0xB5, 0xEF, 0xCF, 0x7D, 0x9D, 0x6B,
    0x80, 0x00, 0xAD, 0xEF, 0xCF, 0x7D, 0xC2, 0xF8, 0x90, 0xC6, 0xBA, 0x74, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFB, 0xDE, 0xFB, 0xDE, 0xF3, 0xFF, 0xFB, 0xFF, 0xE3, 0x39, 0xA9, 0x4A, 0xE3, 0xFF, 0xEB, 0xFF,
    0xD7, 0x5A, 0x84, 0x21, 0xD7, 0xBF, 0xD7, 0xDF, 0xDB, 0xDF, 0xAE, 0x10, 0x94, 0xA5, 0xD6, 0xB5,
    0xFF, 0xFF, 0xFF, 0xFF, 0x84, 0x21, 0xDA, 0xD6, 0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0xD2, 0xD6,
    0xF7, 0xFF, 0xF3, 0xFF, 0x99, 0x08, 0xD3, 0x7C, 0xE3, 0xFF, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xFF, 0xF7, 0xFF, 0xF3, 0xFF, 0xEF, 0xFF,
    0xEB, 0xFF, 0xE3, 0xBE, 0xDF, 0xFF, 0xDF, 0xFF, 0xD7, 0xDF, 0xC6, 0x94, 0xD6, 0xB5, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0xCE, 0x94, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x08, 0x77, 0x08, 0x77, 0x08, 0x77, 0x08, 0x77, 0x07, 0x88, 0x07, 0x99, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x88, 0x08, 0x77, 0x08, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x77,
    0x07, 0x88, 0xAB, 0x1A, 0x08, 0x88, 0x07, 0x77, 0xA2, 0xBB, 0x9F, 0xBF, 0x08, 0x88, 0x07, 0x78,
    0x92, 0x7B, 0x9B, 0x1F, 0x08, 0x88, 0x07, 0x77, 0x9E, 0x15, 0x92, 0x59, 0xA3, 0x7E, 0xA3, 0x5E,
    0x9F, 0x5E, 0xB3, 0x5E, 0xA3, 0xFF, 0x9F, 0xDF, 0x9F, 0xBF, 0x9B, 0x7F, 0x9F, 0x7F, 0x9F, 0x7F,
    0x9B, 0x1F, 0x92, 0xFF, 0x96, 0x9C, 0x96, 0xBC, 0x92, 0x7A, 0xAA, 0xFD, 0xCB, 0x7D, 0xCF, 0xBE,
    0xCF, 0x9E, 0xCF, 0x9D, 0xB2, 0x98, 0xC9, 0xCF, 0xCE, 0x95, 0xCE, 0xF8, 0xAA, 0x57, 0xC8, 0xE6,
    0xCC, 0xA5, 0xCC, 0x64, 0xDF, 0xDF, 0xF3, 0xFF, 0xF3, 0x9C, 0xDE, 0x0B, 0xCB, 0x7D, 0xCB, 0x9D,
    0xCF, 0x9E, 0xD3, 0xBF, 0xCE, 0xF9, 0xCE, 0xD9, 0xCE, 0xD9, 0xCF, 0x1A, 0xD8, 0xA3, 0xE5, 0x23,
    0xED, 0xC3, 0xE4, 0xE6, 0xEA, 0x00, 0xFF, 0x80, 0xFF, 0xA1, 0xF2, 0x61, 0xCF, 0xBE, 0xD3, 0xBF,
    0xCF, 0xBE, 0xCF, 0xBF, 0xD2, 0xF9, 0xD2, 0xF8, 0xD2, 0xF8, 0xD6, 0xB7, 0xE8, 0x85, 0xE8, 0x84,
    0xEC, 0x84, 0xEC, 0x63, 0xF6, 0xB2, 0xF6, 0xF7, 0xFB, 0x39, 0xFF, 0x9C, 0xCF, 0xBF, 0xCB, 0x5B,
    0xC6, 0x73, 0x07, 0x77, 0xD9, 0xF0, 0xD8, 0x84, 0xC5, 0x29, 0x06, 0x78, 0xE8, 0x84, 0xF5, 0x8C,
    0xE6, 0xD6, 0xB6, 0x75, 0xFF, 0xDE, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0xBE, 0x06, 0x89, 0xAB, 0x1A,
    0xA7, 0xBD, 0xAB, 0xDE, 0x9A, 0x9C, 0x9B, 0x7F, 0xA3, 0xFF, 0xA7, 0xFF, 0x8E, 0x38, 0x9A, 0xDD,
    0x9F, 0x5F, 0xA3, 0xDF, 0xA2, 0x57, 0x8E, 0x17, 0x96, 0x7B, 0x96, 0xDD, 0xAF, 0xBD, 0xB3, 0x18,
    0x07, 0x88, 0x08, 0x88, 0xAF, 0xFF, 0xA7, 0xFF, 0xAF, 0x39, 0x08, 0x88, 0xA7, 0xFF, 0xA3, 0xFF,
    0xA7, 0xBD, 0x07, 0x88, 0x9B, 0x1F, 0x97, 0x3F, 0xA6, 0xDA, 0x08, 0x88, 0x08, 0x88, 0x08, 0x77,
    0x07, 0x78, 0xA2, 0x13, 0x08, 0x88, 0x07, 0x77, 0x08, 0x77, 0x08, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x9A, 0x15, 0x95, 0xF5,
    0xAE, 0x98, 0xEB, 0xFF, 0x07, 0x78, 0xBA, 0x11, 0xDF, 0xDE, 0xF7, 0xFF, 0x08, 0x77, 0xCA, 0xB5,
    0xE3, 0xFF, 0xEF, 0xFF, 0x07, 0x77, 0xCB, 0x19, 0xDF, 0xFF, 0xEB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xEB, 0x13, 0xD1, 0xC0, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0x99, 0xCD, 0xE5, 0xFB, 0xFF, 0xFF, 0xFF,
    0xF7, 0xFF, 0xEB, 0xBC, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xFF, 0xF6, 0x80, 0xFF, 0xC9,
    0xFF, 0xEE, 0xFF, 0x60, 0xD5, 0xA0, 0xF3, 0x32, 0xF7, 0x0B, 0xEE, 0x40, 0xD2, 0x29, 0xE6, 0xF2,
    0xD5, 0xE4, 0xE6, 0xAE, 0xFB, 0xFF, 0xFB, 0xDE, 0xF7, 0xBC, 0xFF, 0xFF, 0xEE, 0xA6, 0xF7, 0x9A,
    0xFF, 0xFF, 0xFF, 0xFF, 0xE2, 0x45, 0xF7, 0xBB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xDD, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xBE, 0xAA, 0x78,
    0x8D, 0xF5, 0x92, 0x17, 0xFF, 0xFF, 0xF3, 0xDF, 0xBA, 0x54, 0xAD, 0xF1, 0xFF, 0xFF, 0xFF, 0xFF,
    0xE2, 0xF7, 0x07, 0x77, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0x7B, 0x07, 0x77, 0x96, 0x38, 0x9E, 0x57,
    0xBA, 0x11, 0x08, 0x87, 0x06, 0x78, 0x07, 0x77, 0x08, 0x77, 0x08, 0x88, 0x08, 0x77, 0x08, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0xCA, 0xF8,
    0xD7, 0xDF, 0xE3, 0xFF, 0x07, 0x77, 0xC6, 0xD6, 0xCF, 0x9D, 0xDB, 0xDF, 0x07, 0x77, 0xC2, 0x53,
    0xCB, 0x5C, 0xCF, 0x7D, 0x07, 0x77, 0x07, 0x77, 0xC6, 0xD6, 0xCF, 0x7D, 0xEF, 0xFF, 0xF7, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xE3, 0xFF, 0xEB, 0xFF, 0xF3, 0xFF, 0xFB, 0xFF, 0xD7, 0xDF, 0xE3, 0xFF,
    0xEB, 0xFF, 0xEF, 0xFF, 0xCF, 0x7D, 0xD3, 0xBE, 0xDB, 0xFF, 0xE3, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFB, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xE7, 0xFF, 0xEB, 0xFF, 0xF3, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xFF, 0xFB, 0xFF, 0xFB, 0xFF, 0xFB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xFF, 0xFB, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xF3, 0xBD, 0x08, 0x88, 0xFF, 0xFF, 0xFF, 0xFF, 0xE7, 0x7B, 0x07, 0x77, 0xFF, 0xFF, 0xF7, 0xFF,
    0xCE, 0xB5, 0x07, 0x77, 0xEF, 0xFF, 0xDB, 0x7B, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0xC6, 0xB6, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0xCB, 0x5C, 0xCF, 0x7D,
    0xCF, 0x7D, 0xD3, 0x9E, 0xC6, 0x94, 0xCB, 0x3A, 0xCB, 0x5C, 0xCF, 0x7D, 0x07, 0x77, 0x08, 0x88,
    0x08, 0x99, 0xC6, 0xB6, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0xD7, 0xDF, 0xDF, 0xFF,
    0xE3, 0xFF, 0xE7, 0xFF, 0xCF, 0x7D, 0xCF, 0x9D, 0xD3, 0x9E, 0xD3, 0xBE, 0xCB, 0x19, 0xCB, 0x3A,
    0xCB, 0x3B, 0xCB, 0x3B, 0x08, 0x88, 0x08, 0x99, 0xC6, 0x52, 0xC6, 0x52, 0xE7, 0xFF, 0xEB, 0xFF,
    0xEB, 0xFF, 0xEB, 0xFF, 0xD7, 0xDF, 0xD7, 0xDF, 0xD7, 0xDF, 0xD7, 0xDF, 0xCB, 0x3B, 0xCB, 0x3B,
    0xCB, 0x3A, 0xCB, 0x19, 0xC6, 0x52, 0xC6, 0x52, 0x08, 0x88, 0x08, 0x88, 0xEB, 0xFF, 0xEB, 0xFF,
    0xE7, 0xFF, 0xDF, 0xFF, 0xD7, 0xDF, 0xD3, 0xBE, 0xCF, 0x5B, 0xC6, 0xB6, 0xC6, 0xB6, 0xC2, 0x74,
    0x07, 0x88, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0xCF, 0x19, 0x07, 0x88,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x77, 0x08, 0x77, 0x07, 0x77, 0x08, 0x77, 0x08, 0x77, 0x9E, 0x36, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x08, 0x77, 0xB2, 0x33, 0xA6, 0x77, 0x9E, 0xB9, 0x9E, 0x37, 0x82, 0xDF,
    0x83, 0x3F, 0x87, 0x7F, 0x82, 0xBF, 0x82, 0xFF, 0x83, 0x3F, 0x8B, 0x7F, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0xA6, 0xB7, 0xAA, 0x95, 0x07, 0x88, 0x08, 0x77, 0x8B, 0xBF, 0x8B, 0xBF,
    0x97, 0x1C, 0xB6, 0x32, 0x8B, 0xBF, 0x8F, 0xBF, 0x87, 0xBF, 0x92, 0xFC, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0xBA, 0x11, 0x08, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88,
    0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x88, 0xAD, 0x6B, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0xA5, 0x4A, 0x08, 0x88, 0x08, 0x77,
    0x9D, 0xF4, 0x82, 0x7E, 0xA9, 0x4A, 0xB6, 0x11, 0xB2, 0xFD, 0xCF, 0x9F, 0x84, 0x21, 0xAD, 0x6B,
    0xFB, 0xDE, 0xFF, 0xFF, 0x80, 0x00, 0x84, 0x21, 0xD2, 0x73, 0xFF, 0xFF, 0x8A, 0xFF, 0x93, 0x3F,
    0x9B, 0x7F, 0x9B, 0x9F, 0xEB, 0xDF, 0xF3, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xDE, 0xF7, 0x9F, 0xBF, 0x9B, 0xFF,
    0x8F, 0x7E, 0x83, 0x9F, 0xF7, 0xFF, 0xBA, 0x95, 0x8D, 0x08, 0x8E, 0x98, 0xDA, 0xB5, 0x90, 0x42,
    0x88, 0x20, 0xA5, 0x29, 0x90, 0x63, 0x84, 0x21, 0x8C, 0x63, 0x98, 0xA5, 0xA2, 0x76, 0x08, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x93, 0x1E, 0x06, 0x88, 0x08, 0x77, 0x07, 0x77, 0xE3, 0xDF, 0xC2, 0xB7,
    0x07, 0x77, 0x07, 0x77, 0xFB, 0xDE, 0xFF, 0xFF, 0xDE, 0xF7, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0xCE, 0xD6, 0xD3, 0x39, 0x07, 0x77, 0x08, 0x88, 0xDF, 0xDF, 0xEF, 0xFF, 0x07, 0x77, 0xC6, 0xB5,
    0xDB, 0xDF, 0xE7, 0xFF, 0x07, 0x77, 0xC6, 0xD6, 0xCF, 0x9E, 0xDB, 0xFF, 0xB1, 0xEF, 0x94, 0xC6,
    0x8C, 0x63, 0xDA, 0xD6, 0xFF, 0xFF, 0xC6, 0x73, 0x80, 0x00, 0xCA, 0x52, 0xF3, 0xFF, 0xB5, 0xCE,
    0x8C, 0x63, 0xC6, 0x31, 0xDF, 0xDE, 0xD2, 0xD6, 0xB1, 0xAD, 0xBE, 0x10, 0xFF, 0xFF, 0xFF, 0xFF,
    0xEF, 0x7B, 0x90, 0x84, 0xFF, 0xFF, 0xFF, 0xFF, 0xE3, 0x18, 0x80, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xE7, 0x39, 0xB5, 0xAD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xDE, 0xFB, 0xDE, 0x8C, 0x42, 0xB1, 0x8C,
    0xE7, 0x39, 0xE7, 0x39, 0x94, 0xA5, 0xF7, 0xBD, 0xFF, 0xFF, 0xFF, 0xFF, 0x94, 0xA5, 0xE3, 0x18,
    0xFF, 0xFF, 0xFF, 0xFF, 0x9C, 0xE7, 0xD6, 0xB5, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xDE, 0xFF, 0xFF,
    0xFF, 0xFF, 0xD6, 0xB5, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0x9C, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0xCA, 0x52, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0xD6, 0xD6, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x08, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x08, 0x77, 0x07, 0x99, 0x08, 0x88, 0x08, 0x77, 0xB6, 0x75, 0xA3, 0x9E, 0x07, 0x77, 0xC6, 0x95,
    0xCF, 0x7D, 0xCF, 0x9D, 0x08, 0x77, 0xC2, 0x52, 0xCF, 0x5B, 0xCF, 0x7C, 0xB2, 0x96, 0xAA, 0xB9,
    0xBB, 0x3C, 0xCF, 0x7C, 0x9F, 0xDF, 0x9B, 0xBF, 0xA3, 0xBF, 0xB3, 0x7E, 0xDB, 0xFF, 0xA5, 0x8C,
    0x84, 0x21, 0xB5, 0xEF, 0xD3, 0xBF, 0xA5, 0xAE, 0x80, 0x00, 0xB6, 0x31, 0xCF, 0x7D, 0xBE, 0xB7,
    0x8C, 0xA5, 0xBE, 0xD7, 0xCB, 0x7D, 0xCF, 0x9E, 0xCB, 0x7C, 0xCF, 0x7D, 0xF3, 0xFF, 0xFB, 0xFF,
    0xE3, 0x39, 0xA1, 0x08, 0xE7, 0xFF, 0xEB, 0xFF, 0xDB, 0x5A, 0x88, 0x42, 0xD7, 0xDF, 0xDB, 0xDF,
    0xDB, 0xDF, 0xA9, 0xAD, 0xCF, 0x7D, 0xCF, 0x7D, 0xCF, 0x9E, 0xD3, 0xBE, 0x80, 0x00, 0xD6, 0xB5,
    0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0xD6, 0xF7, 0xFB, 0xFF, 0xF3, 0xFF, 0x99, 0x08, 0xD7, 0x7B,
    0xE7, 0xFF, 0xE3, 0xFF, 0xCF, 0x9D, 0xD3, 0xBF, 0xD3, 0xBF, 0xD3, 0xBF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFB, 0xFF, 0xF3, 0xFF, 0xF3, 0xFF, 0xEF, 0xFF, 0xE3, 0xDE, 0xE3, 0xFF, 0xE3, 0xFF,
    0xDF, 0xFF, 0xCA, 0xB6, 0xD3, 0xDF, 0xCF, 0xBE, 0xC6, 0xF7, 0x07, 0x77, 0xCE, 0xB5, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x77, 0x08, 0x77, 0x08, 0x77, 0x07, 0x77, 0x06, 0x9A,
    0xB2, 0xF7, 0xB3, 0x39, 0xAA, 0x77, 0x9F, 0x7F, 0xA3, 0xFF, 0xA7, 0xFF, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x08, 0x77, 0x08, 0x77, 0x07, 0x77, 0x08, 0x88, 0xB6, 0xF7, 0x07, 0x99,
    0x08, 0x77, 0x08, 0x88, 0xAB, 0xFF, 0xAB, 0xDE, 0xBA, 0x73, 0x08, 0x77, 0x08, 0x88, 0xB9, 0xF0,
    0x9A, 0xDC, 0x9F, 0x9F, 0x08, 0x88, 0xB9, 0xF0, 0x92, 0x38, 0x96, 0xDD, 0x08, 0x88, 0x08, 0x77,
    0xAA, 0x13, 0x92, 0x37, 0x08, 0x88, 0x08, 0x77, 0x07, 0x77, 0xAD, 0xF2, 0xA3, 0xDF, 0x9F, 0x9F,
    0x9F, 0x7F, 0x9B, 0x5F, 0x9B, 0x1F, 0x9A, 0xFE, 0x9A, 0xDE, 0x92, 0xDE, 0x92, 0x59, 0x92, 0x59,
    0x8E, 0x38, 0x96, 0x59, 0x9D, 0xF4, 0x99, 0xF4, 0x9E, 0x14, 0xD3, 0x7D, 0xB2, 0xDB, 0xCE, 0xB6,
    0xCF, 0x1A, 0xCF, 0x3B, 0x9D, 0xF5, 0xC4, 0x84, 0xC8, 0xA6, 0xCC, 0xE6, 0xC3, 0x3B, 0xE7, 0x5A,
    0xDA, 0x2D, 0xD9, 0x80, 0xFB, 0xFF, 0xFF, 0xFF, 0xE6, 0xD0, 0xD1, 0xA0, 0xCB, 0x5C, 0xCB, 0x3C,
    0xCF, 0x3C, 0xCF, 0x5C, 0xDD, 0xE8, 0xE6, 0x88, 0xE6, 0x48, 0xE9, 0xA8, 0xF6, 0xA0, 0xEE, 0xA0,
    0xF3, 0x21, 0xF2, 0xA0, 0xF2, 0x60, 0xF6, 0xE8, 0xFB, 0xA4, 0xFF, 0x81, 0xCF, 0x7C, 0xD3, 0x3B,
    0xD3, 0x3B, 0xD3, 0x19, 0xE4, 0xE7, 0xE4, 0x84, 0xE4, 0x84, 0xE8, 0xA5, 0xED, 0x42, 0xE9, 0xAC,
    0xF2, 0x31, 0xFA, 0xB5, 0xF2, 0x80, 0xF3, 0x77, 0xFF, 0xFF, 0xFF, 0xFF, 0xD2, 0xD7, 0xD5, 0x4B,
    0xC9, 0x4A, 0xAE, 0x11, 0xE8, 0x84, 0xE8, 0x42, 0xDA, 0x51, 0xAE, 0x13, 0xFB, 0x39, 0xFB, 0x7B,
    0xFF, 0xFF, 0xE7, 0x7C, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x92, 0x9C, 0x9B, 0x1F,
    0x9F, 0xBF, 0xA7, 0xFF, 0x8E, 0x16, 0x96, 0x7B, 0x9A, 0xFE, 0x9F, 0x7F, 0xA2, 0x57, 0x8E, 0x16,
    0x92, 0x38, 0x96, 0x7B, 0xE7, 0x9D, 0xA6, 0x35, 0x95, 0xF4, 0x92, 0x16, 0xAB, 0xFF, 0xA7, 0xFF,
    0xAB, 0x9C, 0x07, 0x88, 0x9F, 0xBF, 0x9F, 0xDF, 0xA3, 0x7D, 0x07, 0x88, 0x96, 0xBD, 0x96, 0xDE,
    0xAA, 0x78, 0x08, 0x77, 0x9A, 0x15, 0xA6, 0x13, 0x07, 0x78, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x08, 0x77, 0x08, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x08, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x78, 0x07, 0x77,
    0xD7, 0x39, 0xF7, 0xFF, 0x07, 0x77, 0xC6, 0x52, 0xE3, 0xFF, 0xF3, 0xFF, 0x07, 0x77, 0xCA, 0xF8,
    0xDF, 0xFF, 0xEF, 0xFF, 0x07, 0x77, 0xCA, 0xF9, 0xDB, 0xFF, 0xE7, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xF3, 0x78, 0xCD, 0xC4, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xEB, 0x9B, 0xF7, 0xFF, 0xFF, 0xFF,
    0xF7, 0xFF, 0xF3, 0xFF, 0xF3, 0xFF, 0xFB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xD1, 0x80, 0xF3, 0x32,
    0xEA, 0x62, 0xE6, 0x00, 0xD6, 0x4A, 0xE2, 0xAE, 0xD6, 0x07, 0xDE, 0x6B, 0xF7, 0xFF, 0xF7, 0xDC,
    0xFB, 0xDE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE2, 0x22, 0xF7, 0x9A,
    0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xBC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE7, 0x5A,
    0xBA, 0x10, 0xB5, 0xF1, 0xFF, 0xFF, 0xFF, 0xFF, 0xD6, 0xB5, 0x07, 0x77, 0xFF, 0xFF, 0xFF, 0xFF,
    0xEB, 0x5A, 0x07, 0x77, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0x9C, 0x07, 0x88, 0x07, 0x78, 0x08, 0x77,
    0x08, 0x77, 0x08, 0x88, 0x08, 0x77, 0x08, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0xC6, 0xF8,
    0xD3, 0xBE, 0xDF, 0xFF, 0x07, 0x77, 0xC6, 0xB6, 0xCF, 0x7D, 0xD7, 0xBF, 0x07, 0x77, 0xC2, 0x31,
    0xCB, 0x3B, 0xCF, 0x7D, 0x07, 0x77, 0x07, 0x77, 0xC6, 0x95, 0xCF, 0x7D, 0xEB, 0xFF, 0xF3, 0xFF,
    0xFB, 0xFF, 0xFF, 0xFF, 0xE3, 0xFF, 0xE7, 0xFF, 0xEF, 0xFF, 0xF7, 0xFF, 0xD7, 0xBF, 0xDF, 0xFF,
    0xE7, 0xFF, 0xEB, 0xFF, 0xCF, 0x7D, 0xD3, 0x9E, 0xD7, 0xDF, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFF, 0xF7, 0xFF,
    0xFB, 0xFF, 0xFF, 0xFF, 0xE7, 0xFF, 0xEB, 0xFF, 0xEF, 0xFF, 0xF3, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xFB, 0xFF, 0xFB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF3, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xEF, 0x7B, 0x07, 0x77, 0xFF, 0xFF, 0xFF, 0xFF, 0xDA, 0xF7, 0x07, 0x77, 0xFB, 0xFF, 0xF3, 0xFF,
    0xC6, 0x52, 0x07, 0x77, 0xEB, 0xFF, 0xD3, 0x18, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0xC6, 0xB6, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0xCF, 0x7C, 0xCF, 0x7D,
    0xCF, 0x7D, 0xD3, 0x9D, 0xC6, 0x74, 0xCA, 0xF8, 0xCB, 0x5B, 0xCF, 0x7D, 0x07, 0x77, 0x07, 0x77,
    0x08, 0x89, 0xC6, 0x95, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0xD7, 0xBF, 0xDB, 0xFF,
    0xDF, 0xFF, 0xE3, 0xFF, 0xCF, 0x7D, 0xCF, 0x9D, 0xCF, 0x9E, 0xD3, 0xBE, 0xCA, 0xF8, 0xCB, 0x19,
    0xCB, 0x3A, 0xCB, 0x3B, 0x08, 0x88, 0x08, 0x88, 0x08, 0x99, 0xC6, 0x52, 0xE7, 0xFF, 0xE7, 0xFF,
    0xE7, 0xFF, 0xEB, 0xFF, 0xD3, 0xBE, 0xD7, 0xBF, 0xD7, 0xBF, 0xD7, 0xDF, 0xCB, 0x3B, 0xCB, 0x3B,
    0xCB, 0x3A, 0xC6, 0xF8, 0xC6, 0x52, 0x08, 0x89, 0x08, 0x88, 0x08, 0x88, 0xE7, 0xFF, 0xE7, 0xFF,
    0xE3, 0xFF, 0xDB, 0xFF, 0xD3, 0xBF, 0xD3, 0x9D, 0xCB, 0x3A, 0xC2, 0x74, 0xC6, 0x95, 0x08, 0x99,
    0x07, 0x88, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0xCF, 0x19, 0x07, 0x88,
    0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77, 0x07, 0x77, 0x08, 0x88, 0x07, 0x77, 0x07, 0x77,
    0x07, 0x77, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88, 0x08, 0x88,
};
/* The debug camera's memory-card save description (game/lbmemcard.h McIcon / McEntry / McDesc): one 0x9C04-byte region
 * (dbCameraInitTables allocates its buffer into entries[0].data; dbCameraInitCard clears it) and the "DummyComment" /
 * "DummyFileName" file that dbCameraCardSave / dbCameraCardLoad copy (from .data + 0x17D4) for the gcpmemcard requests. */
McIcon dbCameraCardIcon = {
    0, 0, { 2, 2 }, { 3, 3 }, { 0 }, NULL, dbCameraCardIconImage, 0, 0x1000, 0, 0,
};
McEntry dbCameraCardEntries[2] = {
    { 0x9C04, 0, NULL, 0, 0, { 0 }, { 0 } },
    { 0, 3, NULL, 0, 0, { 0 }, { 0 } },
};
McDesc dbCameraCardDesc = { "DummyComment", "", "DummyFileName", dbCameraCardEntries, &dbCameraCardIcon };

void dbCameraSetParam(s32 idx, Vec3* eye, Vec3* interest, Vec3* up, f32* fov) {
    Vec3 u = *up;

    if (dbCameraSlots[idx].state == 1) {
        if (interest != NULL) {
            dbCameraSlots[idx].p.interest = *interest;
        }
        if (eye != NULL) {
            dbCameraSlots[idx].p.eye = *eye;
        }
        if (up != NULL) {
            dbCameraSlots[idx].p.up = u;
        }
        if (fov != NULL) {
            dbCameraSlots[idx].p.fov = *fov;
        }
    }
}

void dbCameraLookAt(Vec3* eye, Vec3* interest, Vec3* up) {
    Vec3 u = *up;

    if (dbCameraSlots[0].state == 1) {
        if (interest != NULL) {
            dbCameraSlots[0].p.interest = *interest;
        }
        if (eye != NULL) {
            dbCameraSlots[0].p.eye = *eye;
        }
        if (up != NULL) {
            dbCameraSlots[0].p.up = u;
        }
    }
}

void dbCameraReplay1(s32 camera) {
    camSwitchToReplay(camera, camGetPlayerByNumber(camera), camGetPlayerByNumber(camera), 1);
    camClearBlendByNumber(camera);
}

void dbCameraReplayDemo(s32 camera) {
    camSwitchToReplay(camera, 5, camGetPlayerByNumber(camera), 0x1E);
    camClearBlendByNumber(camera);
}

void dbCameraReplayAll(s32 camera) {
    camSwitchToReplay(camera, 5, camGetPlayerByNumber(camera), 2);
    camClearBlendByNumber(camera);
}

void dbCameraReplaySpec(void) {
    s32 i;

    for (i = 0; i < 32; i++) {
        if (GetData(i) != NULL) {
            camSetRenderCamera(i, -1);
            camSetFullScreenView(i);
        }
    }
    gmSetReplay(1);
    ifHideAllPlayerPanels();
    ifCreateReplayUi();
    camCreateReplayInView(-1, 0, 0, 1);
}

void dbCameraReplaySpec2(void) {
    s32 i;

    for (i = 0; i < 32; i++) {
        if (GetData(i) != NULL) {
            camSetRenderCamera(i, -1);
            camSetHalfScreenView(i, 0);
        }
    }
    ifHideAllPlayerPanels();
    camCreateReplayInView(0, 0, 0, 1);
}

void dbCameraEditReplay(s32 camera, s32 port) {
    s32 i;

    if (port == -1) {
        return;
    }
    dbCameraMenu.camera = port;
    dbCameraMenu.editMode = 1;
    if (dbCameraMenu.menu != NULL) {
        dbCameraMenu.menu->flags |= 0x40;
        dbCameraMenu.menu->flags |= 0x80;
    }
    if (dbCameraMenu.edit != NULL) {
        dbCameraMenu.edit->flags &= ~0x40;
        dbCameraMenu.edit->flags &= ~0x80;
    }
    dbCameraData.row = 1;
    dbCameraData.windows_hidden = 0;
    dbCameraData.timer = 0;
    dbCameraData.mode = 1;
    dbCameraData.memcard_step = 0;
    dbCameraData.err = 0;
    dbCameraData.cardState = 0;
    dbCameraData.cardChan = 0;
    dbCameraData.conv_course = -1;
    dbCameraData.var_region_on = 0;
    dbCameraData.dist = 0.0f;
    dbCameraData.fovOffset = 0.0f;
    dbCameraData.angleUp = 0.0f;
    dbCameraData.angleDown = 0.0f;
    dbCameraData.angleLeft = 0.0f;
    dbCameraData.angleRight = 0.0f;
    dbCameraInitTables();
    for (i = 0; i < 256; i++) {
        if (dbCameraBlockTable[i].block != NULL) {
            break;
        }
    }
    if (i == 256) {
        dbCameraData.cur = -1;
        dbCameraResetBlock(&dbCameraEditBlock);
    } else {
        dbCameraData.cur = i;
        dbCameraEditBlock = *dbCameraBlockTable[i].block;
    }
    ifHideAllPlayerPanels();
}

void dbCameraInitCard(void) {
    dbCameraCardBuffer = 0;
    dbCameraCardEntries[0].data = NULL;
}

void dbCameraInitTables(void) {
    CmRegion* base;
    s32 n;
    s32 i;
    s32 count;
    f32 one;
    HSD_Spline* sp;
    CoursePos res;
    Vec3 pos;

    if (dbCameraBlockTable == NULL) {
        dbCameraBlockTable = HSD_Alloc(0x800);
    }
    if (dbCameraSplineRanges == NULL) {
        dbCameraSplineRanges = HSD_Alloc(0xC00);
    }
    if (dbCameraCardDescs == NULL) {
        dbCameraCardDescs = HSD_Alloc(0xB60);
    }
    if (dbCameraCardBuffer == NULL) {
        dbCameraCardBuffer = HSD_Alloc(0x9C04);
        dbCameraCardEntries[0].data = dbCameraCardBuffer;
    }
    base = camReplayGetRegions();
    n = camReplayGetRegionNum();
    for (i = 0; i < n; i++) {
        dbCameraBlockTable[i].block = &base[i];
        dbCameraBlockTable[i].fromData = 1;
        dbCameraBlockTable[i].block->flags |= 0x1000000;
    }
    for (; i < 256; i++) {
        dbCameraBlockTable[i].block = NULL;
        dbCameraBlockTable[i].fromData = 0;
    }
    count = grGetConnectSplineNum();
    one = 1.0f;
    for (i = 0; i < count; i++) {
        sp = grGetConnectSpline(i);
        if (sp == NULL) {
            __assert("dbcamera.c", 0xAFC, "sp");
        }
        dbCameraSplineRanges[i].id = i;
        splArcLengthPoint(&pos, sp, 0.0f);
        grFindNearestCoursePosition(&pos, &res);
        dbCameraSplineRanges[i].start = res.rate;
        splArcLengthPoint(&pos, sp, 1.0f);
        grFindNearestCoursePosition(&pos, &res);
        dbCameraSplineRanges[i].end = res.rate;
        if (dbCameraSplineRanges[i].end <= dbCameraSplineRanges[i].start) {
            dbCameraSplineRanges[i].end += 1.0f;
        }
        if (dbCameraSplineRanges[i].end > one) {
            dbCameraSplineRanges[i].start = one;
        }
    }
}

void dbCameraResetBlock(void* p) {
    CmRegion* arg0 = p;
    *arg0 = dbCameraDefaultBlock;
    if (grGetConnectSplineNum() <= 1) {
        arg0->flags |= 3;
    }
}

void dbCameraInitData(void) {

    HSD_ObjAllocInit(&dbCameraData.alloc, 0x9C, 4);
    dbCameraData.pickMode = 0;
    dbCameraData.pos.id = -1;
    dbCameraData.pos.t = 0.0f;
    dbCameraData.pos.rate = 0.0f;
    dbCameraData.var_saved_eye_valid = 0;
    dbCameraData.var_all_regions = 1;

    dbCameraData.windows_hidden = 1;
}

static inline s32 NextBlk(s32 cur) {
    s32 i;
    DbCameraEntry* t;
    for (i = cur + 1; i < 256; i++) {
        if (dbCameraBlockTable[i].block != NULL) {
            break;
        }
    }
    t = dbCameraBlockTable;
    if (i == 256) {
        for (i = 0; i < 256; i++) {
            if (t[i].block != NULL) {
                break;
            }
        }
    }
    return (i == 256) ? -1 : i;
}
s32 dbCameraEditMode(s32 btn, s32 trig, s32 rep) {
    s32 i;
    s32 idx;
    s32 cur;
    DbCameraEntry* t;
    s32 ret = 0;

    if ((btn & 0xC0100) && dbCameraConfirmSave(btn, trig, rep) != 0) {
        return 0;
    }
    if (trig & 0x40000) {
        if (--dbCameraData.mode < 0) {
            dbCameraData.mode = 8;
        }
        ret = 1;
    } else if (trig & 0x80000) {
        if (++dbCameraData.mode >= 9) {
            dbCameraData.mode = 0;
        }
        ret = 1;
    } else if (rep & 0x100) {
        switch (dbCameraData.mode) {
        case 0:
            dbCameraMenu.editMode = 0;
            if (dbCameraMenu.menu != NULL) {
                dbCameraMenu.menu->flags &= ~0x40;
                dbCameraMenu.menu->flags &= ~0x80;
            }
            if (dbCameraMenu.edit != NULL) {
                dbCameraMenu.edit->flags |= 0x40;
                dbCameraMenu.edit->flags |= 0x80;
            }
            break;
        case 1:
            idx = -1;
            for (i = 0; i < 256; i++) {
                if (dbCameraBlockTable[i].block != NULL) {
                    idx = i + 1;
                }
            }
            if (idx != -1 && idx < 256) {
                i = idx;
            } else {
                for (i = 0; i < 256; i++) {
                    if (dbCameraBlockTable[i].block == NULL) {
                        break;
                    }
                }
            }
            if (i < 256) {
                dbCameraData.cur = i;
                dbCameraResetBlock(&dbCameraEditBlock);
            } else {
                dbCameraData.err = 7;
                dbCameraData.errTimer = 1200;
            }
            break;
        case 2:
            cur = dbCameraData.cur;
            if (cur != -1 && dbCameraBlockTable[cur].block != NULL) {
                if (dbCameraBlockTable[cur].fromData == 0) {
                    HSD_ObjFree(&dbCameraData.alloc, dbCameraBlockTable[cur].block);
                }
                dbCameraBlockTable[cur].block = NULL;
                dbCameraBlockTable[cur].fromData = 0;
            }
            idx = NextBlk(cur);
            if (idx == -1) {
                dbCameraData.cur = -1;
            } else {
                dbCameraData.cur = idx;
                dbCameraEditBlock = *dbCameraBlockTable[idx].block;
            }
            break;
        case 3:
            dbCameraSortBlocks();
            if (dbCameraBlockTable[0].block != NULL) {
                dbCameraData.cur = 0;
                dbCameraEditBlock = *dbCameraBlockTable[dbCameraData.cur].block;
            } else {
                dbCameraData.cur = -1;
            }
            break;
        case 5:
            dbCameraData.memcard_step = 3;
            break;
        case 6:
            dbCameraData.memcard_step = 4;
            break;
        case 7:
            dbCameraStartUsbConv();
            break;
        case 8:
            break;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditNo(s32 btn, s32 trig, s32 rep) {
    DbCameraData* src = &dbCameraData;
    s32 ret = 0;
    s32 i;

    if (src->cur == -1) {
        return 0;
    }
    if (trig & 0xC0000) {
        if (dbCameraConfirmSave(btn, trig, rep) != 0) {
            return 0;
        }
        if (trig & 0x40000) {
            for (i = src->cur - 1; i >= 0; i--) {
                if (dbCameraBlockTable[i].block != NULL) {
                    break;
                }
            }
            if (i < 0) {
                for (i = 255; i >= 0; i--) {
                    if (dbCameraBlockTable[i].block != NULL) {
                        break;
                    }
                }
            }
            if (i < 0) {
                i = src->cur;
            }
        } else {
            for (i = src->cur + 1; i < 256; i++) {
                if (dbCameraBlockTable[i].block != NULL) {
                    break;
                }
            }
            if (i == 256) {
                for (i = 0; i < 256; i++) {
                    if (dbCameraBlockTable[i].block != NULL) {
                        break;
                    }
                }
            }
            if (i == 256) {
                i = src->cur;
            }
        }
        if (src->cur != i) {
            src->cur = i;
            dbCameraEditBlock = *dbCameraBlockTable[i].block;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditRange0(s32 btn, s32 trig) {
    s32 ret = 0;
    if (grGetConnectSplineNum() > 1 && (trig & 0xC0000)) {
        ret = 1;
        dbCameraEditBlock.flags ^= 1;
    }
    return ret;
}

s32 dbCameraEditRange1(s32 btn, s32 trig) {
    s32 ret = 0;
    if (grGetConnectSplineNum() > 1 && (trig & 0xC0000)) {
        ret = 1;
        dbCameraEditBlock.flags ^= 2;
    }
    return ret;
}

static inline f32 absf(f32 x)
{
    return x < 0.0f ? -x : x;
}

/* the point moves along the whole course: on to the spline whose range holds the new rate */
static inline void moveOnCourse(f32 stick)
{
    s32 n;
    s32 i;
    f32 v;
    f32 len = grGetCourseLength();

    v = dbCameraData.pos.rate + stick / len;
    if (v < 0.0f) {
        v += 1.0f;
    } else if (v > 1.0f) {
        v -= 1.0f;
    }
    i = dbCameraData.pos.id;
    if (!(dbCameraSplineRanges[i].start <= v && dbCameraSplineRanges[i].end >= v)) {
        n = grGetConnectSplineNum();
        for (i = 0; i < n; i++) {
            if (dbCameraSplineRanges[i].start <= v && dbCameraSplineRanges[i].end >= v) {
                break;
            }
        }
        if (i == n) {
            i = 0;
            v = dbCameraSplineRanges[0].start;
        }
    }
    dbCameraData.pos.id = i;
    dbCameraData.pos.rate = v;
    dbCameraData.pos.t = (v - dbCameraSplineRanges[i].start) / (dbCameraSplineRanges[i].end - dbCameraSplineRanges[i].start);
}

static s32 dbCameraPickPath(s32 btn, s32 trig, f32 stick) {
    s32 ret = 0;
    HSD_Spline* sp;
    Vec3 pos;

    switch (dbCameraData.pickMode) {
    case 0:
        break;
    case 1:
        if (trig & 0x40000) {
            if (--dbCameraData.pos.id < 0) {
                dbCameraData.pos.id = grGetConnectSplineNum() - 1;
            }
            ret = 1;
            dbCameraData.pos.t = 0.5f;
        } else if (trig & 0x80000) {
            dbCameraData.pos.id++;
            if (dbCameraData.pos.id >= grGetConnectSplineNum()) {
                dbCameraData.pos.id = 0;
            }
            ret = 1;
            dbCameraData.pos.t = 0.5f;
        } else if (trig & 0x100) {
            dbCameraData.pickMode = 2;
            ret = 1;
        }
        break;
    case 2:
        if (absf(stick) > 0.1f) {
            sp = (HSD_Spline*) grGetConnectSpline(dbCameraData.pos.id);
            if (sp != NULL) {
                dbCameraData.pos.t += stick / sp->totalLength;
                if (dbCameraData.pos.t < 0.0f) {
                    dbCameraData.pos.t = 0.0f;
                } else if (dbCameraData.pos.t > 1.0f) {
                    dbCameraData.pos.t = 1.0f;
                }
                ret = 1;
                dbCameraData.pos.rate = dbCameraData.pos.t * (dbCameraSplineRanges[dbCameraData.pos.id].end - dbCameraSplineRanges[dbCameraData.pos.id].start) + dbCameraSplineRanges[dbCameraData.pos.id].start;
            }
        } else if (btn & 0x200) {
            dbCameraData.pickMode = 1;
            ret = 1;
        }
        break;
    case 3:
        if (absf(stick) > 0.1f) {
            moveOnCourse(stick);
            ret = 1;
        }
        break;
    }

    if (ret != 0) {
        sp = (HSD_Spline*) grGetConnectSpline(dbCameraData.pos.id);
        if (sp != NULL) {
            splArcLengthPoint(&pos, sp, dbCameraData.pos.t);
            dbCameraSlots[dbCameraMenu.camera].ofs = pos;
        }
    }
    dbCameraData.savedEye2 = dbCameraSlots[dbCameraMenu.camera].eye2;
    dbCameraData.var_saved_eye_valid = 1;
    return ret;
}

s32 dbCameraEditRange0Path(s32 btn, s32 trig, f32 stick) {
    s32 ret = 0;
    if (dbCameraPickPath(btn, trig, stick)) {
        ret = 1;
    } else if (trig & 0x100) {
        if (dbCameraData.pickMode == 2 || dbCameraData.pickMode == 3) {
            DbCameraData* s = &dbCameraData;
            CmRegion* c = &dbCameraEditBlock;
            ret = 1;
            c->p0 = s->pos;
            c->t0s = dbCameraSplineRanges[s->pos.id].start;
            c->t0e = dbCameraSplineRanges[s->pos.id].end;
            c->flags |= 4;
        }
    }
    return ret;
}

s32 dbCameraEditRange1Path(s32 btn, s32 trig, f32 stick) {
    s32 ret = 0;
    if (dbCameraPickPath(btn, trig, stick)) {
        ret = 1;
    } else if (trig & 0x100) {
        if (dbCameraData.pickMode == 2 || dbCameraData.pickMode == 3) {
            DbCameraData* s = &dbCameraData;
            CmRegion* c = &dbCameraEditBlock;
            ret = 1;
            c->p1 = s->pos;
            c->t1s = dbCameraSplineRanges[s->pos.id].start;
            c->t1e = dbCameraSplineRanges[s->pos.id].end;
            c->flags |= 8;
        }
    }
    return ret;
}

s32 dbCameraEditCam0(s32 btn, s32 trig) {
    s32 ret = 0;
    if (trig & 0x100) {
        CmRegion* c = &dbCameraEditBlock;
        CmCameraParam p;
        ret = 1;
        p = dbCameraSlots[dbCameraMenu.camera].p;
        c->flags |= 0x10;
        c->camA.interest = p.interest;
        c->camA.eye = p.eye;
        c->camA.up = p.up;
        c->camA.fov = p.fov;
    }
    return ret;
}

s32 dbCameraEditCam1(s32 btn, s32 trig) {
    s32 ret = 0;
    if (dbCameraEditBlock.mode != 0 && (trig & 0x100)) {
        CmRegion* c = &dbCameraEditBlock;
        CmCameraParam p;
        ret = 1;
        p = dbCameraSlots[dbCameraMenu.camera].p;
        c->flags |= 0x20;
        c->camB.interest = p.interest;
        c->camB.eye = p.eye;
        c->camB.up = p.up;
        c->camB.fov = p.fov;
    }
    return ret;
}

s32 dbCameraEditFollow(s32 btn, s32 trig) {
    s32 ret = 0;
    if (trig & 0x40000) {
        if (dbCameraEditBlock.posMode > 0) {
            dbCameraEditBlock.posMode--;
        }
        ret = 1;
    } else if (trig & 0x80000) {
        if (dbCameraEditBlock.posMode < 2) {
            dbCameraEditBlock.posMode++;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditZoom(s32 btn, s32 trig) {
    s32 ret = 0;
    if (trig & 0xC0000) {
        if (dbCameraEditBlock.flags & 0x80) {
            dbCameraEditBlock.flags &= ~0x80;
        } else if (dbCameraEditBlock.flags & 0x40) {
            dbCameraEditBlock.flags &= ~0x40;
            dbCameraEditBlock.flags |= 0x80;
        } else {
            dbCameraEditBlock.flags |= 0x40;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditMaxDist(s32 btn, s32 trig) {
    s32 ret = 0;
    if (dbCameraEditBlock.posMode == 1 && (dbCameraEditBlock.flags & 0xC0)) {
        s32 d = dbCameraEditStep;
        if (trig & 0x40000) {
            if ((dbCameraEditBlock.maxDist -= d) < 0) {
                dbCameraEditBlock.maxDist = 0;
            }
            ret = 1;
        } else if (trig & 0x80000) {
            if ((dbCameraEditBlock.maxDist += d) > 10000) {
                dbCameraEditBlock.maxDist = 10000;
            }
            ret = 1;
        }
    }
    return ret;
}

s32 dbCameraEditCamDist(s32 btn, s32 trig) {
    s32 ret = 0;
    if (dbCameraEditBlock.posMode == 1 && (dbCameraEditBlock.flags & 0xC0)) {
        s32 d = dbCameraEditStep;
        if (trig & 0x40000) {
            if ((dbCameraEditBlock.camDist -= d) < 1) {
                dbCameraEditBlock.camDist = 1;
            }
            ret = 1;
        } else if (trig & 0x80000) {
            if ((dbCameraEditBlock.camDist += d) > 10000) {
                dbCameraEditBlock.camDist = 10000;
            }
            ret = 1;
        }
    }
    return ret;
}

s32 dbCameraEditRadius(s32 btn, s32 trig) {
    s32 ret = 0;
    s32 d = dbCameraEditStep;
    if (trig & 0x40000) {
        if ((dbCameraEditBlock.radius -= d) < 0) {
            dbCameraEditBlock.radius = 0;
        }
        ret = 1;
    } else if (trig & 0x80000) {
        if ((dbCameraEditBlock.radius += d) > 10000) {
            dbCameraEditBlock.radius = 10000;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditMove(s32 btn, s32 trig) {
    s32 ret = 0;
    if (trig & 0x40000) {
        if (dbCameraEditBlock.mode > 0) {
            dbCameraEditBlock.mode--;
        }
        ret = 1;
    } else if (trig & 0x80000) {
        if (dbCameraEditBlock.mode < 3) {
            dbCameraEditBlock.mode++;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditSpeed(s32 btn, s32 trig) {
    s32 ret = 0;
    if (dbCameraEditBlock.mode == 2) {
        s32 d = dbCameraEditStep;
        if (trig & 0x40000) {
            if ((dbCameraEditBlock.speed -= d) < 1) {
                dbCameraEditBlock.speed = 1;
            }
            ret = 1;
        } else if (trig & 0x80000) {
            if ((dbCameraEditBlock.speed += d) > 30000) {
                dbCameraEditBlock.speed = 30000;
            }
            ret = 1;
        }
    }
    return ret;
}

s32 dbCameraEditLimitUp(s32 btn, s32 trig) {
    s32 ret = 0;
    s32 d = dbCameraEditStep;
    if (dbCameraEditBlock.posMode == 1) {
        if (trig & 0x40000) {
            if ((dbCameraEditBlock.limitUp -= d) < 0) {
                dbCameraEditBlock.limitUp = 0;
            }
            ret = 1;
        } else if (trig & 0x80000) {
            if ((dbCameraEditBlock.limitUp += d) > 180) {
                dbCameraEditBlock.limitUp = 180;
            }
            ret = 1;
        }
    }
    return ret;
}

s32 dbCameraEditLimitDown(s32 btn, s32 trig) {
    s32 ret = 0;
    s32 d = dbCameraEditStep;
    if (dbCameraEditBlock.posMode == 1) {
        if (trig & 0x40000) {
            if ((dbCameraEditBlock.limitDown -= d) < 0) {
                dbCameraEditBlock.limitDown = 0;
            }
            ret = 1;
        } else if (trig & 0x80000) {
            if ((dbCameraEditBlock.limitDown += d) > 180) {
                dbCameraEditBlock.limitDown = 180;
            }
            ret = 1;
        }
    }
    return ret;
}

s32 dbCameraEditLimitLeft(s32 btn, s32 trig) {
    s32 ret = 0;
    s32 d = dbCameraEditStep;
    if (dbCameraEditBlock.posMode == 1) {
        if (trig & 0x40000) {
            if ((dbCameraEditBlock.limitLeft -= d) < 0) {
                dbCameraEditBlock.limitLeft = 0;
            }
            ret = 1;
        } else if (trig & 0x80000) {
            if ((dbCameraEditBlock.limitLeft += d) > 180) {
                dbCameraEditBlock.limitLeft = 180;
            }
            ret = 1;
        }
    }
    return ret;
}

s32 dbCameraEditLimitRight(s32 btn, s32 trig) {
    s32 ret = 0;
    s32 d = dbCameraEditStep;
    if (dbCameraEditBlock.posMode == 1) {
        if (trig & 0x40000) {
            if ((dbCameraEditBlock.limitRight -= d) < 0) {
                dbCameraEditBlock.limitRight = 0;
            }
            ret = 1;
        } else if (trig & 0x80000) {
            if ((dbCameraEditBlock.limitRight += d) > 180) {
                dbCameraEditBlock.limitRight = 180;
            }
            ret = 1;
        }
    }
    return ret;
}

s32 dbCameraEditTimeout(s32 btn, s32 trig) {
    s32 ret = 0;
    s32 d = dbCameraEditStep;
    if (trig & 0x40000) {
        if ((dbCameraEditBlock.timeout -= d) < 0) {
            dbCameraEditBlock.timeout = 0;
        }
        ret = 1;
    } else if (trig & 0x80000) {
        if ((dbCameraEditBlock.timeout += d) > 10000) {
            dbCameraEditBlock.timeout = 10000;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditProb(s32 btn, s32 trig) {
    s32 ret = 0;
    s32 d = dbCameraEditStep;
    if (trig & 0x40000) {
        if ((dbCameraEditBlock.weight -= d) < 0) {
            dbCameraEditBlock.weight = 0;
        }
        ret = 1;
    } else if (trig & 0x80000) {
        if ((dbCameraEditBlock.weight += d) > 10000) {
            dbCameraEditBlock.weight = 10000;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraEditProgram(s32 btn, s32 trig) {
    s32 ret = 0;
    if (trig & 0x40000) {
        if (dbCameraEditBlock.program > 0) {
            dbCameraEditBlock.program--;
        }
        ret = 1;
    } else if (trig & 0x80000) {
        if (dbCameraEditBlock.program < 100) {
            dbCameraEditBlock.program++;
        }
        ret = 1;
    }
    return ret;
}

s32 dbCameraCardInput(s32 btn, s32 trig, s32 rep, f32 x, f32 y) {
    s32 ok = 0;
    s32 ret = 0;
    DbCameraData* src;
    s32 idx;
    s32 i;
    CmRegion* p;
    DbCameraEntry* t;
    s32 k;

    if ((btn & 0x40) && !(btn & 0x20)) {
        ok = 1;
    }
    src = &dbCameraData;
    switch (src->memcard_step) {
    case 1:
        if (!ok) {
            break;
        }
        if (rep & 0x100) {
            idx = src->cur;
            if (dbCameraBlockTable[idx].block == NULL || dbCameraBlockTable[idx].fromData != 0) {
                dbCameraBlockTable[idx].block = (CmRegion*)HSD_ObjAlloc((HSD_ObjAllocData*)&dbCameraData);
                dbCameraBlockTable[idx].fromData = 0;
            }
            p = dbCameraBlockTable[idx].block;
            if (p == NULL) {
                dbCameraData.err = 7;
                dbCameraData.errTimer = 1200;
            } else {
                *p = dbCameraEditBlock;
            }
            ret = 1;
            src->memcard_step = 0;
        } else if (rep & 0x200) {
            src->memcard_step = 0;
        } else if (rep & 0x400) {
            idx = src->cur;
            src->memcard_step = 0;
            p = dbCameraBlockTable[idx].block;
            if (p == NULL) {
                dbCameraResetBlock(&dbCameraEditBlock);
                for (i = idx + 1; i < 256; i++) {
                    if (dbCameraBlockTable[i].block != NULL) {
                        break;
                    }
                }
                t = dbCameraBlockTable;
                if (i == 256) {
                    for (i = 0; i < 256; i++) {
                        if (t[i].block != NULL) {
                            break;
                        }
                    }
                }
                k = (i == 256) ? -1 : i;
                if (k == -1) {
                    src->cur = -1;
                } else {
                    src->cur = k;
                    dbCameraEditBlock = *t[k].block;
                }
            } else {
                dbCameraEditBlock = *p;
            }
            ret = 1;
        }
        break;
    case 3:
        if (!ok) {
            break;
        }
        if (rep & 0x100) {
            dbCameraSave();
        } else if (rep & 0x200) {
            src->memcard_step = 0;
        }
        break;
    case 4:
        if (!ok) {
            break;
        }
        if (rep & 0x100) {
            dbCameraLoad();
        } else if (rep & 0x200) {
            src->memcard_step = 0;
        }
        break;
    case 6:
        if (ok && (rep & 0x100)) {
            src->memcard_step = 0;
        }
        break;
    case 7:
        if (ok && (rep & 0x100)) {
            s32 r = dbCameraUnpackBlocks(src->course);
            if (r != 0) {
                dbCameraData.err = r;
                dbCameraData.errTimer = 1200;
            }
            src->memcard_step = 0;
        }
        break;
    case 8:
        if (dbCameraLoadCourse(src->conv_course) == 0) {
            src->memcard_step = 0;
        }
        break;
    case 9:
    case 12:
        if (++dbCameraData.conv_course < 28) {
            src->memcard_step = 8;
        } else {
            src->memcard_step = 14;
        }
        break;
    case 11:
        src->memcard_step = 9;
        break;
    case 13:
        if (!ok) {
            break;
        }
        if (rep & 0x100) {
            src->memcard_step = 9;
        } else if (rep & 0x200) {
            src->memcard_step = 14;
        }
        break;
    case 14:
        if (ok && (rep & 0x100)) {
            src->conv_course = -1;
            dbCameraClearBlocks();
            src->memcard_step = 0;
        }
        break;
    }
    return ret;
}

static inline void ResetCam(s32 idx) {
    if (idx != -1 && dbCameraSlots[idx].state != 0) {
        dbCameraSlots[idx].state = 0;
        if (camGetCObj(idx) != NULL) {
            CmCameraParam* src = GetParams(idx);
            camSetCObjParam(camGetCObj(idx), src);
        }
    }
}

static inline void SetCam(s32 idx, Vec3* interest, Vec3* eye, Vec3* up, f32* fov) {
    Vec3 u = *up;
    if (dbCameraSlots[idx].state == 1) {
        dbCameraSlots[idx].p.interest = *interest;
        if (eye != NULL) {
            dbCameraSlots[idx].p.eye = *eye;
        }
        if (up != NULL) {
            dbCameraSlots[idx].p.up = u;
        }
        if (fov != NULL) {
            dbCameraSlots[idx].p.fov = *fov;
        }
    }
}

static inline HSD_PadStatus* GetPad(u8 i) {
    return &HSD_PadMasterStatus[i];
}

static inline s32 RegionFlag(u32 mask) { return dbCameraEditBlock.flags & mask; }
void dbCameraEditInput(s32 idx) {
    s32 n;
    u32 b40;
    
    DbCameraMenu* s0;
    s32 rep;
    s32 trig;
    s32 btn;
    Vec3 v;
    Vec3 v2;
    s32 changed;
    f32 x;
    f32 y;
    s32 fa;
    HSD_Spline* spla;
    HSD_Spline* splb;
    s32 fb;
    
    s32 cur;

    CmCameraParam cpa;
    CmCameraParam cpb;

    rep = db_ButtonsPressed(idx);
    trig = db_ButtonsRepeat(idx);
    btn = db_ButtonsDown(idx);
    s0 = &dbCameraMenu;
    cur = s0->camera;
    changed = 0;
    x = GetPad(idx)->nml_stickX;
    y = GetPad(idx)->nml_stickY;
    if (cur != idx) {
        return;
    }
    if (btn & 0xC0000) {
        var_dbCameraEditHoldFrames[idx]++;
    } else {
        var_dbCameraEditHoldFrames[idx] = 0;
    }
    n = var_dbCameraEditHoldFrames[idx] / 180;
    dbCameraEditStep = 1;
    
    if (n > 0) {
        if (btn & 0x40000) {
            trig |= 0x40000;
        }
        if (btn & 0x80000) {
            trig |= 0x80000;
        }
        if (n == 2) {
            dbCameraEditStep = 10;
        } else if (n == 3) {
            dbCameraEditStep = 100;
        } else if (n > 3) {
            dbCameraEditStep = 1000;
        }
    }
    b40 = btn & 0x40;
    if (b40 && !(btn & 0x20) && (rep & 0x10)) {
        dbCameraData.windows_hidden = 1 - dbCameraData.windows_hidden;
        if (dbCameraData.windows_hidden) {
            if (dbCameraMenu.edit != NULL) {
                dbCameraMenu.edit->flags |= 0x40;
                dbCameraMenu.edit->flags |= 0x80;
            }
            if (dbCameraMenu.card != NULL) {
                dbCameraMenu.card->flags |= 0x40;
                dbCameraMenu.card->flags |= 0x80;
            }
            if (dbCameraMenu.error != NULL) {
                dbCameraMenu.error->flags |= 0x40;
                dbCameraMenu.error->flags |= 0x80;
            }
        } else {
            if (dbCameraMenu.edit != NULL) {
                if (!dbCameraData.windows_hidden) {
                    dbCameraMenu.edit->flags &= ~0x40;
                    dbCameraMenu.edit->flags &= ~0x80;
                } else {
                    dbCameraMenu.edit->flags |= 0x40;
                    dbCameraMenu.edit->flags |= 0x80;
                }
            }
            if (dbCameraMenu.card != NULL) {
                if (dbCameraData.memcard_step != 0 && !dbCameraData.windows_hidden) {
                    dbCameraMenu.card->flags &= ~0x40;
                    dbCameraMenu.card->flags &= ~0x80;
                } else {
                    dbCameraMenu.card->flags |= 0x40;
                    dbCameraMenu.card->flags |= 0x80;
                }
            }
            if (dbCameraMenu.error != NULL) {
                if (dbCameraData.err != 0 && !dbCameraData.windows_hidden) {
                    dbCameraMenu.error->flags &= ~0x40;
                    dbCameraMenu.error->flags &= ~0x80;
                } else {
                    dbCameraMenu.error->flags |= 0x40;
                    dbCameraMenu.error->flags |= 0x80;
                }
            }
        }
    }
    if (dbCameraData.memcard_step != 0) {
        if (dbCameraCardInput(btn, trig, rep, x, y) == 0) {
            goto end;
        }
        btn = dbCameraData.btn;
        trig = dbCameraData.trig;
        rep = dbCameraData.rep;
    } else {
        if (b40 == 0 || (btn & 0x20)) {
            goto end;
        }
        if (trig & 0x10000) {
            if (--dbCameraData.row < 1) {
                dbCameraData.row = 22;
            }
            changed = 1;
            goto sw;
        } else if (trig & 0x20000) {
            if (++dbCameraData.row > 22) {
                dbCameraData.row = 1;
            }
            changed = 1;
        sw:
            switch (dbCameraEditRowTable[dbCameraData.row].type) {
            case 0:
                ResetCam(idx);
                dbCameraData.var_all_regions = 1;
                break;
            case 1:
                ResetCam(idx);
                dbCameraData.var_all_regions = 0;
                break;
            case 2: {
                dbCameraStartFollow(idx);
                dbCameraSlots[cur].flags.var_no_follow_rider = 1;
                dbCameraSlots[cur].flags.var_no_translate = 1;
                fa = RegionFlag(1);
                if (dbCameraData.pos.id == -1) {
                    dbCameraData.pos.id = 0;
                    dbCameraData.pos.t = 0.0f;
                }
                if (&dbCameraEditBlock.p0 != NULL && dbCameraEditBlock.p0.id != -1) {
                    dbCameraData.pos = dbCameraEditBlock.p0;
                }
                {
                    spla = grGetConnectSpline(dbCameraData.pos.id);
                    if (spla != NULL) {
                        splArcLengthPoint(&v, spla, dbCameraData.pos.t);
                        grFindNearestCoursePosition(&v, &dbCameraData.pos);
                        dbCameraSlots[s0->camera].ofs = v;
                    }
                }
                if (fa) {
                    dbCameraData.pickMode = 3;
                } else if (&dbCameraEditBlock.p0 != NULL && dbCameraEditBlock.p0.id != -1) {
                    dbCameraData.pickMode = 2;
                } else {
                    dbCameraData.pickMode = 1;
                }
                if (dbCameraData.var_saved_eye_valid) {
                    dbCameraSlots[cur].eye2 = dbCameraData.savedEye2;
                }
                break;
            }
            case 3: {
                dbCameraStartFollow(idx);
                dbCameraSlots[cur].flags.var_no_follow_rider = 1;
                dbCameraSlots[cur].flags.var_no_translate = 1;
                fb = RegionFlag(2);
                if (dbCameraData.pos.id == -1) {
                    dbCameraData.pos.id = 0;
                    dbCameraData.pos.t = 0.0f;
                }
                if (&dbCameraEditBlock.p1 != NULL && dbCameraEditBlock.p1.id != -1) {
                    dbCameraData.pos = dbCameraEditBlock.p1;
                }
                {
                    splb = grGetConnectSpline(dbCameraData.pos.id);
                    if (splb != NULL) {
                        splArcLengthPoint(&v2, splb, dbCameraData.pos.t);
                        grFindNearestCoursePosition(&v2, &dbCameraData.pos);
                        dbCameraSlots[s0->camera].ofs = v2;
                    }
                }
                if (fb) {
                    dbCameraData.pickMode = 3;
                } else if (&dbCameraEditBlock.p1 != NULL && dbCameraEditBlock.p1.id != -1) {
                    dbCameraData.pickMode = 2;
                } else {
                    dbCameraData.pickMode = 1;
                }
                if (dbCameraData.var_saved_eye_valid) {
                    dbCameraSlots[cur].eye2 = dbCameraData.savedEye2;
                }
                break;
            }
            case 4:
                dbCameraStartFree(idx);
                if (dbCameraEditBlock.flags & 0x10) {
                    cpa.interest = dbCameraEditBlock.camA.interest;
                    cpa.eye = dbCameraEditBlock.camA.eye;
                    cpa.up = dbCameraEditBlock.camA.up;
                    cpa.fov = dbCameraEditBlock.camA.fov;
                    SetCam(cur, &cpa.interest, &cpa.eye, &cpa.up, &cpa.fov);
                }
                break;
            case 5:
                dbCameraStartFree(idx);
                if (dbCameraEditBlock.flags & 0x20) {
                    cpb.interest = dbCameraEditBlock.camB.interest;
                    cpb.eye = dbCameraEditBlock.camB.eye;
                    cpb.up = dbCameraEditBlock.camB.up;
                    cpb.fov = dbCameraEditBlock.camB.fov;
                    SetCam(cur, &cpb.interest, &cpb.eye, &cpb.up, &cpb.fov);
                }
                break;
            }
        }
    }
    {
        s32 (*fn)(s32, s32, s32, f32, f32) = dbCameraEditRowTable[dbCameraData.row].fn;
        if (fn != NULL && fn(btn, trig, rep, x, y) != 0) {
            changed = 1;
        }
    }
end:
    dbCameraData.timer++;
    if (dbCameraData.timer > 60) {
        dbCameraData.timer = 0;
    }
    if (changed) {
        dbCameraData.timer = 0;
    }
}

void dbCameraPrintCard(void) {
    DbCameraData* g = &dbCameraData;
    DbgWin* o;
    s32 r;
    s16 k = g->memcard_step;

    if (k != 0) {
        if (dbCameraMenu.card != NULL) {
            if (k != 0 && !g->windows_hidden) {
                dbCameraMenu.card->flags &= ~0x40;
                dbCameraMenu.card->flags &= ~0x80;
            } else {
                dbCameraMenu.card->flags |= 0x40;
                dbCameraMenu.card->flags |= 0x80;
            }
        }
        o = dbCameraMenu.card;
        dbEraseAllText(o);
        switch (g->memcard_step) {
        case 1:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "no.%d is edited. dose it save 7", dbCameraData.cur);
            dbSetCursor(o, 6, 3);
            dbPutString(o, "(b)cancel (a)done (x)remove");
            break;
        case 3:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "save memory card (slot%d)", dbCameraData.cardChan);
            dbSetCursor(o, 6, 3);
            dbPutString(o, "(b)cancel (a)save");
            break;
        case 4:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "load memory card (slot%d)", dbCameraData.cardChan);
            dbSetCursor(o, 6, 3);
            dbPutString(o, "(b)cancel (a)load");
            break;
        case 5:
            r = gcpmemcard_GetLastResult();
            dbSetCursor(o, 1, 1);
            dbPutString(o, "access ... (map=%d)", dbCameraData.course);
            dbSetCursor(o, 7, 3);
            dbPutString(o, "(%s)", var_dbCameraCardResultNames[r]);
            break;
        case 6:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "saved");
            dbSetCursor(o, 6, 3);
            dbPutString(o, "(a)ok");
            break;
        case 7:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "loaded");
            dbSetCursor(o, 6, 3);
            dbPutString(o, "(a)ok");
            break;
        case 10:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "%s: load", dbCameraGetCourseName(dbCameraData.conv_course));
            break;
        case 11:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "%s: usb conv", dbCameraGetCourseName(dbCameraData.conv_course));
            break;
        case 13:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "%s: broken file", dbCameraGetCourseName(dbCameraData.conv_course));
            dbSetCursor(o, 6, 3);
            dbPutString(o, "(b)abort (a)skip");
            break;
        case 14:
            dbSetCursor(o, 1, 1);
            dbPutString(o, "converted");
            dbSetCursor(o, 6, 3);
            dbPutString(o, "(a)ok");
            break;
        }
    } else {
        if (dbCameraMenu.card != NULL) {
            dbCameraMenu.card->flags |= 0x40;
            dbCameraMenu.card->flags |= 0x80;
        }
    }
}

#define ROW(n) if (s1->row != (n) || dbCameraData.timer < 30)
#define SEL(n) dbPutString(o, "%s", s1->row == (n) ? ">" : " ")

static inline void printError(void) {
    DbgWin* o;
    char** names;
    if (dbCameraMenu.active != 0 && dbCameraMenu.editMode != 0 && dbCameraData.err != 0 && dbCameraData.errTimer != 0) {
        if (dbCameraMenu.error != NULL) {
            if (dbCameraData.err != 0 && !dbCameraData.windows_hidden) {
                dbCameraMenu.error->flags &= ~0x40;
                dbCameraMenu.error->flags &= ~0x80;
            } else {
                dbCameraMenu.error->flags |= 0x40;
                dbCameraMenu.error->flags |= 0x80;
            }
        }
        o = dbCameraMenu.error;
        dbEraseAllText(o);
        dbSetCursor(o, 1, 1);
        dbPutString(o, "%s", var_dbCameraErrorMessages[dbCameraData.err]);
        if (--dbCameraData.errTimer == 0) {
            dbCameraData.err = 0;
        }
    } else {
        if (dbCameraMenu.error != NULL) {
            dbCameraMenu.error->flags |= 0x40;
            dbCameraMenu.error->flags |= 0x80;
        }
    }
}

void dbCameraPrintEdit(void) {
    CmRegion* s2;
    DbCameraData* s1;
    DbgWin* o;
    s32 a;
    s32 b;
    s32 c;
    CoursePos info;
    char buf[20];
    char** names;

    s2 = &dbCameraEditBlock;
    dbCameraPrintCard();
    printError();
    o = dbCameraMenu.edit;
    dbEraseAllText(o);
    dbSetCursor(o, 0, 0);
    dbPutString(o, "camera (%d) REPLAY EDIT MODE", dbCameraMenu.camera);
    a = gcpmemcard_GetSlotResult(0);
    b = gcpmemcard_GetSlotResult(1);
    c = gcpmemcard_GetLastResult();
    gcpmemcard_GetState();
    if (a == 0 || a == 11) {
        dbCameraData.cardChan = 0;
    } else if (b == 0) {
        dbCameraData.cardChan = 1;
    }
    dbSetCursor(o, 0x1C, 0x15);
    dbPutString(o, "%sslotA(%d:%s)", dbCameraData.cardChan == 0 ? ">" : " ",
                   CARDProbeEx(0, NULL, NULL), var_dbCameraCardResultNames[a]);
    dbSetCursor(o, 0x1C, 0x16);
    dbPutString(o, "%sslotB(%d:%s)", dbCameraData.cardChan == 1 ? ">" : " ",
                   CARDProbeEx(1, NULL, NULL), var_dbCameraCardResultNames[b]);
    dbSetCursor(o, 0x1C, 0x14);
    dbPutString(o, "result(%s)", var_dbCameraCardResultNames[c]);
    dbCameraGetDate(buf);
    dbSetCursor(o, 0x1C, 0x13);
    dbPutString(o, "time  (%s)", buf);

    s1 = &dbCameraData;
    ROW(1) {
        dbSetCursor(o, 0, 1);
        SEL(1);
        dbPutString(o, "mode ");
        dbPutString(o, "%s", dbCameraModeText[dbCameraData.mode]);
    }
    if (dbCameraData.cur == -1) {
        s1->row = 1;
        return;
    }
    ROW(2) {
        dbSetCursor(o, 0, 2);
        SEL(2);
        dbPutString(o, "no         ");
        dbPutString(o, "%d", dbCameraData.cur);
        if (dbCameraBlockTable[dbCameraData.cur].block == NULL) {
            dbPutString(o, "(new)");
        } else if (dbCameraBlockTable[dbCameraData.cur].fromData != 0) {
            dbPutString(o, "(dat)");
        } else {
            dbPutString(o, "(edit)");
        }
    }
    ROW(3) {
        dbSetCursor(o, 0, 3);
        SEL(3);
        dbPutString(o, "range0     ");
        if (s2->flags & 1) {
            dbPutString(o, "global");
        } else {
            dbPutString(o, "single");
        }
    }
    ROW(4) {
        dbSetCursor(o, 0, 4);
        dbPutString(o, " ");
        SEL(4);
        dbPutString(o, "path      ");
        if (s2->flags & 4) {
            if (s2->flags & 1) {
                dbPutString(o, "%f", s2->p0.rate);
            } else {
                dbPutString(o, "%f id:%d param:%f", s2->p0.rate, s2->p0.id, s2->p0.t);
            }
        } else {
            dbPutString(o, "-");
        }
    }
    plGetCoursePos(0, &info);
    dbSetCursor(o, 0x18, 2);
    if (info.id != -1) {
        dbPutString(o, "%f id:%d param:%f", info.id, info.rate, info.t);
    } else {
        dbPutString(o, "xxxx id:%d param:xxxx");
    }
    ROW(5) {
        dbSetCursor(o, 0, 5);
        SEL(5);
        dbPutString(o, "range1     ");
        if (s2->flags & 2) {
            dbPutString(o, "global");
        } else {
            dbPutString(o, "single");
        }
    }
    ROW(6) {
        dbSetCursor(o, 0, 6);
        dbPutString(o, " ");
        SEL(6);
        dbPutString(o, "path      ");
        if (s2->flags & 8) {
            if (s2->flags & 2) {
                dbPutString(o, "%f", s2->p1.rate);
            } else {
                dbPutString(o, "%f id:%d param:%f", s2->p1.rate, s2->p1.id, s2->p1.t);
            }
        } else {
            dbPutString(o, "-");
        }
    }
    ROW(7) {
        dbSetCursor(o, 0, 7);
        SEL(7);
        dbPutString(o, "radius     ");
        if (s2->radius > 0) {
            dbPutString(o, "%5d", s2->radius);
        } else {
            dbPutString(o, "unlimited", s2->radius);
        }
    }
    ROW(8) {
        dbSetCursor(o, 0, 8);
        SEL(8);
        dbPutString(o, "move       %s", dbCameraMoveText[s2->mode]);
    }
    ROW(9) {
        dbSetCursor(o, 0, 9);
        dbPutString(o, " ");
        SEL(9);
        if (s2->mode == 2) {
            dbPutString(o, "speed     %2d.%03d", s2->speed / 1000, s2->speed % 1000);
        }
    }
    ROW(10) {
        dbSetCursor(o, 0, 10);
        SEL(10);
        dbPutString(o, "cam0       ");
        if (s2->flags & 0x10) {
            dbPutString(o, "f%-2d (%d,%d,%d)->(%d,%d,%d)", (s32)s2->camA.fov, (s32)s2->camA.eye.x,
                           (s32)s2->camA.eye.y, (s32)s2->camA.eye.z, (s32)s2->camA.interest.x,
                           (s32)s2->camA.interest.y, (s32)s2->camA.interest.z);
        } else {
            dbPutString(o, "-");
        }
    }
    ROW(11) {
        dbSetCursor(o, 0, 11);
        SEL(11);
        if (s2->mode != 0) {
            dbPutString(o, "cam1       ");
            if (s2->flags & 0x20) {
                dbPutString(o, "f%-2d (%d,%d,%d)->(%d,%d,%d)", (s32)s2->camB.fov, (s32)s2->camB.eye.x,
                               (s32)s2->camB.eye.y, (s32)s2->camB.eye.z, (s32)s2->camB.interest.x,
                               (s32)s2->camB.interest.y, (s32)s2->camB.interest.z);
            } else {
                dbPutString(o, "-");
            }
        }
    }
    ROW(12) {
        dbSetCursor(o, 0, 12);
        SEL(12);
        dbPutString(o, "follow     %s", dbCameraFollowText[s2->posMode]);
    }
    ROW(13) {
        dbSetCursor(o, 0, 13);
        dbPutString(o, " ");
        SEL(13);
        if (s2->posMode == 1) {
            char* s;
            s = (s2->flags & 0x40) ? "ON" : (s2->flags & 0x80) ? "FOVY" : "OFF";
            dbPutString(o, "zoom      %s", s);
        }
    }
    ROW(14) {
        dbSetCursor(o, 0, 14);
        dbPutString(o, "  ");
        SEL(14);
        if (s2->posMode == 1 && (s2->flags & 0xC0)) {
            dbPutString(o, "max dist %4d.%d", s2->maxDist / 10, s2->maxDist % 10);
        }
    }
    ROW(15) {
        dbSetCursor(o, 0, 15);
        dbPutString(o, "  ");
        SEL(15);
        if (s2->posMode == 1) {
            if (s2->flags & 0x40) {
                dbPutString(o, "cam dist %4d.%d", s2->camDist / 10, s2->camDist % 10);
            } else if (s2->flags & 0x80) {
                dbPutString(o, "max fov- %4d.%d", s2->camDist / 10, s2->camDist % 10);
            }
        }
    }
    ROW(16) {
        dbSetCursor(o, 0, 16);
        dbPutString(o, " ");
        SEL(16);
        if (s2->posMode == 1) {
            dbPutString(o, "limit up   %5d", s2->limitUp);
        }
    }
    ROW(17) {
        dbSetCursor(o, 0, 17);
        dbPutString(o, " ");
        SEL(17);
        if (s2->posMode == 1) {
            dbPutString(o, "limit down %5d", s2->limitDown);
        }
    }
    ROW(18) {
        dbSetCursor(o, 0, 18);
        dbPutString(o, " ");
        SEL(18);
        if (s2->posMode == 1) {
            dbPutString(o, "limit left %5d", s2->limitLeft);
        }
    }
    ROW(19) {
        dbSetCursor(o, 0, 19);
        dbPutString(o, " ");
        SEL(19);
        if (s2->posMode == 1) {
            dbPutString(o, "limit right%5d", s2->limitRight);
        }
    }
    ROW(20) {
        dbSetCursor(o, 0, 20);
        SEL(20);
        dbPutString(o, "timeout     ", s2->timeout);
        if (s2->timeout == 0) {
            dbPutString(o, " NONE", s2->timeout);
        } else {
            dbPutString(o, "%5d", s2->timeout);
        }
    }
    ROW(21) {
        dbSetCursor(o, 0, 21);
        SEL(21);
        dbPutString(o, "prob        %5d", s2->weight);
    }
    ROW(22) {
        dbSetCursor(o, 0, 22);
        SEL(22);
        dbPutString(o, "program    ");
        if (s2->program != 0) {
            dbPutString(o, "%d", s2->program);
        } else {
            dbPutString(o, "off", s2->program);
        }
    }
    if (dbCameraData.var_region_on) {
        dbSetCursor(o, 0x13, 0xE);
        dbPutString(o, "(%d)    ", (s32)dbCameraData.dist);
        dbSetCursor(o, 0x13, 0xF);
        dbPutString(o, "(%d)    ", (s32)dbCameraData.fovOffset);
        dbSetCursor(o, 0x13, 0x10);
        dbPutString(o, "(%3d)", (s32)(57.29578f * dbCameraData.angleUp));
        dbSetCursor(o, 0x13, 0x11);
        dbPutString(o, "(%3d)", (s32)(57.29578f * dbCameraData.angleDown));
        dbSetCursor(o, 0x13, 0x12);
        dbPutString(o, "(%3d)", (s32)(57.29578f * dbCameraData.angleLeft));
        dbSetCursor(o, 0x13, 0x13);
        dbPutString(o, "(%3d)", (s32)(57.29578f * dbCameraData.angleRight));
    }
}

/* Strings of a dead-stripped replay-camera function. */
char String__replaycamera[0x20] = "replaycamera\0\0\0\0replaydata_c.h";

static inline s32 cmpblk(s8* a, s8* b) {
    s32 i;
    s8* pa = a;
    s8* pb = b;
    for (i = 0; i < 0x9C; i++, pa++, pb++) {
        if (*pa != *pb) return 1;
    }
    return 0;
}

static inline CmRegion* GetBlk(s32 idx, CmRegion* buf) {
    CmRegion* p = dbCameraBlockTable[idx].block;
    if (p == NULL) {
        *buf = dbCameraDefaultBlock;
        if (grGetConnectSplineNum() <= 1) {
            buf->flags |= 3;
        }
        p = buf;
    }
    return p;
}

s32 dbCameraConfirmSave(s32 btn, s32 trig, s32 rep) {
    DbCameraData* g = &dbCameraData;
    CmRegion local;

    if (g->cur == -1) {
        return 0;
    }
    if (cmpblk((s8*)GetBlk(g->cur, &local), (s8*)&dbCameraEditBlock)) {
        dbCameraData.memcard_step = 1;
        dbCameraData.btn = btn;
        dbCameraData.trig = trig;
        dbCameraData.rep = rep;
        return 1;
    }
    return 0;
}

#define GXWGFifo_f32 (*(volatile f32*)0xCC008000)

static inline void setupColor(GXColor* color) {
    s32 blend = color->a == 0xFF ? 0 : 2;
    u8 z_update;

    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetBlendMode(blend == 2, 4, 5, 5);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
    if (blend != 2) {
        z_update = 1;
    } else {
        z_update = 0;
    }
    GXSetZMode(1, 3, z_update);
    GXSetZCompLoc(0);
    GXSetNumTexGens(0);
    GXSetTevClampMode(0, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevOp(0, 4);
    GXSetChanMatColor(4, *color);
    GXSetChanAmbColor(4, *color);
    GXSetChanCtrl(4, 1, 0, 0, HSD_LObjGetLightMaskDiffuse(), 2, 2);
    GXSetNumChans(1);
}

#define DRAW(xp, xm, yp, ym, zp, zm, x, y, z) \
    GXWGFifo_f32 = xp; \
    GXWGFifo_f32 = y; \
    GXWGFifo_f32 = z; \
    GXWGFifo_f32 = xm; \
    GXWGFifo_f32 = y; \
    GXWGFifo_f32 = z; \
    GXWGFifo_f32 = x; \
    GXWGFifo_f32 = yp; \
    GXWGFifo_f32 = z; \
    GXWGFifo_f32 = x; \
    GXWGFifo_f32 = ym; \
    GXWGFifo_f32 = z; \
    GXWGFifo_f32 = x; \
    GXWGFifo_f32 = y; \
    GXWGFifo_f32 = zp; \
    GXWGFifo_f32 = x; \
    GXWGFifo_f32 = y; \
    GXWGFifo_f32 = zm;

static void dbCameraDrawInterest(s32 idx) {
    Vec3 pos;
    f32 xp;
    f32 yp;
    f32 ym;
    f32 zp;
    f32 zm;
    Mtx mtx;
    GXColor c1;
    GXColor c2;

    if (idx == -1) {
        return;
    }
    pos = dbCameraSlots[idx].p.interest;
    HSD_LObjSetupInit(HSD_CObjGetCurrent());
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mtx);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(mtx, 0);
    GXSetLineWidth(0x10, 0);
    c1 = dbCameraInterestBackColor;
    setupColor(&c1);
    GXSetZMode(1, 4, 0);
    GXBegin(0xA8, 0, 6);
    xp = 1.0f + pos.x;
    yp = 1.0f + pos.y;
    ym = pos.y - 1.0f;
    zp = 1.0f + pos.z;
    zm = pos.z - 1.0f;
    DRAW(xp, pos.x - 1.0f, yp, ym, zp, zm, pos.x, pos.y, pos.z)
    c2 = dbCameraInterestColor;
    setupColor(&c2);
    GXSetZMode(1, 3, 0);
    GXBegin(0xA8, 0, 6);
    DRAW(xp, pos.x - 1.0f, yp, ym, zp, zm, pos.x, pos.y, pos.z)
}

#define pos3(x, y, z) GXWGFifo.f32 = (x); GXWGFifo.f32 = (y); GXWGFifo.f32 = (z)

static void dbCameraDrawRangeMark(s32 idx, s32 flag, f32 t, s32 count) {
    Vec3 pos;
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    Mtx mtx;
    Vec3 tan;
    Vec3 side;
    HSD_Spline* spline;
    GXColor c1;
    GXColor c2;
    f32 n;

    spline = grGetConnectSpline(idx);
    if (spline == NULL) {
        return;
    }
    splArcLengthPoint(&pos, spline, t);
    splArcLengthTangent(&tan, spline, t);
    side = vecCross(&up, &tan);
    if (PSVECMag(&side) < 1e-4f) {
        up.y = 0.0f;
        up.x = 0.0f;
        up.z = 1.0f;
        side = vecCross(&up, &tan);
        if (PSVECMag(&side) < 1e-4f) {
            return;
        }
    }
    lbvector_NormalizeWithAxisFallback(&side, &side);
    lbvector_CrossNormalize(&tan, &side, &up);
    HSD_LObjSetupInit(HSD_CObjGetCurrent());
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mtx);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(mtx, 0);
    if (flag != 0) {
        c1 = dbCameraRange0Color;
        setupColor(&c1);
    } else {
        c2 = dbCameraRange1Color;
        setupColor(&c2);
    }
    if (count == 0) {
        GXBegin(0x80, 0, 4);
        pos.x = pos.x + (30.0f * up.x + 50.0f * side.x);
        pos.y = pos.y + (30.0f * up.y + 50.0f * side.y);
        pos.z = pos.z + (30.0f * up.z + 50.0f * side.z);
        pos3(pos.x, pos.y, pos.z);
        {
            /* The original read a 2.0f literal pooled with an earlier function of the
               file. *(f32*)& keeps the optimizer from making it a CSE temp, as it would not
               for a literal; the backend still loads it once. */
            f32 cx, cy, cz;

            cx = 2.0f * (50.0f * side.x);
            pos.x = pos.x - cx;
            cy = 2.0f * (50.0f * side.y);
            pos.y = pos.y - cy;
            cz = 2.0f * (50.0f * side.z);
            pos.z = pos.z - cz;
            pos3(pos.x, pos.y, pos.z);
            pos.x = pos.x - 2.0f * (30.0f * up.x);
            pos.y = pos.y - 2.0f * (30.0f * up.y);
            pos.z = pos.z - 2.0f * (30.0f * up.z);
            pos3(pos.x, pos.y, pos.z);
            pos.x = pos.x + cx;
            pos.y = pos.y + cy;
            pos.z = pos.z + cz;
            pos3(pos.x, pos.y, pos.z);
        }
        return;
    }
    n = count;
    GXBegin(0xA0, 0, 0x12);
#define KS 0.3826f
#define KC 0.9238f
#define KH 0.7071f
    {
        pos3(pos.x, pos.y, pos.z);
        GXPosition3f32(pos.x + up.x * n, pos.y + up.y * n, pos.z + up.z * n);
        pos3(pos.x + KS * side.x * n + KC * up.x * n, pos.y + KS * side.y * n + KC * up.y * n, pos.z + KS * side.z * n + KC * up.z * n);
        pos3(pos.x + KH * side.x * n + KH * up.x * n, pos.y + KH * side.y * n + KH * up.y * n, pos.z + KH * side.z * n + KH * up.z * n);
        pos3(pos.x + KC * side.x * n + KS * up.x * n, pos.y + KC * side.y * n + KS * up.y * n, pos.z + KC * side.z * n + KS * up.z * n);
        pos3(pos.x + side.x * n, pos.y + side.y * n, pos.z + side.z * n);
        pos3(pos.x + KC * side.x * n - KS * up.x * n, pos.y + KC * side.y * n - KS * up.y * n, pos.z + KC * side.z * n - KS * up.z * n);
        pos3(pos.x + KH * side.x * n - KH * up.x * n, pos.y + KH * side.y * n - KH * up.y * n, pos.z + KH * side.z * n - KH * up.z * n);
        pos3(pos.x + KS * side.x * n - KC * up.x * n, pos.y + KS * side.y * n - KC * up.y * n, pos.z + KS * side.z * n - KC * up.z * n);
        pos3(pos.x - up.x * n, pos.y - up.y * n, pos.z - up.z * n);
        pos3(pos.x - KS * side.x * n - KC * up.x * n, pos.y - KS * side.y * n - KC * up.y * n, pos.z - KS * side.z * n - KC * up.z * n);
        pos3(pos.x - KH * side.x * n - KH * up.x * n, pos.y - KH * side.y * n - KH * up.y * n, pos.z - KH * side.z * n - KH * up.z * n);
        pos3(pos.x - KC * side.x * n - KS * up.x * n, pos.y - KC * side.y * n - KS * up.y * n, pos.z - KC * side.z * n - KS * up.z * n);
        pos3(pos.x - side.x * n, pos.y - side.y * n, pos.z - side.z * n);
        pos3(pos.x - KC * side.x * n + KS * up.x * n, pos.y - KC * side.y * n + KS * up.y * n, pos.z - KC * side.z * n + KS * up.z * n);
        pos3(pos.x - KH * side.x * n + KH * up.x * n, pos.y - KH * side.y * n + KH * up.y * n, pos.z - KH * side.z * n + KH * up.z * n);
        pos3(pos.x - KS * side.x * n + KC * up.x * n, pos.y - KS * side.y * n + KC * up.y * n, pos.z - KS * side.z * n + KC * up.z * n);
        GXPosition3f32(pos.x + up.x * n, pos.y + up.y * n, pos.z + up.z * n);
    }
}

static inline void rangeLoop(s32 flag, f32 v, s32 k) {
    s32 i;
    s32 n = grGetConnectSplineNum();
    for (i = 0; i < n; i++) {
        DbCameraSplineRange* s = &dbCameraSplineRanges[i];
        if (s->start <= v && s->end >= v) {
            dbCameraDrawRangeMark(i, flag, (v - s->start) / (s->end - s->start), k);
        }
    }
}
#undef INFO
#undef RNG
void dbCameraDraw(HSD_GObj* gobj, u32 mode)
{
    CmRegion* rng;
    s32 i;
    s32 n;
    s16 k;
    f32 v;
    s16 idx;

    {
    DbCameraMenu* q = &dbCameraMenu;
    idx = q->camera;
    if (q->active == 0) {
        return;
    }
    if (q->editMode == 0) {
        return;
    }
    }
    if (mode == 2 && dbCameraSlots[idx].state != 0) {
        dbCameraDrawInterest(idx);
    }
    if (dbCameraData.pickMode == 1) {
        if (var_dbCameraSplineBlinkTimer < 30) {
            dbMapDrawConnectSplines(mode);
        } else {
            n = grGetConnectSplineNum();
            for (i = 0; i < n; i++) {
                if (i != dbCameraData.pos.id) {
                    dbMapDrawConnectSpline(i, mode);
                }
            }
        }
        if (mode == 2) {
            if (var_dbCameraSplineBlinkTimer++ > 60) {
                var_dbCameraSplineBlinkTimer = 0;
            }
        }
    } else if (dbCameraData.pickMode == 2) {
        dbMapDrawConnectSpline(dbCameraData.pos.id, mode);
    } else if (dbCameraData.pickMode == 3) {
        dbMapDrawConnectSplines(mode);
    }
    if (mode == 2 && dbCameraData.pickMode != 0) {
        if (dbCameraEditBlock.flags & 4) {
            if (dbCameraEditBlock.flags & 1) {
                rangeLoop(1, dbCameraEditBlock.p0.rate, dbCameraEditBlock.radius);
            } else {
                dbCameraDrawRangeMark(dbCameraEditBlock.p0.id, 1, dbCameraEditBlock.p0.t, dbCameraEditBlock.radius);
            }
        }
        if (dbCameraEditBlock.flags & 8) {
            if (dbCameraEditBlock.flags & 2) {
                rangeLoop(0, dbCameraEditBlock.p1.rate, dbCameraEditBlock.radius);
            } else {
                dbCameraDrawRangeMark(dbCameraEditBlock.p1.id, 0, dbCameraEditBlock.p1.t, dbCameraEditBlock.radius);
            }
        }
    }
    HSD_StateInvalidate(-1);
}

#undef CAMS
#undef B00
#undef B28
#undef BC4

void dbCameraProc(HSD_GObj* gobj)
{
    DbgWin* t;
    s32 i;
    s32 idx;
    s32 j;

    if (dbCameraMenu.editMode == 0) {
        return;
    }
    for (i = 0; i < 32; i++) {
        if (dbCameraSlots[i].state != 0) {
            break;
        }
    }
    if (i != 32) {
            if (dbCameraMenu.active == 0) {
            goto next;
        }
        t = dbCameraMenu.param;
        if (dbCameraMenu.timer > 0 && !dbCameraData.windows_hidden) {
            t->flags &= ~0x40;
            t->flags &= ~0x80;
            dbEraseAllText(t);
            dbSetCursor(t, 0, 0);
            dbPutString(t, "pos\n");
            dbPutString(t, "%9.2f\n", dbCameraSlots[i].p.eye.x);
            dbPutString(t, "%9.2f\n", dbCameraSlots[i].p.eye.y);
            dbPutString(t, "%9.2f\n", dbCameraSlots[i].p.eye.z);
            dbPutString(t, "int\n");
            dbPutString(t, "%9.2f\n", dbCameraSlots[i].p.interest.x);
            dbPutString(t, "%9.2f\n", dbCameraSlots[i].p.interest.y);
            dbPutString(t, "%9.2f\n", dbCameraSlots[i].p.interest.z);
            dbPutString(t, "fovy\n");
            dbPutString(t, "%9.2f", dbCameraSlots[i].p.fov);
            dbCameraMenu.timer--;
            goto next;
        }
    }
    t = dbCameraMenu.param;
    t->flags |= 0x40;
    t->flags |= 0x80;
    dbCameraMenu.timer = 0;
next:
    {
    DbCameraMenu* q = &dbCameraMenu;
    if (q->camera == -1) {
        return;
    }
    idx = q->camera;
    if (q->active == 0) {
        return;
    }
    }
    if (dbCameraMenu.editMode == 0) {
        return;
    }
    if (dbCameraData.var_all_regions) {
        if (dbCameraData.mode == 4) {
            if (camIsReplay(idx) != 0) {
                if (camReplayIsInRegion(dbCameraSlots[idx].slot, &dbCameraEditBlock) != 0) {
                    return;
                }
                camSwitchToObjective(idx);
                camTryClearBlendByNumber(idx);
                dbCameraData.var_region_on = 0;
            }
            for (j = 0; j < 0x100; j++) {
                if (dbCameraBlockTable[j].block != NULL &&
                    camReplayIsEnteringRegion(dbCameraSlots[idx].slot, dbCameraBlockTable[j].block) != 0) {
                    dbCameraData.cur = j;
                    dbCameraEditBlock = *dbCameraBlockTable[j].block;
                    camSwitchToReplayRegion(idx, dbCameraSlots[idx].slot, &dbCameraEditBlock);
                    camTryClearBlendByNumber(idx);
                    dbCameraData.var_region_on = 1;
                    return;
                }
            }
        } else if (camIsReplay(idx) != 0) {
            camSwitchToObjective(idx);
            camTryClearBlendByNumber(idx);
            dbCameraData.var_region_on = 0;
        }
    } else if (camIsReplay(idx) != 0) {
        if (dbCameraData.cur != -1 && camReplayIsInRegion(dbCameraSlots[idx].slot, &dbCameraEditBlock) != 0) {
            return;
        }
        camSwitchToObjective(idx);
        camTryClearBlendByNumber(idx);
        dbCameraData.var_region_on = 0;
    } else {
        if (camReplayIsEnteringRegion(dbCameraSlots[idx].slot, &dbCameraEditBlock) != 0) {
            camSwitchToReplayRegion(idx, dbCameraSlots[idx].slot, &dbCameraEditBlock);
            camTryClearBlendByNumber(idx);
            dbCameraData.var_region_on = 1;
        }
    }
}

void dbCameraCreateGObj(void) {
    HSD_GObj* gobj = GObj_Create(0x23, 0x3f, 0);
    if (gobj != NULL) {
        GObj_SetupGXLink(gobj, dbCameraDraw, 0x23, 1);
        HSD_GObj_SetupProc(gobj, dbCameraProc, 0xd);
    }
    dbCameraMenu.gobj = gobj;
}

void dbCameraSortBlocks(void) {
    s32 i;
    s32 j;
    for (i = 0; i < 0x100; i++) {
        if (dbCameraBlockTable[i].block == NULL) {
            for (j = i + 1; j < 0x100; j++) {
                if (dbCameraBlockTable[j].block != NULL) {
                    break;
                }
            }
            if (j == 0x100) {
                return;
            }
            dbCameraBlockTable[i] = dbCameraBlockTable[j];
            dbCameraBlockTable[j].block = NULL;
        }
    }
}

void dbCameraSetDist(f32 dist) {
    dbCameraData.dist = dist;
}

void dbCameraSetFovOffset(f32 fovOffset) {
    dbCameraData.fovOffset = fovOffset;
}

void dbCameraSetAngleUp(f32 angleUp) {
    dbCameraData.angleUp = angleUp;
}

void dbCameraSetAngleDown(f32 angleDown) {
    dbCameraData.angleDown = angleDown;
}

void dbCameraSetAngleLeft(f32 angleLeft) {
    dbCameraData.angleLeft = angleLeft;
}

void dbCameraSetAngleRight(f32 angleRight) {
    dbCameraData.angleRight = angleRight;
}

void dbCameraGetDate(char* buf) {
    OSCalendarTime td;
    OSTicksToCalendarTime(OSGetTime(), (OSCalendarTime*)&td);
    sprintf(buf, "%02d%02d%02d %02d%02d%02d", td.year % 100, td.mon + 1, td.mday, td.hour, td.min, td.sec);
}

char* dbCameraDefaultName = "unknown";  /* getName's fallback name (dbCameraGetCourseName) */

static inline char* getName(s32 i) {
    char** p = dbGetGroundNames();
    if (p == NULL) {
        return dbCameraDefaultName;
    }
    if (i == -1) {
        return dbCameraDefaultName;
    }
    return p[i];
}

void* dbCameraGetCourseName(s32 i)
{
    return getName(i);
}

static inline void getDate(char* buf, char* fmt) {
    OSCalendarTime td;
    OSTicksToCalendarTime(OSGetTime(), (OSCalendarTime*)&td);
    sprintf(buf, fmt, td.year % 100, td.mon + 1, td.mday, td.hour, td.min, td.sec);
}

void dbCameraCardSave(void) {
    char* c;
    char* name2;
    s32 idx;
    s32 err;
    s32 state;
    u8 chan;
    char* name;
    McDesc* rec;
    s32 n;
    char date[0x10];
    char buf2[0x80];
    char buf1[0x60];
    idx = dbCameraData.course;
    state = dbCameraData.cardState;
    chan = dbCameraData.cardChan;
    rec = &dbCameraCardDescs[idx];
    if (state == 1) {
        name = getName(idx);
        *rec = dbCameraCardDesc;
        getDate(date, "%02d%02d%02d %02d%02d%02d");
        name2 = getName(idx);
        strcpy(buf1, "cmreplay_");
        strcat(buf1, name2);
        n = strlen(buf1);
        c = buf1;
        for (; n > 0; n--, c++) {
            if (*c >= 'A' && *c <= 'Z') {
                *c += 0x20;
            }
        }
        buf1[sizeof(rec->fileName) - 1] = 0;
        strcpy(rec->fileName, buf1);
        strcpy(buf2, "エアライドリプレイカメラデータ");
        for (n = strlen(buf2); n < 0x20; n++) {
            buf2[n] = ' ';
        }
        buf2[sizeof(rec->comment)] = 0;
        strcat(buf2, name);
        strcat(buf2, " ");
        strcat(buf2, date);
        strcpy(rec->title, buf2);
        dbCameraSaveTimer = 0;
        state = 2;
    }
    if (state == 2) {
        switch (gcpmemcard_GetSlotResult(chan)) {
        case 0: {
            s32 r = gcpmemcard_EnqueueCheckSaveSpace(chan, rec);
            if (r == -1) {
                state = 7;
                err = 8;
            } else {
                dbCameraSaveTimer = 0;
                state = 4;
                dbCameraData.cardReq = r;
            }
            break;
        }
        case 10:
            state = 7;
            err = 13;
            break;
        case 9:
        case 12:
        case 13:
        case 15:
            state = 7;
            err = 11;
            break;
        case 14:
            state = 7;
            err = 9;
            break;
        case 1:
        case 11:
            if (dbCameraSaveTimer++ > 0x708) {
                state = 7;
                err = 11;
            }
            break;
        }
    }
    if (state == 3) {
        switch (gcpmemcard_GetRequestResult(dbCameraData.cardReq)) {
        case 0:
            state = 2;
            break;
        case 6:
        case 10:
        case 12:
            state = 7;
            err = 11;
            break;
        case 1:
        case 11:
            if (dbCameraSaveTimer++ > 0x708) {
                state = 7;
                err = 11;
            }
            break;
        }
    }
    if (state == 4) {
        DbCameraData* s = &dbCameraData;
        switch (gcpmemcard_GetRequestResult(s->cardReq)) {
        case 0: {
            s32 r = gcpmemcard_EnqueueSave(chan, rec);
            if (r == -1) {
                state = 7;
                err = 8;
            } else {
                s->cardReq = r;
                state = 5;
                dbCameraSaveTimer = 0;
            }
            break;
        }
        case 6: {
            s32 r = gcpmemcard_EnqueueCreateSaveFile(chan, rec);
            if (r == -1) {
                state = 7;
                err = 8;
            } else {
                s->cardReq = r;
                dbCameraSaveTimer = 0;
            }
            break;
        }
        case 5: {
            s32 r = gcpmemcard_EnqueueDeleteSaveFile(chan, rec->fileName);
            if (r == -1) {
                state = 7;
                err = 8;
            } else {
                s->cardReq = r;
                state = 3;
                dbCameraSaveTimer = 0;
            }
            break;
        }
        case 10:
        case 12:
            state = 7;
            err = 11;
            break;
        case 3:
            state = 7;
            err = 12;
            break;
        case 7:
        case 8:
            state = 7;
            err = 14;
            break;
        case 1:
        case 11:
            if (dbCameraSaveTimer++ > 0x708) {
                state = 7;
                err = 11;
            }
            break;
        }
    }
    if (state == 5) {
        DbCameraData* s = &dbCameraData;
        switch (gcpmemcard_GetRequestResult(s->cardReq)) {
        case 0: {
            s32 r = gcpmemcard_EnqueueWriteIconTable(chan, rec);
            if (r == -1) {
                err = 8;
            } else {
                s->cardReq = r;
                dbCameraSaveTimer = 0;
            }
            state = 6;
            break;
        }
        case 5:
        case 6:
        case 10:
        case 12:
            state = 7;
            err = 11;
            break;
        case 7:
            state = 7;
            err = 14;
            break;
        case 1:
        case 11:
            if (dbCameraSaveTimer++ > 0x708) {
                state = 7;
                err = 11;
            }
            break;
        }
    }
    if (state == 6) {
        switch (gcpmemcard_GetRequestResult(dbCameraData.cardReq)) {
        case 0:
            state = 7;
            err = 0;
            break;
        case 5:
        case 6:
        case 10:
        case 12:
            state = 7;
            err = 11;
            break;
        case 7:
            state = 7;
            err = 14;
            break;
        case 1:
        case 11:
            if (dbCameraSaveTimer++ > 0x708) {
                state = 7;
                err = 11;
            }
            break;
        }
    }
    if (state == 7) {
        if (err != 0) {
            if (err == 10 && dbCameraData.nofile_step != 0) {
                dbCameraData.memcard_step = dbCameraData.nofile_step;
            } else if (err == 12 && dbCameraData.broken_step != 0) {
                dbCameraData.memcard_step = dbCameraData.broken_step;
            } else {
                dbCameraData.memcard_step = 0;
                dbCameraData.err = err;
                dbCameraData.errTimer = 0x4B0;
            }
        } else {
            dbCameraData.memcard_step = dbCameraData.save_step;
        }
        state = 0;
    }
    dbCameraData.cardState = state;
}

static inline s32 passValue(s32 arg0)
{
  return arg0;
}
void dbCameraCardLoad(void)
{
  char *c;
  char *name2;
  s32 idx;
  s32 err;
  s32 state;
  u8 chan;
  char *name;
  McDesc *rec;
  s32 n;
  char date[0x10];
  char buf2[0x80];
  char buf1[0x60];
  idx = dbCameraData.course;
  chan = dbCameraData.cardChan;
  state = dbCameraData.cardState;
  rec = &dbCameraCardDescs[idx];
  OSCheckActiveThreads();
  if (state == 8)
  {
    idx = passValue(dbCameraData.course);
    name = getName(idx);
    *rec = dbCameraCardDesc;
    getDate(date, "%02d%02d%02d %02d%02d%02d");
    name2 = getName(idx);
    strcpy(buf1, "cmreplay_");
    strcat(buf1, name2);
    n = strlen(buf1);
    c = buf1;
    for (; n > 0; n--, c++)
    {
      if (((*c) >= 'A') && ((*c) <= 'Z'))
      {
        *c += 0x20;
      }
    }

    buf1[sizeof(rec->fileName) - 1] = 0;
    strcpy(rec->fileName, buf1);
    strcpy(buf2, "エアライドリプレイカメラデータ");
    for (n = strlen(buf2); n < 0x20; n++)
    {
      buf2[n] = ' ';
    }

    buf2[sizeof(rec->comment)] = 0;
    strcat(buf2, name);
    strcat(buf2, " ");
    strcat(buf2, date);
    strcpy(rec->title, buf2);
    dbCameraLoadTimer = 0;
    state = 9;
  }
  if (state == 9)
  {
    switch (gcpmemcard_GetSlotResult(chan))
    {
      case 0:
      {
        s32 r = gcpmemcard_EnqueueCheckSaveSpace(chan, rec);
        if (r == (-1))
        {
          state = 12;
          err = 8;
        }
        else
        {
          dbCameraLoadTimer = 0;
          state = 10;
          dbCameraData.cardReq = r;
        }
        break;
      }

      case 10:
        state = 12;
        err = 13;
        break;

      case 9:

      case 12:

      case 13:

      case 15:
        state = 12;
        err = 11;
        break;

      case 14:
        state = 12;
        err = 9;
        break;

      case 1:

      case 11:
        if ((dbCameraLoadTimer++) > 0x708)
      {
        state = 12;
        err = 11;
      }
        break;

    }

  }
  if (state == 10)
  {
    DbCameraData *s = &dbCameraData;
    switch (gcpmemcard_GetRequestResult(s->cardReq))
    {
      case 0:
      {
        s32 r = gcpmemcard_EnqueueLoad(chan, rec);
        if (r == (-1))
        {
          state = 12;
          err = 8;
        }
        else
        {
          s->cardReq = r;
          state = 11;
          dbCameraLoadTimer = 0;
        }
        break;
      }

      case 10:

      case 12:
        state = 12;
        err = 11;
        break;

      case 3:

      case 5:
        state = 12;
        err = 12;
        break;

      case 7:

      case 8:
        state = 12;
        err = 10;
        break;

      case 6:
        state = 12;
        err = 10;
        break;

      case 1:

      case 11:
        if ((dbCameraLoadTimer++) > 0x708)
      {
        state = 12;
        err = 11;
      }
        break;

    }

  }
  if (state == 11)
  {
    switch (gcpmemcard_GetRequestResult(dbCameraData.cardReq))
    {
      case 0:
        state = 12;
        err = 0;
        break;

      case 5:

      case 10:

      case 12:
        state = 12;
        err = 11;
        break;

      case 6:
        state = 12;
        err = 10;
        break;

      case 7:
        state = 12;
        err = 14;
        break;

      case 1:

      case 11:
        if ((dbCameraLoadTimer++) > 0x708)
      {
        state = 12;
        err = 11;
      }
        break;

    }

  }
  if (state == 12)
  {
    if (err != 0)
    {
      if ((err == 10) && (dbCameraData.nofile_step != 0))
      {
        dbCameraData.memcard_step = dbCameraData.nofile_step;
      }
      else
        if ((err == 12) && (dbCameraData.broken_step != 0))
      {
        dbCameraData.memcard_step = dbCameraData.broken_step;
      }
      else
      {
        dbCameraData.memcard_step = 0;
        dbCameraData.err = err;
        dbCameraData.errTimer = 0x4B0;
      }
    }
    else
    {
      dbCameraData.memcard_step = dbCameraData.load_step;
    }
    state = 0;
  }
  dbCameraData.cardState = state;
}

void dbCameraClearBlocks(void) {
    s32 i;
    CmRegion* b;
    for (i = 0; i < 0x100; i++) {
        if (dbCameraBlockTable[i].block != NULL && dbCameraBlockTable[i].fromData == 0) {
            HSD_ObjFree(&dbCameraData.alloc, dbCameraBlockTable[i].block);
        }
        dbCameraBlockTable[i].block = NULL;
        dbCameraBlockTable[i].fromData = 0;
    }
    dbCameraData.cur = -1;
    b = &dbCameraEditBlock;
    *b = dbCameraDefaultBlock;
    if (grGetConnectSplineNum() <= 1) {
        b->flags |= 3;
    }
}

static inline void resetCur(void) {
    CmRegion* b;
    dbCameraData.cur = -1;
    b = &dbCameraEditBlock;
    *b = dbCameraDefaultBlock;
    if (grGetConnectSplineNum() <= 1) {
        b->flags |= 3;
    }
}

static inline void clearAll(void) {
    s32 i;
    for (i = 0; i < 0x100; i++) {
        if (dbCameraBlockTable[i].block != NULL && dbCameraBlockTable[i].fromData == 0) {
            HSD_ObjFree(&dbCameraData.alloc, dbCameraBlockTable[i].block);
        }
        dbCameraBlockTable[i].block = NULL;
        dbCameraBlockTable[i].fromData = 0;
    }
    resetCur();
}

static inline void selectFirst(void) {
    s32 i;
    DbCameraEntry* tbl = dbCameraBlockTable;
    DbCameraEntry* e = tbl;
    for (i = 0; i < 0x100; e++, i++) {
        if (e->block != NULL) {
            break;
        }
    }
    if (i == 0x100) {
        resetCur();
    } else {
        dbCameraData.cur = i;
        dbCameraEditBlock = *tbl[i].block;
    }
}

s32 dbCameraUnpackBlocks(s32 id) {
    s32 i;
    s32 n = *(s32*)dbCameraCardBuffer;
    s32 ret = 0;
    CmRegion* src = (CmRegion*)(dbCameraCardBuffer + 4);

    clearAll();
    for (i = 0; i < n; i++) {
        CmRegion* b;
        dbCameraBlockTable[i].block = HSD_ObjAlloc(&dbCameraData.alloc);
        if (dbCameraBlockTable[i].block == NULL) {
            ret = 8;
            break;
        }
        *dbCameraBlockTable[i].block = *src;
        dbCameraBlockTable[i].fromData = 0;
        dbCameraBlockTable[i].block->flags |= 0x01000000;
        if (id == grGetCurrentCourseKind()) {
            if (!(src->flags & 1)) {
                DbCameraSplineRange* r = &dbCameraSplineRanges[src->p0.id];
                src->p0.rate = src->p0.t * (r->end - r->start) + r->start;
            }
            if (!(src->flags & 2)) {
                DbCameraSplineRange* r = &dbCameraSplineRanges[src->p1.id];
                src->p1.rate = src->p1.t * (r->end - r->start) + r->start;
            }
        }
        src++;
    }
    selectFirst();
    return ret;
}

s32 dbCameraSave(void) {
    DbCameraData* p = &dbCameraData;
    s32 count;
    s32 i;
    u8* buf;
    DbCameraEntry* e;

    if (p->cardState == 0) {
        memset(dbCameraCardBuffer, 0, 0x9C04);
        count = i = 0;
        buf = dbCameraCardBuffer;
        e = dbCameraBlockTable;
        for (; i < 0x100; e++, i++) {
            if (e->block != NULL) {
                count++;
            }
        }
        memcpy(buf, &count, 4);
        buf += 4;
        for (i = 0; i < 0x100; i++) {
            CmRegion* src = dbCameraBlockTable[i].block;
            if (src != NULL) {
                *(CmRegion*)buf = *src;
                ((CmRegion*)buf)->flags &= ~0x01000000;
                buf += sizeof(CmRegion);
            }
        }
        dbCameraData.memcard_step = 5;
        dbCameraData.save_step = 6;
        dbCameraData.nofile_step = 0;
        dbCameraData.broken_step = 0;
        p->cardState = 1;
        dbCameraData.course = grGetCurrentCourseKind();
        return 1;
    }
    return 0;
}

s32 dbCameraLoad(void) {
    DbCameraData* p = &dbCameraData;
    if (p->cardState == 0) {
        p->memcard_step = 5;
        p->load_step = 7;
        p->nofile_step = 0;
        p->broken_step = 0;
        p->cardState = 8;
        dbCameraData.course = grGetCurrentCourseKind();
        return 1;
    }
    return 0;
}

s32 dbCameraLoadCourse(s32 course) {
    DbCameraData* p = &dbCameraData;
    if (p->cardState == 0) {
        p->course = course;
        p->memcard_step = 10;
        p->load_step = 11;
        p->nofile_step = 9;
        p->broken_step = 13;
        p->cardState = 8;
        return 1;
    }
    return 0;
}

s32 dbCameraStartUsbConv(void) {
    DbCameraData* p = &dbCameraData;
    if (p->memcard_step == 0) {
        p->conv_course = 0;
        p->memcard_step = 8;
        return 1;
    }
    return 0;
}
