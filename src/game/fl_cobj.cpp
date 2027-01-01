#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/fl_cobj.h"

Vec FL_CObj_ProjectPos(const FL_CObj* cam, const Vec3& pos)
{
    Mtx44 m;
    f32 projection[7];
    f32 viewport[6];
    HSD_CObj* c = cam->cobj;
    C_MTXPerspective(m, c->projection_param.perspective.fov, c->projection_param.perspective.aspect, c->near, c->far);
    projection[0] = 0.0f;
    projection[1] = m[0][0];
    projection[2] = m[0][2];
    projection[3] = m[1][1];
    projection[4] = m[1][2];
    projection[5] = m[2][2];
    projection[6] = m[2][3];
    viewport[0] = cam->cobj->viewport.xmin;
    viewport[1] = cam->cobj->viewport.ymin;
    viewport[2] = cam->cobj->viewport.xmax - cam->cobj->viewport.xmin;
    viewport[3] = cam->cobj->viewport.ymax - cam->cobj->viewport.ymin;
    viewport[4] = 0.0f;
    viewport[5] = 1.0f;
    Vec screen;
    GXProject(pos.x, pos.y, pos.z, HSD_CObjGetViewingMtxPtr(cam->cobj), projection, viewport, &screen.x, &screen.y, &screen.z);
    return screen;
}
