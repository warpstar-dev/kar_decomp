#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/fobj.h"
#include "game/lbanim.h"

static inline void addAnim(HSD_JObj* jobj, FigaTree* desc, FigaTrack* fd, s8 count) {
    FigaTrack* d;
    HSD_FObj* prev;
    HSD_FObj* first;
    HSD_FObj* fobj;
    s32 i;
    HSD_AObj* aobj;

    if (jobj != NULL && count != 0) {
        if (jobj->aobj != NULL) {
            HSD_AObjRemove(jobj->aobj);
        }
        aobj = HSD_AObjAlloc();
        HSD_AObjSetFlags(aobj, desc->flags);
        HSD_AObjSetRewindFrame(aobj, 0.0f);
        HSD_AObjSetEndFrame(aobj, desc->frames);
        prev = NULL;
        d = fd;
        for (i = 0; i < count; i++) {
            fobj = HSD_FObjAlloc();
            if (i == 0) {
                first = fobj;
            }
            if (prev != NULL) {
                prev->next = fobj;
            }
            prev = fobj;
            fobj->startframe = d->startframe;
            fobj->obj_type = d->obj_type;
            fobj->frac_value = d->frac_value;
            fobj->frac_slope = d->frac_slope;
            fobj->ad_head = d->ad_head;
            fobj->length = d->length;
            fobj->flags = 0;
            d++;
        }
        fobj->next = NULL;
        HSD_AObjSetFObj(aobj, first);
        jobj->aobj = aobj;
        {
            HSD_AObj* a = jobj->aobj;
            if (a != NULL && a->fobj != NULL) {
                HSD_FObj** pp;
                for (pp = &a->fobj; *pp != NULL; pp = &(*pp)->next) {
                    if ((*pp)->obj_type == 0xC) {
                        HSD_FObj* f = *pp;
                        *pp = f->next;
                        f->next = a->fobj;
                        a->fobj = f;
                        break;
                    }
                }
            }
        }
        if (desc->type & 1) {
            HSD_JObjSetFlags(jobj, 8);
        } else {
            HSD_JObjClearFlags(jobj, 8);
        }
    }
}

void lbAnim_AddTracks(HSD_JObj* jobj, FigaTree* tree, FigaTrack* track, s8 count) {
    addAnim(jobj, tree, track, count);
}

static inline HSD_JObj* GetChild(HSD_JObj* j) { return j == NULL ? NULL : j->child; }
static inline HSD_JObj* GetNext(HSD_JObj* j) { return j == NULL ? NULL : j->next; }
static inline HSD_JObj* GetParent(HSD_JObj* j) { return j == NULL ? NULL : j->parent; }

void lbAnim_AddFigaTree(HSD_JObj* jobj, FigaTree* tree) {
    s8* counts = tree->nodes;
    FigaTrack* fd = tree->tracks;
    while (jobj != NULL) {
        addAnim(jobj, tree, fd, *counts);
        fd += *counts++;
        if (!(HSD_JObjGetFlags(jobj) & JOBJ_INSTANCE) && GetChild(jobj) != NULL) {
            jobj = GetChild(jobj);
        } else if (GetNext(jobj) != NULL) {
            jobj = GetNext(jobj);
        } else {
            while (1) {
                if (GetParent(jobj) == NULL) {
                    jobj = NULL;
                    break;
                }
                if (GetNext(GetParent(jobj)) != NULL) {
                    jobj = GetNext(GetParent(jobj));
                    break;
                }
                jobj = GetParent(jobj);
            }
        }
    }
}

f32 lbAnim_GetFrames(FigaTree* tree) {
    if (tree != NULL) {
        return tree->frames;
    }
    return 0.0f;
}
