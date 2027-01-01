#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/fog.h"
#include "game/lbarealight.h"
#include "game/grglobal.h"
#include "game/grfog.h"
#include "game/grairglider.h"
#include "game/cmglobal.h"

static inline void setEnt(GrFogWork* c, GrFogEntry* ent, GXColor* color, f32 start, f32 end, GXColor* sky_color, LbAreaLightGlobalDesc* light) {
    c->ent = ent;
    if (c->ent != NULL) {
        c->frame = 0;
        c->color = *color;
        c->start = start;
        c->end = end;
        c->sky_color_from = *sky_color;
        c->light = *light;
        lbarealight_SetTypeEnabled(3, c->ent->area_light_on);
    }
}

void grApplyFogEntry(GrGlobal* gp) {
    GrFogEntryTbl* list = gp->data->fog->entry;
    GrFogWork* c = gp->fog->user_data;
    if (list != NULL) {
        GrFogEntry* e = &list->data[c->idx];
        setEnt(c, e, &e->color, e->start, e->end, &e->sky_color, &e->light);
        c->sky_color = e->sky_color;
    } else {
        setEnt(c, NULL, NULL, 0.0f, 0.0f, NULL, NULL);
    }
}

void grfog_StartFade(GrGlobal* gp, s32 idx) {
    HSD_Fog* o;
    GrFogWork* c;
    GrFogEntry* e;
    GXColor v;
    f32 a;
    f32 b;
    if (idx != -1) {
        o = gp->fog->hsd_obj;
        c = gp->fog->user_data;
        e = &gp->data->fog->entry->data[idx];
        v = HSD_FogGetColor(o);
        a = o != NULL ? o->start : -1.0f;
        b = o != NULL ? o->end : -1.0f;
        grStartFade(gp, &e->fade, e->frames);
        setEnt(c, e, &v, a, b, &c->sky_color, &c->ent->light);
    }
}

void grfog_StartDefaultFade(GrGlobal* gp) {
    GrFogWork* c;
    s32 idx;
    GrFogEntry* e;
    HSD_Fog* o;
    GXColor v;
    f32 a;
    f32 b;
    c = gp->fog->user_data;
    idx = c->idx;
    if (idx != -1) {
        o = gp->fog->hsd_obj;
        e = &gp->data->fog->entry->data[idx];
        v = HSD_FogGetColor(o);
        a = o != NULL ? o->start : -1.0f;
        b = o != NULL ? o->end : -1.0f;
        grStartFade(gp, &e->fade, e->frames);
        setEnt(c, e, &v, a, b, &c->sky_color, &c->ent->light);
    }
}

void grfog_SetDefaultIdx(GrGlobal* gp, s32 idx) {
    ((GrFogWork*)gp->fog->user_data)->idx = idx;
}

static inline void setCol(HSD_Fog* o, GXColor color) {
    if (o != NULL) {
        o->color = color;
    }
}
static inline void setStart(HSD_Fog* o, f32 start) {
    if (o != NULL) {
        o->start = start;
    }
}
static inline void setEnd(HSD_Fog* o, f32 end) {
    if (o != NULL) {
        o->end = end;
    }
}

void grfog_Update(GrGlobal* gp) {
    HSD_GObj* d = gp->fog;
    HSD_Fog* o;
    GrFogWork* c;
    GrFogEntry* e;
    f32 t;
    GXColor col;
    f32 v;
    if (d != NULL) {
        c = d->user_data;
        e = c->ent;
        if (e != NULL) {
            o = d->hsd_obj;
            if (c->frame < e->frames) {
                c->frame++;
                t = (f32)c->frame / (f32)e->frames;
            } else {
                t = 1.0f;
            }
            GXColor_Lerp(&c->color, &e->color, &col, t);
            setCol(o, col);
            cmGlobal.color = col;
            v = c->start;
            setStart(o, t * (e->start - v) + v);
            v = c->end;
            setEnd(o, t * (e->end - v) + v);
            GXColor_Lerp(&c->sky_color_from, &e->sky_color, &c->sky_color, t);
            grAreaLight_LerpGlobal(gp, &c->light, &e->light, t);
        }
    }
}

void grfog_GetSkyColor(GrGlobal* gp, GXColor* out) {
    HSD_GObj* fog = gp->fog;
    if (fog != NULL) {
        GrFogWork* c = fog->user_data;
        if (c->ent != NULL) {
            *out = c->sky_color;
            return;
        }
    }
    out->r = 0;
    out->g = 0;
    out->b = 0;
    out->a = 0;
}
