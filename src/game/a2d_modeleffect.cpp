/* The two ModelEffect ctors, ModelEffectRipple's ctor, model setup and update, WipeEffect's kind setter and end frame. The
 * RTTI of Singleton<ModelEffectContainer> / Singleton<WipeEffectContainer> that the casts read is written out. */
#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_game_lib.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_jobj.h"
#include "game/a2d_modeleffect.h"
#include "game/a2d_wipeeffect.h"

extern "C" {

char String__a2d_modeleffect_h[18] = "a2d_modeleffect.h";
char String__jobj__250[6] = "jobj_";
}

inline ModelEffectContainer* GetModelEffectContainer() { return dynamic_cast<ModelEffectContainer*>(Singleton<ModelEffectContainer>::instance); }
inline WipeEffectContainer* GetWipeEffectContainer() { return dynamic_cast<WipeEffectContainer*>(Singleton<WipeEffectContainer>::instance); }

/* the model setup of a2d_modeleffect.h (assert line 0x24) */
static inline void setModel(ModelEffect* s, DynamicModelDesc* a)
{
    if (a != 0) {
        HSD_Joint* d = a->joint;
        if (s->jobj_ == 0) {
            s->jobj_ = HSD_JObjLoadJoint(d);
            if (s->jobj_ == 0) {
                __assert(String__a2d_modeleffect_h, 0x24, String__jobj__250);
            }
            HSD_JObjSetFlagsAll(s->jobj_, 0x10);
        }
        if (s->jobj_ != 0) {
            FL_JObj_AddModelSetAnim(s->jobj_, a, 0);
        }
    }
}

ModelEffect::ModelEffect(DynamicModelDesc* model)
{
    jobj_ = 0;
    setModel(this, model);
    active = 0;
}

static inline DynamicModelDesc* get(ModelEffectContainer* t, s32 i)
{
    return t->models[i];
}

ModelEffect::ModelEffect(s32 idx)
{
    jobj_ = 0;
    setModel(this, get(GetModelEffectContainer(), idx));
    active = 0;
}

/* the ripple's reset: hide the fired items */
inline void ModelEffectRipple::reset()
{
    ModelEffect* it;
    s32 i;
    model = 0;
    for (i = 0; i < 6; i++) {
        if (items[i].active) {
            it = &items[i];
            HSD_JObjSetFlagsAll(it->jobj_, 0x10);
            it->active = 0;
        }
        flags[i] = 0;
    }
}

/* ModelEffectRipple::ModelEffectRipple. */
ModelEffectRipple::ModelEffectRipple() {
    reset();
    next = 0;
    rate = 1.0f;
    animRate = 1.0f;
    count = 0.0f;
    active = 0;
    {
        DynamicModelDesc* p = GetModelEffectContainer()->models[1];
        if (p != 0) SetModel(p);
    }
}

/* ModelEffect::ModelEffect, the items' default ctor (the __construct_array(items, .., __dt__11ModelEffectFv, 0x14, 6) above) */
ModelEffect::ModelEffect() {
    jobj_ = 0;
    active = 0;
}

/* the model setup of a2d_modeleffect.h (assert line 0x24) for each item */
void ModelEffectRipple::SetModel(DynamicModelDesc* d)
{
    s32 i;
    if (model == NULL) {
        model = d;
        for (i = 0; i < 6; i++) {
            setModel(&items[i], d);
        }
    }
}

/* the ripple's update: fire the next item every 1/(0.0625 rate) frames, at pos */
void ModelEffectRipple::Update() {
    u8 fire;
    f32 v;
    if (active != 0) {
        count = 0.0625f * rate + count;
        goto check;
        for (;;) {
            s32 i = this->next;
            ModelEffect* item2;
            HSD_JObj* jobj;
            s32 next;
            if (items[i].active != 0) {
                HSD_JObjSetFlagsAll(items[i].jobj_, 0x10);
                items[i].active = 0;
            }
            item2 = &items[this->next];
            HSD_JObjClearFlagsAll(item2->jobj_, 0x10);
            HSD_JObjReqAnimAll(item2->jobj_, 0.0f);
            item2->active = 1;
            jobj = item2->jobj_;
            jobj->translate.x = pos.x;
            jobj->translate.y = pos.y;
            jobj->translate.z = pos.z;
            FL_JObj_SetAllAObjRateByFlags(items[this->next].jobj_, 0xFFFF, animRate);
            next = this->next + 1;
            this->next = next;
            if (next >= 6) {
                this->next = 0;
            }
        check:
            v = count;
            if (v >= 1.0f) {
                fire = 1;
                count = v - 1.0f;
            } else {
                if (v < 0.0001f) {
                    count = 0.0f;
                }
                fire = 0;
            }
            if (fire == 0) {
                break;
            }
        }
    }
}

void WipeEffect_Request(WipeEffect* p, s32 x) {
    p->request = 1;
    p->kind = x;
}

s32 WipeEffect_GetEndFrame(WipeEffect* self)
{
    WipeEffectContainer* p = GetWipeEffectContainer();
    return (s32)FL_JObj_GetMaxAObjEndFrame(p->jobj_);
}
