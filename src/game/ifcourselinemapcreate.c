#include "types.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/ifwork.h"
#include "game/iflib.h"

void ifCreateCourseLineMap(s32 kind) {
    IfWork* w;
    HSD_GObj* gobj;
    IfData* d;

    w = ifGetWork();
    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gobj, ifCourseLineMapGX, 0x13, 1);
    HSD_GObj_SetupProc(gobj, fn_ifCourseLineMapNoopProc, 0x14);
    d = ifAddData(gobj, 0x10, 0, 0);
    d->u.courseline.kind = kind;
    d->u.courseline.scale = 0.05f;
    ifCourseLineMapBuildLines(d);
    w->course_line_map = gobj;
}

void ifDestroyCourseLineMap(void) {
    IfWork* w;
    IfData* d;
    s32 i;

    w = ifGetWork();
    if (w->course_line_map != NULL) {
        d = w->course_line_map->user_data;
        for (i = 0; i < 50; i++) {
            if (d->u.courseline.lines[i] != NULL) {
                HSD_ObjFree(&ifData_alloc_data, d->u.courseline.lines[i]);
            }
        }
        ifDestroyGObj(w->course_line_map);
        w->course_line_map = NULL;
    }
}
