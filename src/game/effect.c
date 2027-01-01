#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/random.h"
#include "game/efglobal.h"
#include "game/effect.h"
#include "game/rider.h"
#include "game/efdata.h"
#include "game/efrequest.h"
#include "game/lbkdtree.h"
#include "game/lbquake.h"

EfGlobal efGlobal;

static inline void initAlloc(HSD_ObjAllocData* data, u32 size, u32 limit)
{
    HSD_ObjAllocInit(data, size, 4);
    HSD_ObjAllocSetNumLimit(data, limit);
    HSD_ObjAllocEnableNumLimit(data);
}

void efInitObjAllocs(void) {
    void* tmp[64];
    int i;
    int j;

    initAlloc(&efGlobal.gobj_data_alloc, 0x98, 0x100);
    initAlloc(&efGlobal.obj_alloc, 0x68, 0x200);
    initAlloc(&efGlobal.alt_obj_alloc, 0x68, 0x40);
    memset(efGlobal.kind_tbl, 0, 0x34);
    efGlobal.tbl = HSD_Alloc(0x1030);
    for (i = 0; i < EfGroup_Max; i++) {
        efGlobal.tbl[i].used = 0;
        efGlobal.tbl[i].var_hidden = 0;
        efGlobal.tbl[i].linkNo = 0;
        efGlobal.tbl[i].only = 0;
    }
    efGlobal.group_ix = 0;
    efGlobal.group_count = 0;
    efGlobal.ps_link_used = 0;
    efGlobal.dispLinkMask = -1;
    efGlobal.cur_gobj = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 16; j++) {
            (&efGlobal.effect_top[i * 16])[j] = 0;
            (&efGlobal.cur[i * 16])[j] = 0;
        }
    }
    efGlobal.counter = 0;
    efGlobal.cur_group = 0;
    efGlobal.assemblyGObj = 0;
    for (i = 0; i < 64; i++) {
        tmp[i] = efAllocObj(1);
    }
    for (i = 0; i < 64; i++) {
        efFreeObj(tmp[i]);
    }
    efGlobal.ptclHidden = 0;
    efGlobal.modelHidden = 0;
    efGlobal.x260 = 1;
}

s32 var_efHooksDisabled;

void efInitMenu(void) {
    efInitObjAllocs();
    psInitParticle(0x100);
    psInitGenerator(0x20);
    psInitAppSRT(0x20, 0x80);
    HSD_JObjSetJSoundCallback(efLib_Cb_SPtcl);
    HSD_JObjSetDPtclCallback(efLib_Cb_DPtcl);
    HSD_JObjSetPtclTargetCallback(psSetPointJObjNodup);
    if (var_efHooksDisabled != 0) {
        HSD_JObjSetJSoundCallback(NULL);
        HSD_JObjSetDPtclCallback(NULL);
    }
    var_psChildGeneratorCallback = efOnChildGenerator;
    efLoadPtclMenu();
    efLoadPtclVehicle();
    efCreateMenuPtclDisp();
}

void efInitVehicle(void) {
    efInitObjAllocs();
    psInitParticle(0x100);
    psInitGenerator(0x20);
    psInitAppSRT(0x20, 0x80);
    HSD_JObjSetJSoundCallback(efLib_Cb_SPtcl);
    HSD_JObjSetDPtclCallback(efLib_Cb_DPtcl);
    HSD_JObjSetPtclTargetCallback(psSetPointJObjNodup);
    if (var_efHooksDisabled != 0) {
        HSD_JObjSetJSoundCallback(NULL);
        HSD_JObjSetDPtclCallback(NULL);
    }
    var_psChildGeneratorCallback = efOnChildGenerator;
    efLoadPtclVehicle();
    efCreateMenuPtclDisp();
}

void efInit(void) {
    efInitObjAllocs();
    psInitParticle(0x100);
    psInitGenerator(0x20);
    psInitAppSRT(0x20, 0x80);
    HSD_JObjSetJSoundCallback(efLib_Cb_SPtcl);
    HSD_JObjSetDPtclCallback(efLib_Cb_DPtcl);
    HSD_JObjSetPtclTargetCallback(psSetPointJObjNodup);
    if (var_efHooksDisabled != 0) {
        HSD_JObjSetJSoundCallback(NULL);
        HSD_JObjSetDPtclCallback(NULL);
    }
    var_psChildGeneratorCallback = efOnChildGenerator;
    efLoadPtclVehicle();
    efLoadCommon();
    lbQuakeInit();
    efCreateModelDisp();
    efCreatePtclDisp();
}

void efInitEnemy(void) {
    efLoadEnemy();
}

void efInitStage(s32 kind) {
    efLoadStage(kind);
}

void efInitEnding(void) {
    efInitObjAllocs();
    psInitParticle(0x100);
    psInitGenerator(0x20);
    psInitAppSRT(0x20, 0x80);
    HSD_JObjSetJSoundCallback(efLib_Cb_SPtcl);
    HSD_JObjSetDPtclCallback(efLib_Cb_DPtcl);
    HSD_JObjSetPtclTargetCallback(psSetPointJObjNodup);
    if (var_efHooksDisabled != 0) {
        HSD_JObjSetJSoundCallback(NULL);
        HSD_JObjSetDPtclCallback(NULL);
    }
    var_psChildGeneratorCallback = efOnChildGenerator;
    efLoadEnding();
    efCreateEndingPtclDisp();
}

void efInitEnding2d(void) {
    efInitObjAllocs();
    psInitParticle(0x100);
    psInitGenerator(0x20);
    psInitAppSRT(0x20, 0x80);
    HSD_JObjSetJSoundCallback(efLib_Cb_SPtcl);
    HSD_JObjSetDPtclCallback(efLib_Cb_DPtcl);
    HSD_JObjSetPtclTargetCallback(psSetPointJObjNodup);
    if (var_efHooksDisabled != 0) {
        HSD_JObjSetJSoundCallback(NULL);
        HSD_JObjSetDPtclCallback(NULL);
    }
    var_psChildGeneratorCallback = efOnChildGenerator;
    efLoadEnding2d();
    efCreateEndingPtclDisp();
}

void efCreateAssemblyDisp(void) {
    efGlobal.assemblyGObj = efCreateAssemblyGObj();
}

void efFreeAssemblyDisp(void) {
    EfGlobal* w = &efGlobal;
    if (w->assemblyGObj != NULL) {
        HSD_GObjFree(w->assemblyGObj);
        w->assemblyGObj = NULL;
    }
}

static void efProcPtcl(HSD_GObj* gobj) {
    psInterpretParticles(0);
    psUpdateGenerators(0);
}

static void efProcPtclAssembly(HSD_GObj* gobj) {
    psInterpretParticles(0xFFFD0000);
    psUpdateGenerators(0xFFFD0000);
}

void efCreateModelDisp(void) {
    GObj_SetupGXLink(GObj_Create(0x19, 0x10, 0), efDrawModels, 0xC, 1);
    GObj_SetupGXLink(GObj_Create(0x19, 0x10, 0), efDrawModelsNoFog, 0xE, 1);
}

void efCreatePtclDisp(void) {
    HSD_GObj* g = GObj_Create(0x19, 0x10, 0);
    GObj_SetupGXLink(g, efDrawPtcl, 0xD, 1);
    HSD_GObj_SetupProc(g, efProcPtcl, 0xC);

}

void efCreateMenuPtclDisp(void) {
    HSD_GObj* g = GObj_Create(0x27, 0x1F, 0);
    GObj_SetupGXLink(g, efDrawMenuPtcl, 0xD, 0);
    HSD_GObj_SetupProc(g, efProcPtcl, 0);

}

HSD_GObj* efCreateAssemblyGObj(void) {
    HSD_GObj* g = GObj_Create(0x19, 0x21, 0);
    GObj_SetupGXLink(g, efDrawAssemblyPtcl, 0x1A, 1);
    HSD_GObj_SetupProc(g, efProcPtclAssembly, 0xC);
    return g;
}

void efCreateEndingPtclDisp(void) {
    HSD_GObj* g = GObj_Create(0x19, 0x10, 0);
    GObj_SetupGXLink(g, efDrawEndingPtcl, 0xD, 1);
    HSD_GObj_SetupProc(g, efProcPtcl, 0xC);

}

EfUser* efAllocUser(void) {
    return HSD_ObjAlloc(&efGlobal.gobj_data_alloc);
}

void efFreeUser(void* user_data) {
    EfUser* eup = user_data;
    if (eup->x90 != NULL) {
        HSD_Free(eup->x90);
    }
    HSD_ObjFree(&efGlobal.gobj_data_alloc, eup);
}

void efInitUser(EfUser* eup, s32 kind, struct HSD_GObj* gobj) {
    eup->kind = kind;
    eup->gobj = gobj;
    eup->ep = 0;
    eup->kill_at_end = 0;
    if (HSD_GObj_CurrentInvokedSLink >= 7 && HSD_GObj_CurrentInvokedSLink < 11) {
        eup->b80 = 1;
    } else {
        eup->b80 = 0;
    }
    eup->var_fog = 0;
    eup->anim_index = -1;
    eup->anim_proc = 0;
    eup->proc = 0;
    eup->flags = 0;
    eup->jobj = 0;
    eup->cobj = 0;
    eup->ofs.x = eup->ofs.y = eup->ofs.z = 0.0f;
    eup->scale = 1.0f;
    eup->x90 = 0;
    eup->only = 0;
    eup->except = 0;
}

#define HASH(id) ((u16)((id) & 0xFFFF) % 32)

s32 efUnrefObj(EfObj* o) {
    EfObj* prev;
    s32 r = 0;
    o->ref_count--;
    if (o->ref_count == 0) {
        if ((o->is_model && o->u.gobj == NULL) || (!o->is_model && o->u.gen.gp == NULL)) {
            if (o->parent != NULL) {
                efUnrefObj(o->parent);
            }
            effect_FindEntryByOwnerKey(o->id, &prev);
            efUnlinkObj(o, prev);
            efFreeObj(o);
            r = 1;
        }
    }
    return r;
}

void efSetParent(EfObj* o, EfObj* parent) {
    o->parent = parent;
    o->group = parent->group;
    o->jobj_no = parent->jobj_no;
    o->jobj = parent->jobj;
    parent->ref_count++;
}

void efUnlinkObj(EfObj* ep, EfObj* before) {
    s32 key = HASH(ep->id);
    if (before != NULL) {
        if (before->next != ep) {
            __assert("effect.c", 0x28D, "before->next==ep");
        }
        before->next = ep->next;
    } else {
        if (efGlobal.effect_top[key] != ep) {
            __assert("effect.c", 0x292, "efGlobal.effect_top[key]==ep");
        }
        efGlobal.effect_top[key] = ep->next;
    }
    if (efGlobal.cur[key] == ep) {
        efGlobal.cur[key] = before;
    }
    efGlobal.count[key]--;
}

EfObj* effect_FindEntryByOwnerKey(u64 id, EfObj** prevp) {
    EfObj* prev;
    EfObj* o;
    if (id == 0) {
        return NULL;
    }
    prev = NULL;
    o = efGlobal.effect_top[HASH(id)];
    while (o != NULL) {
        if (o->id == id) {
            if (prevp != NULL) {
                *prevp = prev;
            }
            return o;
        }
        prev = o;
        o = o->next;
    }
    return NULL;
}

EfObj* efAllocObj(s32 alt) {
    EfObj* o;
    u32 n;
    if (alt) {
        o = HSD_ObjAlloc(&efGlobal.alt_obj_alloc);
    } else {
        o = HSD_ObjAlloc(&efGlobal.obj_alloc);
    }
    if (o != NULL) {
        n = efGlobal.counter + 1;
        efGlobal.counter = n;
        while (n == 0) {
            n++;
        }
        efGlobal.counter = n;
        o->alt_alloc = alt;
        o->id = ((u64)n << 18) | ((u64)n & 0x3FFFF);
        o->kind = -1;
        o->group = -1;
        o->parent = NULL;
        o->ref_count = 0;
        o->ply = 5;
        o->owner = 0;
        o->jobj = 0;
        o->jobj_no = 0;
        o->c80 = 0;
        o->c40 = 0;
        o->c20 = 0;
        o->x50 = NULL;
        o->on_child = NULL;
        o->on_destroy = NULL;
        o->is_model = 1;
        o->u.gobj = NULL;
        o->quake_src = 0;
        o->no_fog = 0;
        o->var_anim_held = 0;
    }
    return o;
}

static inline void EfInsert(EfObj* o)
{
    s32 h = HASH(o->id);

    if (efGlobal.cur[h] == NULL || efGlobal.cur[h]->next == NULL) {
        if (efGlobal.effect_top[h] != NULL) {
            o->next = efGlobal.effect_top[h]->next;
            efGlobal.effect_top[h]->next = o;
        } else {
            o->next = NULL;
            efGlobal.effect_top[h] = o;
        }
    } else {
        o->next = efGlobal.cur[h]->next->next;
        efGlobal.cur[h]->next->next = o;
    }
    efGlobal.count[h]++;
}

static inline void* alloc(HSD_ObjAllocData* arg0)
{
    return HSD_ObjAlloc(arg0);
}

EfObj* efCreatePtclObj(s32 kind, HSD_Generator* gp, s32 group, s32 alt)
{
    EfObj* o;
    u32 n;
    void* new_var;
    new_var = (void*)0;

    if (gp != new_var) {

    if (alt) {
        o = alloc(&efGlobal.alt_obj_alloc);
    } else {
        o = alloc(&efGlobal.obj_alloc);
    }
    if (o != new_var) {
        n = efGlobal.counter + 1;
        efGlobal.counter = n;
        while (n == 0) {
            n++;
        }
        efGlobal.counter = n;
        o->alt_alloc = alt;
        o->id = ((u64)n << 18) | ((u64)n & 0x3FFFF);
        o->kind = -1;
        o->group = -1;
        o->parent = new_var;
        o->ref_count = 0;
        o->ply = 5;
        o->owner = 0;
        o->jobj = 0;
        o->jobj_no = 0;
        o->c80 = 0;
        o->c40 = 0;
        o->c20 = 0;
        o->x50 = new_var;
        o->on_child = new_var;
        o->on_destroy = new_var;
        o->is_model = 1;
        o->u.gobj = new_var;
        o->quake_src = 0;
        o->no_fog = 0;
        o->var_anim_held = 0;
    }
        if (o != new_var) {
        o->kind = kind;
        o->group = group;
        o->is_model = 0;
        o->u.gen.gp = gp;
        o->user_gobj = new_var;
        o->id = (o->id & ~0x3FFFFULL) | (u32)gp->idnum;
        EfInsert(o);
    }
        return o;
    }
    return new_var;
}

EfObj* efCreateModelObj(s32 kind, struct HSD_GObj* gobj, s32 group, s32 alt)
{
    EfObj* o;
    u32 n;
    void* new_var;
    new_var = (void*)0;

    if (gobj != new_var) {

    if (alt) {
        o = alloc(&efGlobal.alt_obj_alloc);
    } else {
        o = alloc(&efGlobal.obj_alloc);
    }
    if (o != new_var) {
        n = efGlobal.counter + 1;
        efGlobal.counter = n;
        while (n == 0) {
            n++;
        }
        efGlobal.counter = n;
        o->alt_alloc = alt;
        o->id = ((u64)n << 18) | ((u64)n & 0x3FFFF);
        o->kind = -1;
        o->group = -1;
        o->parent = new_var;
        o->ref_count = 0;
        o->ply = 5;
        o->owner = 0;
        o->jobj = 0;
        o->jobj_no = 0;
        o->c80 = 0;
        o->c40 = 0;
        o->c20 = 0;
        o->x50 = new_var;
        o->on_child = new_var;
        o->on_destroy = new_var;
        o->is_model = 1;
        o->u.gobj = new_var;
        o->quake_src = 0;
        o->no_fog = 0;
        o->var_anim_held = 0;
    }
        if (o != new_var) {
        o->kind = kind;
        o->group = group;
        o->is_model = 1;
        o->u.gobj = gobj;
        EfInsert(o);
    }
        return o;
    }
    return new_var;
}

void efFreeObj(EfObj* o) {
    if (o->alt_alloc) {
        HSD_ObjFree(&efGlobal.alt_obj_alloc, o);
    } else {
        HSD_ObjFree(&efGlobal.obj_alloc, o);
    }
}

EfObj* efFindObjByGenerator(HSD_Generator* gp, EfObj** prevp) {
    EfObj* prev;
    EfObj* o;
    prev = NULL;
    o = efGlobal.effect_top[HASH((u64)gp->idnum)];
    while (o != NULL) {
        if (o->is_model == 0 && o->u.gen.gp == gp) {
            if (prevp != NULL) {
                *prevp = prev;
            }
            return o;
        }
        prev = o;
        o = o->next;
    }
    return NULL;
}

static inline void efFind(u64 id, EfObj** prevp) {
    EfObj* prev;
    EfObj* o;
    if (id == 0) {
        return;
    }
    prev = NULL;
    o = efGlobal.effect_top[HASH(id)];
    while (o != NULL) {
        if (o->id == id) {
            *prevp = prev;
            return;
        }
        prev = o;
        o = o->next;
    }
}

void effect_DestroyEntry(EfObj* o, EfObj* prev, s32 flag) {
    if (o->on_destroy != NULL) {
        o->on_destroy(o, prev);
    }
    if (o->is_model) {
        if (o->u.gobj != NULL) {
            JObj_SetupMatrixAll(o->u.gobj->hsd_obj);
            HSD_GObjFree(o->u.gobj);
        }
        if (o->quake_src != 0) {
            lbQuakeFreeSrc(o->quake_src);
        }
        if (o->ref_count != 0) {
            o->u.gobj = NULL;
        } else {
            if (o->parent != NULL && efUnrefObj(o->parent) != 0) {
                efFind(o->id, (EfObj**)&prev);
            }
            efUnlinkObj(o, prev);
            if (o->alt_alloc) {
                HSD_ObjFree(&efGlobal.alt_obj_alloc, o);
            } else {
                HSD_ObjFree(&efGlobal.obj_alloc, o);
            }
        }
    } else if (o->u.gen.gp != NULL) {
        u16 id = o->u.gen.gp->idnum;
        if (flag) {
            psKillFamily(id, 0);
        }
        psKillGeneratorByID(id);
    }
}

static inline s32 efValid(s32 i) {
    s32 r = 0;
    if (i > EfGroup_None && i < EfGroup_Max) {
        r = 1;
    }
    return r;
}

s32 efGetGroupLinkNo(s32 group) {
    if (efGlobal.assemblyGObj != NULL) {
        return 1;
    }
    if (!efValid(group)) {
        __assert("effect.c", 0x3B6, "group>EfGroup_None&&group<EfGroup_Max");
    }
    return efGlobal.tbl[group].linkNo;
}

s32 efIsGroupHidden(s32 group) {
    if (!efValid(group)) {
        __assert("effect.c", 0x3CA, "group>EfGroup_None&&group<EfGroup_Max");
    }
    return efGlobal.tbl[group].var_hidden;
}

void efSetOnlyCObj(EfObj* o, struct HSD_CObj* cobj) {
    if (o->is_model) {
        ((EfUser*)o->u.gobj->user_data)->only = cobj;
    }
}

void efSetNoFog(EfObj* o) {
    o->no_fog = 1;
}

f32 efRandf(void) {
    return HSD_Randf();
}
