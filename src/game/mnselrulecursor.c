#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnShowSelruleCursorPrimary(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.cursor.gobj[0] != 0) {
        HSD_JObjClearFlagsAll(((MnSelruleCursorPanel*)d->selrule.cursor.gobj[0]->user_data)->primary_jobj, 0x10);
    }
}

void mnHideSelruleCursorPrimary(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.cursor.gobj[0] != 0) {
        HSD_JObjSetFlagsAll(((MnSelruleCursorPanel*)d->selrule.cursor.gobj[0]->user_data)->primary_jobj, 0x10);
    }
}

void mnShowSelruleCursorSecondary(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.cursor.gobj[0] != 0) {
        HSD_JObjClearFlagsAll(((MnSelruleCursorPanel*)d->selrule.cursor.gobj[0]->user_data)->secondary_jobj, 0x10);
    }
}

void mnHideSelruleCursorSecondary(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.cursor.gobj[0] != 0) {
        HSD_JObjSetFlagsAll(((MnSelruleCursorPanel*)d->selrule.cursor.gobj[0]->user_data)->secondary_jobj, 0x10);
    }
}

void mnSetSelruleCursorFrame(s8 anim_frame) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selrule.cursor.gobj[0];
    if (gobj != NULL) {
        ((MnSelruleCursorPanel*)gobj->user_data)->anim_frame = anim_frame;
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, anim_frame, *d->selrule.cursor.scene_models, 0.0f, 1.0f);
    }
}

void mnSetSelruleCursorPos(s8 row, s8 col, s8 c)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selrule.cursor.gobj[0];
    if (gobj != NULL) {
        MnSelruleCursorPanel* user = gobj->user_data;
        HSD_JObj* jobj = gobj->hsd_obj;
        Vec3 pos;
        Vec3 scale;
        user->row = row;
        user->col = col;
        user->cursor_kind = c + 1;
        mnSelruleGetCursorPos(user->row, user->col, user->cursor_kind, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        mnGetSelruleCposScale(user->row, user->col, &scale);
        HSD_JObjSetScale(jobj, &scale);
    }
}

void mnSelRuleShowCursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.cursor.gobj[0] != NULL) {
        mnShowElement(d->selrule.cursor.gobj[0]);
    }
}

void mnSelRuleHideCursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.cursor.gobj[0] != NULL) {
        mnHideElement(d->selrule.cursor.gobj[0]);
    }
}

void mnSelruleCursorThink(HSD_GObj* gobj)
{
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelruleCursorPanel* user = gobj->user_data;
    Vec3 pos;
    Vec3 scale;

    HSD_JObjAnimAll(jobj);
    mnSelruleGetCursorPos(user->row, user->col, user->cursor_kind, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetSelruleCposScale(user->row, user->col, &scale);
    HSD_JObjSetScale(jobj, &scale);
}

void mnLoadSelruleCursorSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.cursor, "ScMenSelruleCursor_scene_models", 0);
}

void mnCreateSelruleCursor(s8 row, s8 col, s8 c, s8 anim_frame)
{
    MnGlobal* gd = mnGetGlobal();
    HSD_GObj* obj = mnCreateElementGObj((*gd->selrule.cursor.scene_models)->joint);
    HSD_JObj* jobj = obj->hsd_obj;
    MnSelruleCursorPanel* ud;
    Vec3 pos;
    Vec3 scale;

    HSD_GObj_SetupProc(obj, mnSelruleCursorThink, 2);
    JObj_AddAnimSetFrameAndRate(jobj, anim_frame, *gd->selrule.cursor.scene_models,
                0.0f, 1.0f);
    ud = mnAddElementData(obj, 0xAB);
    ud->secondary_jobj = GObj_GetJObjAtIndex(obj, 5);
    ud->primary_jobj = GObj_GetJObjAtIndex(obj, 3);
    ud->row = row;
    ud->col = col;
    ud->cursor_kind = c + 1;
    ud->anim_frame = anim_frame;
    mnSelruleGetCursorPos(ud->row, ud->col, ud->cursor_kind, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetSelruleCposScale(ud->row, ud->col, &scale);
    HSD_JObjSetScale(jobj, &scale);
    gd->selrule.cursor.gobj[0] = obj;
}

void mnDestroySelruleCursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.cursor.gobj[0] != NULL) {
        HSD_GObjFree(d->selrule.cursor.gobj[0]);
        d->selrule.cursor.gobj[0] = NULL;
    }
}
