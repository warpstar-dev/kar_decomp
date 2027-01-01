#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/archive.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/mnglobal.h"

void mnMemIconThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

static inline HSD_GObj* make_model(HSD_Joint* joint, struct HSD_AnimJoint* animjoint, struct HSD_MatAnimJoint* matanim)
{
    HSD_GObj* gobj = GObj_Create(0x1D, 0x1C, 0);
    HSD_JObj* jobj = HSD_JObjLoadJoint(joint);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, HSD_GObj_JObjCallback, 0x1E, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    jobj = gobj->hsd_obj;
    HSD_JObjAddAnimAll(jobj, animjoint, matanim, NULL);
    HSD_JObjReqAnimAll(jobj, 0.0f);
    return gobj;
}

HSD_GObj* mnCreateMemIcon(void)
{
    SceneDesc* scene;
    HSD_Archive* arch;
    HSD_GObj* gobj;
    HSD_Joint* joint;
    struct HSD_AnimJoint* animjoint;
    struct HSD_MatAnimJoint* matanim;
    DynamicModelDesc* set;

    lbArchive_LoadGameFile(&arch, "MnMemIconAll.dat");
    lbArchive_LoadSections(arch, &scene, "ScMenMcard_scene_data", 0);
    gobj = GObj_Create(0x1D, 0x1C, 0);
    GObj_AddObject(gobj, HSD_GObj_CameraKind, HSD_CObjLoadDesc(scene->cameras->desc));
    GObj_SetupGXLinkMax(gobj, GObj_RenderCamera, 6);
    gobj->gxlink_prios = 0x40000000;
    set = (DynamicModelDesc*)scene->models[0];
    joint = set->joint;
    animjoint = set->anims[0];
    matanim = set->matanims[0];
    gobj = make_model(joint, animjoint, matanim);
    HSD_GObj_SetupProc(gobj, mnMemIconThink, 0);
    mnHideMemIcon(gobj);
    return gobj;
}

void mnHideMemIcon(HSD_GObj* gobj)
{
    HSD_JObjSetFlagsAll(gobj->hsd_obj, 0x10);
}

void mnShowMemIcon(HSD_GObj* gobj)
{
    HSD_JObjClearFlagsAll(gobj->hsd_obj, 0x10);
}
