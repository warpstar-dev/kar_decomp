#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnSelectSelruleNum(void) {
    HSD_GObj* g = mnGetGlobal()->selrule.num.gobj[0];
    if (g != NULL) {
        MnSelruleNumPanel* m = g->user_data;
        Vec3 v;
        m->alt_position = 1;
        mnSelruleGetCursorPos(m->row, m->col, m->alt_position, &v);
        HSD_JObjSetTranslate(g->hsd_obj, &v);
    }
}

void mnDeselectSelruleNum(void) {
    HSD_GObj* g = mnGetGlobal()->selrule.num.gobj[0];
    if (g != NULL) {
        MnSelruleNumPanel* m = g->user_data;
        Vec3 v;
        m->alt_position = 0;
        mnSelruleGetCursorPos(m->row, m->col, m->alt_position, &v);
        HSD_JObjSetTranslate(g->hsd_obj, &v);
    }
}

void mnSetSelruleNumValue(s32 value, s8 digit) {
    HSD_GObj* g = mnGetGlobal()->selrule.num.gobj[0];
    if (g != NULL) {
        MnSelruleNumPanel* m = g->user_data;
        m->value = value;
        m->digit = digit;
        if (m->value <= 0) {
            HSD_JObjSetFlagsAll(m->ones_jobj, 0x10);
            HSD_JObjSetFlagsAll(m->tens_jobj, 0x10);
            HSD_JObjSetFlagsAll(m->digit_jobj, 0x10);
            HSD_JObjClearFlagsAll(m->empty_jobj, 0x10);
        } else {
            HSD_JObjClearFlagsAll(m->ones_jobj, 0x10);
            HSD_JObjClearFlagsAll(m->tens_jobj, 0x10);
            HSD_JObjClearFlagsAll(m->digit_jobj, 0x10);
            HSD_JObjSetFlagsAll(m->empty_jobj, 0x10);
            if (m->value >= 10) {
                JObj_SetFrameAndRate(m->tens_jobj, (m->value % 100) / 10, 0.0f);
            } else {
                HSD_JObjSetFlagsAll(m->tens_jobj, 0x10);
            }
            JObj_SetFrameAndRate(m->ones_jobj, m->value % 10, 0.0f);
            JObj_SetFrameAndRate(m->digit_jobj, m->digit, 0.0f);
        }
    }
}

static void mnSelruleNumThink(HSD_GObj* gobj) {
    MnSelruleNumPanel* m = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 v;
    HSD_JObjAnimAll(jobj);
    mnSelruleGetCursorPos(m->row, m->col, m->alt_position, &v);
    HSD_JObjSetTranslate(jobj, &v);
}

void mnLoadSelruleNumSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.num, "ScMenSelruleNum_scene_models", 0);
}

#define K0 0.0f

void mnCreateSelruleNum(s8 row, s8 col, s8 value, s8 digit)
{
    MnGlobal* ctx = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelruleNumPanel* panel;
    Vec3 pos;

    gobj = mnCreateElementGObj((*ctx->selrule.num.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelruleNumThink, 2);
    mnAddAnim(jobj, *ctx->selrule.num.scene_models, K0, K0);

    panel = mnAddElementData(gobj, 0xA9);
    panel->row = row;
    panel->col = col;
    panel->value = value;
    panel->digit = digit;
    panel->alt_position = 0;
    panel->tens_jobj = GObj_GetJObjAtIndex(gobj, 3);
    panel->ones_jobj = GObj_GetJObjAtIndex(gobj, 2);
    panel->digit_jobj = GObj_GetJObjAtIndex(gobj, 4);
    panel->empty_jobj = GObj_GetJObjAtIndex(gobj, 1);
    if (panel->value <= 0) {
        HSD_JObjSetFlagsAll(panel->ones_jobj, 0x10);
        HSD_JObjSetFlagsAll(panel->tens_jobj, 0x10);
        HSD_JObjSetFlagsAll(panel->digit_jobj, 0x10);
        HSD_JObjClearFlagsAll(panel->empty_jobj, 0x10);
    } else {
        HSD_JObjClearFlagsAll(panel->ones_jobj, 0x10);
        HSD_JObjClearFlagsAll(panel->tens_jobj, 0x10);
        HSD_JObjClearFlagsAll(panel->digit_jobj, 0x10);
        HSD_JObjSetFlagsAll(panel->empty_jobj, 0x10);
        if (panel->value >= 10) {
            JObj_SetFrameAndRate(panel->tens_jobj, (panel->value % 100) / 10, K0);
        } else {
            HSD_JObjSetFlagsAll(panel->tens_jobj, 0x10);
        }
        JObj_SetFrameAndRate(panel->ones_jobj, panel->value % 10, K0);
        JObj_SetFrameAndRate(panel->digit_jobj, panel->digit, K0);
    }
    mnSelruleGetCursorPos(row, col, panel->alt_position, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    ctx->selrule.num.gobj[0] = gobj;
}

void mnDestroySelruleNum(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.num.gobj[0] != NULL) {
        HSD_GObjFree(d->selrule.num.gobj[0]);
        d->selrule.num.gobj[0] = NULL;
    }
}
