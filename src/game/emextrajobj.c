#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/emwork.h"

void Enemy_FreeExtraJObj(EmWork* p) {
    if (p->extra_jobj != NULL) {
        HSD_JObjUnref(p->extra_jobj);
        p->extra_jobj = NULL;
    }
}
