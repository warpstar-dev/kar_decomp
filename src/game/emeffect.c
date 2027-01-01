#include "types.h"
#include "game/emwork.h"
#include "game/efdata.h"
#include "dolphin/mtxtypes.h"
#include "game/efrequest.h"
#include "sysdolphin/baselib/random.h"
#include "game/lbairride.h"
#include "game/lbkdtree.h"
#include "game/lbquake.h"

#define JOBJ() (p->joints[part])
#define GWP() JObj_GetWorldPosition(JOBJ(), &v, &w)

void Enemy_AllocEfGroups(EmWork* p) {
    p->ef_group[0] = efAllocGroup();
    p->ef_group[1] = efAllocGroup();
    p->var_effect_key = 0;
}

void Enemy_FreeEfGroups(EmWork* p) {
    efKillGroup(p->ef_group[0]);
    efKillGroup(p->ef_group[1]);
    if (p->ef_group[0] != -1) {
        efFreeGroup(p->ef_group[0]);
        p->ef_group[0] = -1;
    }
    if (p->ef_group[1] != -1) {
        efFreeGroup(p->ef_group[1]);
        p->ef_group[1] = -1;
    }
}

void Enemy_DestroyEfGroup(EmWork* p) {
    if (p->ef_group[0] != -1) {
        efDestroyGroup(p->ef_group[0]);
    }
}

void Enemy_DestroyStateEfGroup(EmWork* p) {
    if (p->ef_group[1] != -1) {
        efDestroyGroup(p->ef_group[1]);
    }
}

void Enemy_RequestEffect(EmWork* p, s32 id, u32 part, s32 which, Vec3* pos, Vec3* range, f32 f) {
    Vec3 v;
    Vec3 w;
    Vec3 c;
    Vec3 d;
    Vec3 b;
    Vec3 a;
    Vec3 e;
    f32 t1;
    f32 t2;
    f32 t3;
    f32 t4;
    f32 t5;
    f32 t6;
    s32 snd;
    s32 kind;
    s32 h;
    s32 z;
    f32 sc;
    f32 k;
    f32 r;

    if (which >= 0) {
        if (which != 0) {
            snd = p->ef_group[1];
        } else {
            snd = p->ef_group[0];
        }
    } else {
        snd = 0;
    }
    if (snd == -1) {
        return;
    }
    if (id < 0) {
        return;
    }
    v = *pos;
    h = -1;
    switch (id) {
    case EfKind_Bombonebreak:
        kind = 2;
        break;
    case EfKind_Broomeffect:
    case EfKind_Sword:
    case EfKind_Flash:
    case EfKind_FlashS:
        kind = 3;
        break;
    case 0x3A992:
        kind = 0;
        break;
    case EfKind_Starshotbroken:
        kind = 5;
        break;
    case EfKind_Icerunsmoke:
    case EfKind_DamageFire:
    case EfKind_DamageFireSmoke:
    case EfKind_DamageThunder:
    case EfKind_DamageFlat:
        kind = 6;
        break;
    case EfKind_DamageFreeze:
    case EfKind_DamageTornado:
    case EfKind_DamageTornadoEnd:
    case EfKind_DamageFreezeBreak:
        kind = 7;
        break;
    case EfKind_HitmarkSlash:
    case EfKind_DamageS:
    case EfKind_Hitmark:
    case EfKind_HitmarkFire:
    case EfKind_HitmarkFreeze:
    case EfKind_HitmarkThunder:
        kind = 9;
        break;
    case EfKind_QuakeS:
    case EfKind_QuakeM:
    case EfKind_QuakeL:
        kind = 21;
        break;
    case EfKind_QuakeSAll:
    case EfKind_QuakeMAll:
    case EfKind_QuakeLAll:
    case EfKind_QuakeLoopAll:
        kind = 13;
        break;
    case 0x5A5AD:
    case 0x5A5AE:
        kind = 15;
        break;
    case EfKind_P_1_HitmarkAll:
    case EfKind_P_1_HitmarkA:
    case EfKind_P_1_HitmarkB:
    case EfKind_P_1_HitmarkC:
    case EfKind_P_1_HitmarkD:
    case EfKind_P_1_HitmarkE:
    case EfKind_P_1_HitmarkCutAll:
    case EfKind_P_1_HitmarkCutA:
    case EfKind_P_1_HitmarkCutB:
    case EfKind_P_1_HitmarkCutC:
    case EfKind_P_1_DamagePAll:
    case EfKind_P_1_DamagePA:
    case EfKind_P_1_DamagePB:
    case EfKind_P_1_DamagePC:
    case EfKind_P_1_DamagePD:
    case EfKind_P_1_DamageFlat:
    case EfKind_P_1_HitFreezeAll:
    case EfKind_P_1_HitFreezeA:
    case EfKind_P_1_HitFreezeB:
    case EfKind_P_1_HitFreezeC:
    case EfKind_P_1_HitFreezeD:
    case EfKind_P_1_DamageFH:
    case EfKind_P_1_Hitmark2A:
    case EfKind_P_1_HitPlasmaAll:
    case EfKind_P_1_HitPlasmaA:
    case EfKind_P_1_HitPlasmaB:
    case EfKind_P_1_HitPlasmaC:
    case EfKind_P_1_HitPlasmaD:
    case EfKind_P_1_HitPlasmaE:
    case EfKind_P_1_HitFireAll:
    case EfKind_P_1_HitFireA:
    case EfKind_P_1_HitFireB:
    case EfKind_P_1_HitFireFlash:
    case EfKind_P_1_HitFireC:
    case EfKind_P_1_HitFireD:
    case EfKind_P_1_BomboneBreakA:
    case EfKind_P_1_BomboneBreakB:
    case EfKind_P_1_TimeBombSmoke:
        kind = 1;
        break;
    case EfKind_P_1_EnemyDamaging:
        kind = 20;
        break;
    case EfKind_P_1_MeteoA:
    case EfKind_P_1_MeteoB:
    case EfKind_P_1_MeteoBreakA:
    case EfKind_P_1_MeteoBreakB:
        kind = 19;
        break;
    case EfKind_P_1_EmyWaddledeeSmoke:
    case EfKind_P_1_EmyWaddledeeSmokeUsui:
        kind = 18;
        break;
    case EfKind_P_2_star:
    case EfKind_P_2_Flash:
    case EfKind_P_2_Flashs:
    case EfKind_P_2_HikoukiSmoke:
    case EfKind_P_2_BombFlash:
    case EfKind_P_2_EmyGordoNoDamage:
        kind = 1;
        break;
    case EfKind_P_2_DynabladeLandingSmoke:
    case EfKind_P_2_DynabladeJumpSmoke:
    case EfKind_P_2_DynabladeZanzo:
        kind = 19;
        break;
    case EfKind_P_enemy_EmyBroomSmokeAll:
    case EfKind_P_enemy_EmyBroomSmokeA:
    case EfKind_P_enemy_EmyWalkyOnpuAll:
    case EfKind_P_enemy_EmyVanishSmoke:
    case EfKind_P_enemy_EmyHanatyoutin:
    case EfKind_P_enemy_EmyKamifubuki:
    case EfKind_P_enemy_EmyWalkyOnpuA:
    case EfKind_P_enemy_EmyWalkyOnpuB:
    case EfKind_P_enemy_EmyWalkyOnpuC:
        kind = 1;
        break;
    case EfKind_P_enemy_EmyWheelieSmokeLD:
    case EfKind_P_enemy_EmyWheelieSmokeLU:
    case EfKind_P_enemy_EmyWheelieSmokeRD:
    case EfKind_P_enemy_EmyWheelieSmokeRU:
        kind = 16;
        break;
    case EfKind_P_enemy_EmyBreakAll:
    case EfKind_P_enemy_EmyBreakA_Line:
    case EfKind_P_enemy_EmyBreakB_Star:
    case EfKind_P_enemy_EmyBreakC_Ring:
    case EfKind_P_enemy_EmyBreakD_Core:
    case EfKind_P_enemy_EmyBreakE_Smoke:
    case EfKind_P_enemy_EmyBreakF_kirakira:
    case EfKind_P_enemy_EmyScarfyBreakAll:
    case EfKind_P_enemy_EmyScarfyBreakA_line:
    case EfKind_P_enemy_EmyScarfyBreakB_star:
    case EfKind_P_enemy_EmyScarfyBreakC_ring:
    case EfKind_P_enemy_EmyScarfyBreakD_core:
    case EfKind_P_enemy_EmyScarfyBreakE_smoke:
    case EfKind_P_enemy_EmyScarfyBreakE_fire:
    case EfKind_P_enemy_EmyDaylBreakAll:
    case EfKind_P_enemy_EmyDaylBreakF:
        kind = 17;
        break;
    case EfKind_P_enemy_EmyWaddledeeSmoke:
    case EfKind_P_enemy_EmyWaddledeeSmokeUsui:
        kind = 18;
        break;
    default:
        kind = 1;
        break;
    }
    r = HSD_Randf();
    v.x += range->x * (2.0f * (r - 0.5f));
    r = HSD_Randf();
    v.y += range->y * (2.0f * (r - 0.5f));
    r = HSD_Randf();
    v.z += range->z * (2.0f * (r - 0.5f));
    if (part >= (s32)p->data->model->count) {
        part = 0;
    }
    switch (kind) {
    case 0:
        break;
    case 1:
        GWP();
        break;
    case 2:
        GWP();
        sc = f;
        break;
    case 3:
        break;
    case 4:
        GWP();
        a = p->dir;
        b = p->up;
        break;
    case 5:
        GWP();
        c.x = p->pos.x - p->prev_pos.x;
        c.y = p->pos.y - p->prev_pos.y;
        c.z = p->pos.z - p->prev_pos.z;
        break;
    case 6:
        sc = p->data->attr->effect_scale * (p->scale * f);
        break;
    case 7:
        sc = (p->data->attr->size / 15.0f) * (p->data->attr->effect_scale * (p->scale * f));
        break;
    case 8:
        GWP();
        a = p->dir;
        b = p->up;
        sc = p->data->attr->effect_scale * (p->scale * f);
        break;
    case 9:
        d = v;
        break;
    case 10:
        GWP();
        a = p->dir;
        break;
    case 11:
        d = v;
        e.x = p->prev_pos.x - p->pos.x;
        e.y = p->prev_pos.y - p->pos.y;
        e.z = p->prev_pos.z - p->pos.z;
        b = p->up;
        break;
    case 12:
        a = p->dir;
        break;
    case 13:
        GWP();
        z = 0;
        break;
    case 21:
        GWP();
        h = p->attacker_ply;
        z = 0;
        break;
    case 14:
        GWP();
        b = p->up;
        a = p->dir;
        c.x = p->pos.x - p->prev_pos.x;
        c.y = p->pos.y - p->prev_pos.y;
        c.z = p->pos.z - p->prev_pos.z;
        break;
    case 15:
        GWP();
        k = 0.05f;
        c.x = p->prev_pos.x - p->pos.x;
        c.y = p->prev_pos.y - p->pos.y;
        c.z = p->prev_pos.z - p->pos.z;
        break;
    case 16:
        break;
    case 17:
        GWP();
        sc = p->data->attr->effect_scale * (p->scale * f);
        break;
    case 18:
        GWP();
        sc = (p->data->attr->size / 15.0f) * (p->data->attr->effect_scale * (p->scale * f));
        break;
    case 19:
        GWP();
        sc = p->scale * f;
        break;
    case 20:
        sc = p->data->attr->effect_scale * (p->scale * f);
        break;
    }
    switch (kind) {
    case 0:
        efRequest(p->gobj, id, snd, 0);
        break;
    case 1:
        efRequest(p->gobj, id, snd, 0x64, &w);
        break;
    case 2:
        t1 = sc;
        efRequest(p->gobj, id, snd, 0x66, &w, &t1);
        break;
    case 3:
        efRequest(p->gobj, id, snd, 0xC8, JOBJ());
        break;
    case 4:
        efRequest(p->gobj, id, snd, 0x69, &w, &a, &b);
        break;
    case 5:
        efRequest(p->gobj, id, snd, 0x68, &w, &c);
        break;
    case 6:
    case 7:
        t2 = sc;
        efRequest(p->gobj, id, snd, 0xD5, JOBJ(), &t2);
        break;
    case 8:
        t3 = sc;
        efRequest(p->gobj, id, snd, 0xDC, JOBJ(), &p->dir, &p->up, &t3);
        break;
    case 9:
        efRequest(p->gobj, id, snd, 0xD7, JOBJ(), &d);
        break;
    case 10:
        efRequest(p->gobj, id, snd, 0x68, &w, &p->dir);
        break;
    case 11:
        efRequest(p->gobj, id, snd, 0x6E, &w, &d, &e, &p->up);
        break;
    case 12:
        efRequest(p->gobj, id, snd, 0xD7, JOBJ(), &p->dir);
        break;
    case 13:
        efRequest(p->gobj, id, snd, 0x1FE, z, &w);
        break;
    case 21:
        efRequest(p->gobj, id, snd, 0x1FA, h, z, &w);
        break;
    case 14:
        efRequest(p->gobj, id, snd, 0x6E, &w, &p->up, &p->dir, &c);
        break;
    case 15:
        t4 = k;
        efRequest(p->gobj, id, snd, 0x6B, &w, &c, &t4);
        break;
    case 16:
        efRequest(p->gobj, id, snd, 0xCD, JOBJ());
        break;
    case 17:
    case 18:
    case 19:
        t5 = sc;
        efRequest(p->gobj, id, snd, 0x67, &w, &t5);
        break;
    case 20:
        t6 = sc;
        efRequest(p->gobj, id, snd, 0xD0, JOBJ(), &t6);
        break;
    }
}

s32 EventActor_SpawnEffect(EmWork* p, s32 kind, f32 f) {
    s32 r = 0;
    s32 id = -1;
    if (kind != 0) {
        if (kind == 1) {
            id = EfKind_QuakeSAll;
        } else if (kind == 2) {
            id = EfKind_QuakeMAll;
        } else if (kind == 3) {
            id = EfKind_QuakeLAll;
        }
        if (id >= EfKind_QuakeSAll && id <= EfKind_QuakeLAll) {
            p->effect_key = efRequest(p->gobj, id, p->ef_group[0], 0x1FE, 0, &p->pos);
            if (p->effect_key != 0) {
                lbQuakeSetSrcScale(p->effect_key, f, f);
                r = efGetAnimEndFrameByKey(p->effect_key);
            }
        }
    }
    return r;
}
