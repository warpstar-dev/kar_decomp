/* RTTI records, class names, base lists and virtual tables of the classes this file is the first to use. */

/* The comic sign: its tuning block (infoDesc), the block's dumper, the ctor, Show and the per-frame update. The ctor's
 * joint asserts name "a2d_commicsign.h", the header the inline helpers lived in. The RTTI type names / base lists of the
 * classes the file touches are written out below as data. */
#include "types.h"
#include "game/colldobjdesc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_game_lib.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/a2d_base.h"
#include "game/a2d_kirby.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_kirbyfull.h"
#include "game/a2d_sheettexmgr.h"
/* jobj.h is not included: its HSD_JObjMtxIsDirty returns bool, which compiles to a full-word compare in C++;
 * this file's copies below return u8 (clrlwi.) */

/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
inline CommicSign* FirstCommicSign() { return dynamic_cast<CommicSign*>(ObjCollect<CommicSign>::head); }
inline PostDrawEffect* FirstPostDrawEffect() { return dynamic_cast<PostDrawEffect*>(ObjCollect<PostDrawEffect>::head); }
inline EffectLantern* FirstEffectLantern() { return dynamic_cast<EffectLantern*>(ObjCollect<EffectLantern>::head); }
inline GameScript* FirstGameScript() { return dynamic_cast<GameScript*>(ObjCollect<GameScript>::head); }
#include "game/a2d_nodefunc.h"
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_maplists.h"
#include "game/a2d_rumbleinfo.h"
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"

/* the comic sign tuning block (CommicSign_GetParam; edited by the debug menu's 漫符設定 page) */
extern "C" {
static CommicSignInfo infoDesc = {
    0.0f,
    2.0f,
    0.0f,
    -20.0f,
    40.0f,
    1.0f,
    0.0f,
    0.0f,
};
}

extern "C" CommicSignInfo* CommicSign_GetParam(void)
{
    return &infoDesc;
}

static inline void PRINTF(char* name, f32 v)
{
    OSReport("    ");
    OSReport("/// %s\n", name);
    OSReport("    ");
    OSReport("%ff,\n", v);
}

/* prints the tuning values as the source line "static CommicSignInfo   infoDesc = {..};" */
extern "C" void CommicSignInfo_Print(CommicSignInfo* info)
{
    OSReport("/// 漫符情報\n");
    OSReport("static CommicSignInfo   infoDesc = {\n");
    PRINTF("無効／有効", info->disable);
    PRINTF("表示スケール(驚き)", info->surpriseScale);
    PRINTF("表示Ｘオフセット(驚き)[dot]", info->surpriseOffsetX);
    PRINTF("表示Ｙオフセット(驚き)[dot]", info->surpriseOffsetY);
    PRINTF("表示スケール(レバガチャ)", info->mashScale);
    PRINTF("表示Ｘオフセット(レバガチャ)[dot]", info->mashOffsetX);
    PRINTF("表示Ｙオフセット(レバガチャ)[dot]", info->mashOffsetY);
    OSReport("};\n");
}

/* CommicSignContainer's RTTI (the ctor's dynamic_cast), after the dumper's strings */

CommicSign::CommicSign(s32 player)
{
    DynamicModelDesc* model;

    anim = 0;
    jobj_ = 0;
    this->player = player;
    model = (dynamic_cast<CommicSignContainer*>(Singleton<CommicSignContainer>::instance))->model;
    if (model != 0) {
        HSD_Joint* desc;
        anim = model;
        desc = model->joint;
        if (jobj_ == 0) {
            jobj_ = HSD_JObjLoadJoint(desc);
            if (jobj_ == 0) {
                __assert("a2d_commicsign.h", 0x48, "jobj_");
            }
            HSD_JObjSetFlagsAll(jobj_, 0x10);
        }
    }
    visible = 0;
    kind = 2;
    x24 = 0.0f;
    x20 = 0.0f;
    x1C = 0.0f;
    time = 0;
}

static inline void apply(CommicSign* o, s32 kind, u32 time)
{
    o->kind = kind;
    o->time = time;
    if (o->anim != NULL && o->jobj_ != NULL) {
        FL_JObj_AddModelSetAnim(o->jobj_, o->anim, kind);
    }
    if (kind == 1) {
        HSD_ForeachAnim(o->jobj_, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
    } else {
        HSD_ForeachAnim(o->jobj_, 6, 0xFFFF, HSD_AObjClearFlags, 3, 0x20000000);
    }
    HSD_JObjClearFlagsAll(o->jobj_, 0x10);
    HSD_JObjReqAnimAll(o->jobj_, 0.0f);
}

extern "C" void CommicSign_Show(CommicSign* o, s32 kind, u32 time)
{
    s32 slot = o->player;
    KirbyMgr* d = GetKirbyMgr();
    KirbyHandle* t = d->players[slot].get();
    if (t->IsHumanControlled()) {
        if (kind == 0 && time == 0xFFFFFFFF) {
            time = infoDesc.surpriseTime;
        }
        if (o->visible == 0) {
            o->visible = 1;
            apply(o, kind, time);
            return;
        }
        if (o->kind != kind) {
            apply(o, kind, time);
        }
    }
}

extern "C" void CommicSign_Update(CommicSign* sign)
{
    s32 slot;
    KirbyHandle* target;
    s32 x;
    s32 y;
    f32 sx;
    f32 ox;
    f32 oy;

    if (sign->visible != 0) {
        HSD_JObjAnimAll(sign->jobj_);
        slot = sign->player;
        {
            KirbyMgr* m = GetKirbyMgr();
            target = m->players[slot].get();
        }
        target->GetScreenPos(&x, &y);
        switch (sign->kind) {
        case 0:
            sx = infoDesc.surpriseScale;
            ox = infoDesc.surpriseOffsetX;
            oy = infoDesc.surpriseOffsetY;
            break;
        case 1:
            sx = infoDesc.mashScale;
            break;
        default:
            ox = oy = 0.0f;
            sx = 1.0f;
            break;
        }
        HSD_JObjSetTranslateX(sign->jobj_, (((f32)x - 320.0f) - -ox) / 100.0f);
        HSD_JObjSetTranslateY(sign->jobj_, -(((f32)y - 240.0f) - oy) / 100.0f);
        HSD_JObjSetTranslateZ(sign->jobj_, 0.0f);
        HSD_JObjSetScaleX(sign->jobj_, sx);
        HSD_JObjSetScaleY(sign->jobj_, sx);
        if (sign->time != 0) {
            sign->time = sign->time - 1;
            if (sign->time == 0) {
                HSD_JObjSetFlagsAll(sign->jobj_, 0x10);
                sign->visible = 0;
                {
                    f32 z = 0.0f;
                    sign->kind = 2;
                    sign->x24 = z;
                    sign->x20 = z;
                    sign->x1C = z;
                }
                sign->time = 0;
            }
        }
    }
}
