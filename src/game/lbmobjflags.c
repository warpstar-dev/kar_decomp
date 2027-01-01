#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "game/lbairride.h"

inline void* HSD_DObjGetMObj(HSD_DObj* d) {
    if (d != NULL) {
        return d->mobj;
    }
    return NULL;
}

inline void DObj_SetMOBJFlags(HSD_DObj* d, u32 flags) {
    HSD_MObjSetFlags(HSD_DObjGetMObj(d), flags);
}

inline HSD_DObj* HSD_DObjGetNext(HSD_DObj* d) {
    return d ? d->next : NULL;
}

void DObj_SetAllMOBJFlags(HSD_DObj* d, u32 flags) {
    if (HSD_DObjGetNext(d)) {
        DObj_SetAllMOBJFlags(HSD_DObjGetNext(d), flags);
    }
    DObj_SetMOBJFlags(d, flags);
}

inline void DObj_ClearMOBJFlags(HSD_DObj* d, u32 flags) {
    HSD_MObjClearFlags(HSD_DObjGetMObj(d), flags);
}

void DObj_ClearAllMOBJFlags(HSD_DObj* d, u32 flags) {
    if (HSD_DObjGetNext(d)) {
        DObj_ClearAllMOBJFlags(HSD_DObjGetNext(d), flags);
    }
    DObj_ClearMOBJFlags(d, flags);
}

void JObj_SetMOBJFlags(HSD_JObj* j, u32 flags) {
    HSD_DObj* d = HSD_JObjGetDObj(j);
    if (d != NULL) {
        DObj_SetAllMOBJFlags(d, flags);
    }
}

inline HSD_JObj* JObj_GetNext(HSD_JObj* j) {
    if (j == NULL) {
        return NULL;
    }
    return j->next;
}

inline HSD_JObj* JObj_GetChild(HSD_JObj* j) {
    if (j == NULL) {
        return NULL;
    }
    return j->child;
}

void JObj_SetAllMOBJFlags(HSD_JObj* j, u32 flags) {
    if (JObj_GetChild(j)) {
        JObj_SetAllMOBJFlags(JObj_GetChild(j), flags);
    }
    if (JObj_GetNext(j)) {
        JObj_SetAllMOBJFlags(JObj_GetNext(j), flags);
    }
    JObj_SetMOBJFlags(j, flags);
}

void JObj_ClearMOBJFlags(HSD_JObj* j, u32 flags) {
    HSD_DObj* d = HSD_JObjGetDObj(j);
    if (d != NULL) {
        DObj_ClearAllMOBJFlags(d, flags);
    }
}

void JObj_ClearAllMOBJFlags(HSD_JObj* j, u32 flags) {
    if (JObj_GetChild(j)) {
        JObj_ClearAllMOBJFlags(JObj_GetChild(j), flags);
    }
    if (JObj_GetNext(j)) {
        JObj_ClearAllMOBJFlags(JObj_GetNext(j), flags);
    }
    JObj_ClearMOBJFlags(j, flags);
}
