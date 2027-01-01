#include "types.h"
#include "game/vcdata.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/mpcoll.h"
#include "game/grlib.h"
#include "game/plclearcheckerlib.h"
#include "game/vccommonstate.h"
#include "game/efrequest.h"

void vcStartSpin(VcWork* p, s32 val, s32 kind) {
    s32 reset;
    if (!p->damaged && !p->sleeping && !p->adhered) {
        if (p->quick_spin) {
            if ((f32)val > p->spin.frames) {
                p->spin.frames = val;
            }
            if (!p->spin.tornado && vcRiderHasTornado(p) != 0) {
                p->spin.start = 1;
                p->spin.tornado = 1;
                p->spin.mininado = 0;
                p->spin.from_input = 0;
                p->spin.from_panel = 0;
                p->spin.frames = val;
                vcActionSpinTurn_Enter(p);
            } else if (vcRiderHasMininado(p) != 0) {
                p->spin.start = 1;
                p->spin.tornado = 0;
                p->spin.mininado = 1;
                p->spin.from_input = 0;
                p->spin.from_panel = 0;
                vcActionSpinTurn_Enter(p);
            } else {
                p->spin.start = 1;
                p->spin.tornado = 0;
                p->spin.mininado = 0;
                p->spin.from_input = 0;
                p->spin.from_panel = 1;
                p->spin.brake_frames = stc_vcCommonParam->spin_brake_frames;
                vcActionSpinTurn_Enter(p);
            }
            return;
        }
        reset = 0;
        p->spin.start = 1;
        p->spin.frames = val;
        p->spin.dir = kind;
        p->spin.tornado = 0;
        p->spin.mininado = 0;
        p->spin.from_input = 0;
        p->spin.from_panel = 0;
        p->spin.brake_frames = 0;
        if (vcRiderHasTornado(p) != 0) {
            p->spin.tornado = 1;
        } else if (vcRiderHasMininado(p) != 0) {
            p->spin.mininado = 1;
        } else {
            p->spin.from_panel = 1;
            reset = 1;
        }
        vcActionSpinTurn_Enter(p);
        if (reset) {
            p->spin.brake_frames = stc_vcCommonParam->spin_brake_frames;
        }
    }
}

s32 vcCheckSpinPanel(VcWork* p) {
    s32 id;
    if (p->ground_contact) {
        id = mpGetSpinZone(p->env_sphere);
        if (grIsInvalidZone(id) == 0) {
            if (id != p->spin_panel_zone) {
                p->spin_panel_zone = id;
                grPlaySpinPanelFgm(id);
                vcStartSpin(p, stc_vcCommonParam->spin_panel_frames, grGetSpinZoneParam(id));
                vcSetPanelHitlag(p);
                plIncrementSpinPanelNum(vcGetRiderPly(p));
                return 1;
            }
            return 0;
        }
    }
    p->spin_panel_zone = -1;
    return 0;
}

s32 vcGetSpinEndMotionId(VcWork* p) {
    s32 r;
    if (p->spin.tornado) {
        if (p->spin.dir == -1) { r = 0x48; } else { r = 0x4A; }
    } else if (p->spin.mininado) {
        if (p->spin.dir == -1) { r = 0x4C; } else { r = 0x4E; }
    } else {
        if (p->spin.dir == -1) { r = 0x44; } else { r = 0x46; }
    }
    return r;
}

void vcRequestSpinTurnEffect(VcWork* p) {
    f32 tmp;
    s32 idx;
    s32 flag;
    if (!p->spin.tornado) {
        flag = p->spin.dir != -1;
        idx = stc_vcDataKind[p->kind]->param->spin_effect_joint;
        if (p->spin.mininado) {
            efRequest(p->gobj, EfKind_Panicspinturn, p->ef_group[2], 0xD4, p->joints[idx].jobj, flag);
        } else {
            tmp = p->param.ef_scale;
            efRequest(p->gobj, EfKind_Spinturn, p->ef_group[2], 0xD6, p->joints[idx].jobj, flag, &tmp);
        }
    }
}

void vcRequestSpinTurnEndEffect(VcWork* p) {
    f32 tmp;
    s32 idx;
    s32 flag;
    if (!p->spin.tornado) {
        flag = p->spin.dir != -1;
        idx = stc_vcDataKind[p->kind]->param->spin_effect_joint;
        if (p->spin.mininado) {
            efRequest(p->gobj, EfKind_PanicspinturnEnd, p->ef_group[2], 0xD4, p->joints[idx].jobj, flag);
        } else {
            tmp = p->param.ef_scale;
            efRequest(p->gobj, EfKind_SpinturnEnd, p->ef_group[2], 0xD6, p->joints[idx].jobj, flag, &tmp);
        }
    }
}

static inline s32 getAnim(VcWork* p) {
    s32 r;
    if (p->spin.tornado) {
        if (p->spin.dir == -1) { r = 0x47; } else { r = 0x49; }
    } else if (p->spin.mininado) {
        if (p->spin.dir == -1) { r = 0x4B; } else { r = 0x4D; }
    } else {
        if (p->spin.dir == -1) { r = 0x43; } else { r = 0x45; }
    }
    return r;
}

static void setAnim(VcWork* p) {
    vcSetAction(p, VCACTION_SPINTURN, getAnim(p), 0, 0.0f, 1.0f);
}

void vcPlayQuickSpinSFX(VcWork* p) {
    vcPlaySFX(p, vcSoundKind[p->kind][p->machine_kind].quick_spin, 1.0f);
}

void vcActionSpinTurn_Enter(VcWork* p) {
    setAnim(p);
    vcRequestSpinTurnEffect(p);
    p->quick_spin = 1;
    p->wall_reflect = stc_vcCommonParam->spin_wall_reflect;
    p->no_machine_bump |= 2;
    vcPlayQuickSpinSFX(p);
}

void vcActionSpinTurn_Anim(VcWork* p) {
    if (p->motion2.var_wrapped) {
        vcPlayQuickSpinSFX(p);
    }
    p->spin.frames -= 1.0f;
    if (p->spin.frames < 0.0f && p->motion2.var_wrapped) {
        vcActionSpinTurnEnd_Enter(p);
    }
}

void vcActionSpinTurn_Input(struct VcWork* p)
{
}

void vcActionSpinTurn_Phys(VcWork* p) {
    if (p->spin.brake_frames != 0) {
        p->spin.brake_frames--;
        if (p->ground_or_air == 0) {
            vcApplyBrake(p, stc_vcCommonParam->spin_brake);
        }
    }
}
