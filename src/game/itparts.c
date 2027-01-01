#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "dolphin/os/OSError.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/dobj.h"

static void SetupDObj(ItWork* info, HSD_JObj* jobj, s32 njobj, s32* pndobj, s32* pntobj)
{
    HSD_DObj* dobj;
    HSD_MObj* mobj;
    s32 n;
    HSD_TObj* tobj;
    HSD_JObj** jobjs;

            jobjs = info->joints;
    dobj = HSD_JObjGetDObj(jobj);
    HSD_JObjGetFlags(jobj);
    jobjs[njobj] = jobj;
    n = 0;
        loop:
    if (dobj != NULL) {
        if ((*pndobj) >= 16) {
            OSReport("item parts model dobj num over!(%d)\n", info->kind);
            __assert("itparts.c", 0x2C, "0");
        }
        info->parts.dobjs[(*pndobj)] = dobj;
        mobj = HSD_DObjGetMObj(dobj);
        if (mobj != NULL) {
            tobj = HSD_MObjGetTObj(mobj);
        loop2:
            if (tobj != NULL) {
                if ((*pntobj) >= 16) {
                    OSReport("item parts model tobj num over!(%d)\n", info->kind);
                    __assert("itparts.c", 0x3C, "0");
                }
                info->parts.tobjs[(*pntobj)] = tobj;
                tobj = HSD_TObjGetNext(tobj);
                (*pntobj)++;
                goto loop2;
            }
        }
        dobj = HSD_DObjGetNext(dobj);
        (*pndobj)++;
        n++;
        goto loop;
    }
    if (n >= 0x80) {
        OSReport("item dobj num over!(%d)\n", info->kind);
        __assert("itparts.c", 0x4B, "0");
    }
}

void itparts_CollectModelPartTables(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    ItWork* info;
    s32 njobj;
    s32 ndobj;
    s32 ntobj;

    info = gobj->user_data;
    jobj = gobj->hsd_obj;
    njobj = 0;
    ndobj = 0;
    ntobj = 0;
    if (info->data->model->njobj > 12) {
        OSReport("item parts num over! %d\n", info->kind);
        __assert("itparts.c", 0x5C, "0");
    }
    while (jobj != NULL) {
        info->joints[njobj] = jobj;
        if (info->data->model->groups.num != NULL) {
            SetupDObj(info, jobj, njobj, &ndobj, &ntobj);
        }
        njobj++;
        if (!(HSD_JObjGetFlags(jobj) & 0x1000) && HSD_JObjGetChild(jobj) != NULL) {
            jobj = HSD_JObjGetChild(jobj);
        } else if (HSD_JObjGetNext(jobj) != NULL) {
            jobj = HSD_JObjGetNext(jobj);
        } else {
            while (1) {
                if (HSD_JObjGetParent(jobj) == NULL) {
                    jobj = NULL;
                    break;
                }
                if (HSD_JObjGetNext(HSD_JObjGetParent(jobj)) != NULL) {
                    jobj = HSD_JObjGetNext(HSD_JObjGetParent(jobj));
                    break;
                }
                jobj = HSD_JObjGetParent(jobj);
            }
        }
    }
    if (njobj != info->data->model->njobj) {
        OSReport("item parts num not match! %d\n", info->kind);
        __assert("itparts.c", 0x82, "0");
    }
}

static void initCounts(ItWork* ip) {
    s32* p;
    s32 i;
    p = (ip->group.groups = &ip->data->model->groups)->num;
    for (i = 0; i < 3; i++) {
        if (*p > 11) {
            OSReport("item parts model num over!\n");
            __assert("itparts.c", 0x90, "0");
        }
        ip->group.dirty[i] = 1;
        Item_HideDisplayGroupChannel(&ip->group, i, &ip->parts);
        p++;
    }
}

void Item_InitDisplayGroups(HSD_GObj* gobj) {
    s32 i;
    ItWork* ip;

    ip = gobj->user_data;
    initCounts(gobj->user_data);
    if (ip->group.groups != NULL) {
        s32 k;
        for (k = 0; k < 3; k++) {
            for (i = 0; i < ip->group.groups->num[k]; i++) {
                ip->group.pairs[i].b = -2;
                ip->group.pairs[i].a = -1;
            }
        }
        Item_ResetDisplayGroupStates(gobj);
    }
}

void Item_ResetDisplayGroupStates(HSD_GObj* g) {
    ItWork* p = g->user_data;
    s32 i;
    s32 j;
    if (p->group.groups != NULL) {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < p->group.groups->num[i]; j++) {
                Item_SetDisplayGroupState(g, j, -1);
            }
        }
    }
}

void Item_SetDisplayGroupState(HSD_GObj* g, s32 i, s32 v) {
    ItWork* p = g->user_data;
    s32 j;
    if (v != p->group.pairs[i].b) {
        p->group.pairs[i].b = v;
        for (j = 0; j < 3; j++) {
            Item_HideDisplayGroupChannel(&p->group, j, &p->parts);
        }
    }
}

/* the item copy of the rider's display-group hide (as vcHideDisplayGroupChannel): hides group ch's DObjs in the part tables once. */
void Item_HideDisplayGroupChannel(ItModelGroupState* state, s32 ch, ItPartTables* tables) {
    u8* dobjs;
    s32 i;
    s32 j;
    ItModelGroupEntry* entries;
    ItModelGroupPart* part;
    s32 k;

    entries = state->groups->group[ch];
    if (entries != NULL) {
        if (state->dirty[ch] != 0) {
            for (i = 0; i < state->groups->num[ch]; i++) {
                for (j = 0; j < entries[i].count; j++) {
                    part = &entries[i].parts[j];
                    dobjs = part->dobjs;
                    for (k = 0; k < part->count; k++) {
                        HSD_DObjSetFlags(tables->dobjs[dobjs[k]], 1);
                    }
                }
            }
            state->dirty[ch] = 0;
        }
    }
}
