#include "types.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "msl/stdarg.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "game/lbairride.h"
#include "game/cmlib.h"
#include "game/efglobal.h"
#include "game/efrequest.h"
#include "game/efanime.h"
#include "game/effect.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/efdata.h"
#include "game/efcontrol.h"
#include "game/camera.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/lbquake.h"

s32 var_efRequestDisabled;

/* not in lbvector.h: efrequest2.c passes a Quaternion* for the angles */
void lbVector_EulerAnglesFromPartialONB(Vec3* result_angles, Vec3* dir, Vec3* up);

#define FILE_ "efrequest.c"
#define CND "0"
#define O objs[0]
#define CHK(c, ln)                                                  \
    if (r == 0 && cmd != (c) && cmd != 1) {                         \
        OSReport("bad args..(kind=%d)", kind);                                      \
        __assert(FILE_, ln, CND);                              \
    }
#define SCALE(o, v)                                                 \
    if (o->u.gen.gp->appsrt != NULL) {                                      \
        o->u.gen.gp->appsrt->scale.x = v;                                       \
        o->u.gen.gp->appsrt->scale.y = v;                                       \
        o->u.gen.gp->appsrt->scale.z = v;                                       \
    }
#define ROT(o, v)                                                   \
    O->u.gen.gp->appsrt->rot.x = v.x;                                         \
    O->u.gen.gp->appsrt->rot.y = v.y;                                         \
    O->u.gen.gp->appsrt->rot.z = v.z;

/* This inline, the jobj.h setters and the gobj.h getters are too deep in efRequest to be inlined: the compiler writes them out
 * behind it, the last one used first */
static inline void efVecCross(Vec3* a, Vec3* b, Vec3* out) {
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *out = t;
}

u64 efRequest(HSD_GObj* owner, s32 kind, s32 group, s32 cmd, ...) {
    va_list ap;
    EfArgs desc;
    EfObj* objs[5] = {NULL, NULL, NULL, NULL, NULL};
    u64 result = 0;
    s32 ply = 5;
    s32 i;
    s32 r;
    EfObj** p;

    if (var_efRequestDisabled != 0) {
        return 0;
    }
    if (group == EfGroup_None) {
        OSReport("efgroup is none!! kind=%d\n", kind);
        __assert(FILE_, 0x4b, "group!=EfGroup_None");
    }
    if (efCheckToCreate(kind) == 0) {
        return 0;
    }
    if (owner != 0) {
        s32 t = HSD_GObjGetId(owner);
        if (t == 0x11) {
            ply = RiderGObj_GetPly(owner);
        } else if (t == 0x10) {
            ply = MachineGObj_GetRiderPly(owner);
        }
    }
    va_start(ap, cmd);
    r = efReadArgs(cmd, ap, &desc, ply);

    if (kind < 0x3A980) {
        switch (cmd) {
        case 0x64:
            O = efCreatePtclAtPos(kind, group, desc.pos);
            break;
        case 0x67:
            O = efCreatePtclAtPosSRT(kind, group, desc.pos);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case 0xC8:
        case 0xC9:
            O = efCreatePtclOnJObj(kind, group, desc.jobj);
            break;
        case 0xCA:
            O = efCreatePtclAtJObj(kind, group, desc.jobj);
            break;
        case 0xCB:
            O = efCreatePtclFollowPos(kind, group, desc.jobj);
            break;
        case 0xCC:
            O = efCreatePtclFollowPosRot(kind, group, desc.jobj);
            break;
        case 0xCD:
            O = efCreatePtclFollowSRT(kind, group, desc.jobj);
            break;
        case 0xCE:
            O = efCreatePtclFollowScale(kind, group, desc.jobj);
            break;
        case 0xCF:
            O = efCreatePtclFollowPosScale(kind, group, desc.jobj);
            break;
        case 0xD0:
            O = efCreatePtclFollowPos(kind, group, desc.jobj);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case 0xD1:
            O = efCreatePtclFollowPosRot(kind, group, desc.jobj);
            if (O != NULL) {
                if (O->u.gen.gp->appsrt != NULL) {
                    O->u.gen.gp->appsrt->scale.x = 1.0f;
                    O->u.gen.gp->appsrt->scale.y = desc.scale;
                    O->u.gen.gp->appsrt->scale.z = desc.scale;
                }
            }
            break;
        case 0xD2:
            O = efCreatePtclFollowPos(kind, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case 0xD3:
            O = efCreatePtclFollowPos(kind, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                Vec3 v;
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[1], desc.vec[0]);
                ROT(O, v);
            }
            break;
        case 1:
            O = efCreatePtcl(kind, group);
            break;
        case 0x3E9:
        case 0x3EA:
            O = efCreatePtclAtPos(kind, group, desc.pos);
            break;
        case 0x3EB:
            O = efCreatePtclAtPosSRT(kind, group, desc.pos);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case 0x3ED:
            O = efCreatePtclOnJObj(kind, group, desc.jobj);
            break;
        case 0x3EC:
            O = efCreatePtclAtJObj(kind, group, desc.jobj);
            break;
        case 0x3EE:
            O = efCreatePtclFollowPos(kind, group, desc.jobj);
            break;
        case 0x3EF:
            O = efCreatePtclFollowPosRot(kind, group, desc.jobj);
            break;
        case 0x3F0:
            O = efCreatePtclFollowSRT(kind, group, desc.jobj);
            break;
        case 0x3F1:
            O = efCreatePtclFollowPos(kind, group, desc.jobj);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case 0x3F2:
            O = efCreatePtclFollowPos(kind, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                Vec3 v;
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[1], desc.vec[0]);
                ROT(O, v);
            }
            break;
        default:
            OSReport("ptcl req err, bad args (kind=%d atype=%d)\n", kind, cmd);
            __assert(FILE_, 0xe4, CND);
            break;
        }
    } else {
        s32 eid;
        s32 t;
        s32 mode;
        s16 prio;
        s32 frames;
        s32 anim;
        s32 loop;
        struct LbQuakeListener* h;
        f32 sc;
        f32 spd;
        HSD_JObj* j;

        switch (kind) {
        case EfKind_Suikomi:
            CHK(0xDA, 0xFA);
            O = efModelCreateGObj(EfKind_Suikomi, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, efSuikomi_Think, efSuikomi_Init, &desc);
            }
            break;
        case EfKind_SuikomiEnd:
            CHK(0xC8, 0x106);
            O = efModelCreateGObj(EfKind_Suikomi, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 2, 0.0f);
            }
            break;
        case EfKind_Copyfire3:
            CHK(0xC8, 0x14F);
            O = efModelCreateGObj(EfKind_Copyfire3, group, 1);
            if (O != NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, efCopyfire_Think, efCopyfire_Init, &desc);
            }
            break;
        case EfKind_Copyfire3End:
            CHK(0xC8, 0x158);
            O = efModelCreateGObj(EfKind_Copyfire3, group, 1);
            if (O != NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, efCopyfire_Think, efCopyfireEnd_Init, &desc);
            }
            break;
        case EfKind_Copyplasma:
            CHK(1, 0x161);
            O = efModelCreateGObj(EfKind_Copyplasma, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efReqAnim(O, 5, 0.0f);
                efSetAnimLoop(O);
                efControlSetup(O, NULL, efPlasmaCharge_Think, efPlasmaCharge_Init, &desc);
            }
            break;
        case EfKind_Copybomb1:
            CHK(1, 0x179);
            O = efModelCreateGObj(EfKind_Copybomb1, group, 1);
            if (O != NULL) {
                efReqAnim(O, 0, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
                if (desc.callback == NULL) {
                    efSetTransRot(O, desc.pos, NULL);
                }
            }
            break;
        case EfKind_CopybombCam:
            CHK(0x12C, 0x187);
            O = efModelCreateGObj(EfKind_CopybombCam, group, 1);
            if (O != NULL) {
                efSetNoFog(O);
                efSetOnlyCObj(O, desc.cobj);
                EffectModel_AttachToJObj(O, desc.cobj, 0x30);
                efReqAnim(O, 0, 0.0f);
                efSetAnimLoop(O);
                efControlSetup(O, NULL, NULL, fn_efCopybombCam_Init, &desc);
            }
            break;
        case EfKind_Onpucam:
            CHK(0x12C, 0x194);
            O = efModelCreateGObj(EfKind_Onpucam, group, 1);
            if (O != NULL) {
                efSetNoFog(O);
                efSetOnlyCObj(O, desc.cobj);
                EffectModel_AttachToJObj(O, desc.cobj, 0x30);
                efSetScale(O, 2.0f);
                efReqAnim(O, 0, 0.0f);
                efSetAnimLoop(O);
                efControlSetup(O, NULL, NULL, efOnpucam_Init, &desc);
            }
            break;
        case EfKind_CopytornadoL:
            CHK(0xC8, 0x1A2);
            O = efModelCreateGObj(0x3A98B, group, 1);
            if (O != NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, efCopytornado_Think, fn_efCopytornado_Init, &desc);
                efReqAnim(O, 3, 0.0f);
            }
            break;
        case EfKind_CopytornadoR:
            CHK(0xC8, 0x1AC);
            O = efModelCreateGObj(0x3A98B, group, 1);
            if (O != NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, efCopytornado_Think, fn_efCopytornado_Init, &desc);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_CopytornadoLEnd:
            CHK(0xC8, 0x1B6);
            O = efModelCreateGObj(0x3A98B, group, 1);
            if (O != NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, efCopytornado_Think, fn_efCopytornado_Init, &desc);
                efReqAnim(O, 5, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
            }
            break;
        case EfKind_CopytornadoREnd:
            CHK(0xC8, 0x1C1);
            O = efModelCreateGObj(0x3A98B, group, 1);
            if (O != NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, efCopytornado_Think, fn_efCopytornado_Init, &desc);
                efReqAnim(O, 2, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
            }
            break;
        case EfKind_Copyfreeze:
            CHK(0xD7, 0x1CC);
            O = efCreatePtclFollowSRT(EfKind_P_1_CopyFreeze, group, desc.jobj);
            if (O != NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case EfKind_Copyneedle:
            CHK(0xC8, 0x1D6);
            O = efCreatePtclFollowSRT(EfKind_P_1_CopyNeedleLoop, group, desc.jobj);
            break;
        case EfKind_Flash:
            CHK(0xC8, 0x206);
            O = efCreatePtclFollowPos(EfKind_P_2_Flash, group, desc.jobj);
            break;
        case EfKind_FlashS:
            CHK(0xC8, 0x20A);
            O = efCreatePtclFollowPos(EfKind_P_2_Flashs, group, desc.jobj);
            break;
        case EfKind_TeleportOut:
            CHK(0xC8, 0x20E);
            O = efModelCreateGObj(EfKind_TeleportOut, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_TeleportIn:
            CHK(0xDA, 0x218);
            O = efModelCreateGObj(EfKind_TeleportOut, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 1, 0, 0x5A);
                efReqAnim(O, 1, 0.0f);
            }
            break;
        case 0x5A559:
            CHK(0x6C, 0x226);
            if (desc.callback != NULL) {
                O = efCreatePtclAtPosSRT(EfKind_P_2_star, group, NULL);
            } else {
                O = efCreatePtclAtPosSRT(EfKind_P_2_star, group, desc.pos);
            }
            if (O != NULL && desc.callback == NULL) {
                if (O->u.gen.gp->appsrt != NULL) {
                    O->u.gen.gp->appsrt->scale.x = desc.scale;
                    O->u.gen.gp->appsrt->scale.y = desc.scale;
                    O->u.gen.gp->appsrt->scale.z = desc.scale;
                    efSetVel(O, desc.vec[0], 1.0f - desc.var_vel_keep);
                }
            }
            break;
        case EfKind_Change:
            CHK(0xC8, 0x255);
            O = efModelCreateGObj(EfKind_Change, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Rechange:
            CHK(0xC8, 0x25F);
            O = efModelCreateGObj(EfKind_Rechange, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 5);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_DamageS:
            CHK(0xD7, 0x269);
            O = efCreatePtclFollowPosRot(EfKind_P_1_DamageNAll, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case EfKind_Hitmark:
            CHK(0xD7, 0x273);
            O = efCreatePtclFollowPos(EfKind_P_1_HitmarkAll, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case EfKind_HitmarkFire:
            CHK(0xD7, 0x27D);
            O = efCreatePtclFollowPos(EfKind_P_1_HitFireAll, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case EfKind_HitmarkFreeze:
            CHK(0xD7, 0x287);
            O = efCreatePtclFollowPos(EfKind_P_1_HitFreezeAll, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case EfKind_HitmarkThunder:
            CHK(0xD7, 0x291);
            O = efCreatePtclFollowPos(EfKind_P_1_HitPlasmaAll, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case EfKind_HitmarkMuteki:
            CHK(0xD7, 0x29B);
            O = efCreatePtclFollowPos(EfKind_P_2_MutekiDamage, group, desc.jobj);
            if (O != NULL && desc.callback == NULL) {
                O->u.gen.gp->pos.x = desc.vec[0]->x;
                O->u.gen.gp->pos.y = desc.vec[0]->y;
                O->u.gen.gp->pos.z = desc.vec[0]->z;
            }
            break;
        case EfKind_HitmarkSlash:
            CHK(0xD7, 0x2A5);
            O = efModelCreateGObj(EfKind_HitmarkSlash, group, 0);
            if (O != NULL && desc.callback == NULL) {
                f32 rnd;
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
                j = GObj_GetJObjAtIndex(O->u.gobj, 1);
                efSetOffset(O, desc.vec[0]);
                sc = 6.283185307179586 * efRandf();
                rnd = efRandf();
                if (rnd < 0.3f) {
                    HSD_JObjSetRotationX(j, sc);
                } else if (rnd < 0.6f) {
                    HSD_JObjSetRotationY(j, sc);
                } else {
                    HSD_JObjSetRotationZ(j, sc);
                }
            }
            break;
        case EfKind_Swordattack1:
            CHK(0xC8, 0x2BF);
            O = efModelCreateGObj(EfKind_Swordattack1, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Swordattack2:
            CHK(0xC8, 0x2C9);
            O = efModelCreateGObj(EfKind_Swordattack1, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 1, 0.0f);
            }
            break;
        case EfKind_Swordattack3:
            CHK(0xC8, 0x2D3);
            O = efModelCreateGObj(EfKind_Swordattack1, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 2, 0.0f);
            }
            break;
        case EfKind_SwordattackEnd:
            CHK(0xC8, 0x2DD);
            O = efModelCreateGObj(EfKind_Swordattack1, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 3, 0.0f);
            }
            break;
        case EfKind_Stardanshot:
            CHK(0xC8, 0x2E7);
            O = efCreatePtclFollowPosRot(EfKind_P_1_StarDanShot, group, desc.jobj);
            break;
        case EfKind_Sword:
            CHK(0xC8, 0x2FD);
            O = efModelCreateGObj(EfKind_Sword, group, 0);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 1, 0.0f);
            }
            break;
        case 0x5A5AD:
            CHK(0x6B, 0x307);
            O = efCreatePtclAtPos(EfKind_P_2_TurnSmoke, group, desc.pos);
            if (O != NULL) {
                Vec3 v;
                efSetVel(O, desc.vec[0], 1.0f - desc.scale);
                v.x = 0.0f;
                v.y = 0.1f;
                v.z = 0.0f;
                efSetSecondVel(O, &v, 1.0f);
            }
            break;
        case EfKind_PushNormal:
            eid = EfKind_P_1_PushNmlHibanaAll;
            goto L_rot;
        case EfKind_PushAsphalt:
            eid = EfKind_P_1_PushNmlHibanaAll;
            goto L_rot;
        case EfKind_PushShiba:
            eid = EfKind_P_2_PushShibaAll;
            goto L_rot;
        case EfKind_PushWood:
            eid = EfKind_P_2_PushWoodAll;
            goto L_rot;
        case EfKind_PushRock:
            eid = EfKind_P_2_PushRockAll;
            goto L_rot;
        case 0x5A56C:
            eid = EfKind_P_2_PushSoilAll;
            goto L_rot;
        case 0x5A56D:
            eid = EfKind_P_2_PushGravelAll;
            goto L_rot;
        case 0x5A56E:
            eid = EfKind_P_2_PushSandAll;
            goto L_rot;
        case 0x5A56F:
            eid = EfKind_P_2_PushIceAll;
            goto L_rot;
        case 0x5A570:
            eid = EfKind_P_2_PushCheckAll;
            goto L_rot;
        case 0x5A571:
            eid = EfKind_P_2_PushPlantAll;
            goto L_rot;
        case 0x5A572:
            eid = EfKind_P_2_PushCrystalAll;
            goto L_rot;
        case 0x5A573:
            eid = EfKind_P_2_PushIronAll;
            goto L_rot;
        case 0x5A574:
            eid = EfKind_P_2_PushWaterAll;
            goto L_rot;
        case 0x5A575:
            eid = EfKind_P_2_PushMagmaAll;
            goto L_rot;
        case 0x5A576:
            eid = EfKind_P_2_PushOilAll;
            goto L_rot;
        case EfKind_WheelShiba:
            eid = EfKind_P_2_ShibaEffTire;
            goto L_rot;
        case EfKind_WheelAsphalt:
            eid = EfKind_P_2_WheelAsphaltAll;
        L_rot:
            CHK(0xD9, 0x374);
            O = efCreatePtclFollowPos(eid, group, desc.jobj);
            if (O != NULL && O->u.gen.gp->appsrt != NULL) {
                Vec3 v;
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[1], desc.vec[2]);
                ROT(O, v);
                O->u.gen.gp->appsrt->translate_ofs = *desc.vec[0];
            }
            break;
        case EfKind_QuakeS:
            CHK(0x1FA, 0x3F2);
            sc = 1.0f;
            mode = 1;
            spd = cmGetQuakeEfScaleS();
            t = desc.ival[0];
            prio = 1;
            loop = 0;
            anim = -1;
            goto L_spawn;
        case EfKind_QuakeM:
            CHK(0x1FA, 0x3FC);
            sc = 1.0f;
            mode = 2;
            spd = cmGetQuakeEfScaleM();
            t = desc.ival[0];
            prio = 2;
            loop = 0;
            anim = -1;
            goto L_spawn;
        case EfKind_QuakeL:
            CHK(0x1FA, 0x406);
            sc = 1.0f;
            mode = 3;
            spd = cmGetQuakeEfScaleL();
            t = desc.ival[0];
            prio = 3;
            loop = 0;
            anim = -1;
            goto L_spawn;
        case EfKind_QuakeLoop:
            CHK(0x1FA, 0x410);
            sc = 1.0f;
            mode = 0;
            spd = cmGetQuakeEfScaleLoop();
            t = desc.ival[0];
            prio = 1;
            loop = 1;
            anim = -1;
            goto L_spawn;
        case EfKind_QuakeFrame:
            CHK(0x1FB, 0x41A);
            sc = 1.0f;
            mode = 0;
            spd = cmGetQuakeEfScaleLoop();
            t = desc.ival[0];
            anim = desc.ival[2];
            prio = 1;
            loop = 0;
            goto L_spawn;
        case EfKind_QuakeSAll:
            CHK(0x1FE, 0x424);
            sc = 1.0f;
            mode = 1;
            spd = cmGetQuakeEfScaleS();
            h = 0;
            prio = 1;
            loop = 0;
            anim = -1;
            goto L_spawn2;
        case EfKind_QuakeMAll:
            CHK(0x1FE, 0x42E);
            sc = 1.0f;
            mode = 2;
            spd = cmGetQuakeEfScaleM();
            h = 0;
            prio = 2;
            loop = 0;
            anim = -1;
            goto L_spawn2;
        case EfKind_QuakeLAll:
            CHK(0x1FE, 0x438);
            sc = 1.0f;
            mode = 3;
            spd = cmGetQuakeEfScaleL();
            h = 0;
            prio = 3;
            loop = 0;
            anim = -1;
            goto L_spawn2;
        case EfKind_QuakeLoopAll:
            CHK(0x1FE, 0x442);
            sc = 1.0f;
            mode = 0;
            spd = cmGetQuakeEfScaleLoop();
            h = 0;
            prio = 1;
            loop = 1;
            anim = -1;
            goto L_spawn2;
        case EfKind_QuakeFrameAll:
            CHK(0x1FF, 0x44C);
            sc = 1.0f;
            mode = 0;
            spd = cmGetQuakeEfScaleLoop();
            anim = desc.ival[1];
            h = 0;
            prio = 1;
            loop = 1;
            goto L_spawn2;
        L_spawn:
            t = camGetNumberByPlayer(t);
            if (t == -1) {
                break;
            }
            h = cmGetQuakeListener(t);
            if (h == 0) {
                break;
            }
        L_spawn2:
            O = efModelCreateGObj(0x3A992, group, 0);
            if (O != NULL) {
                HSD_JObj* jj; jj = HSD_GObjGetHSDObj(O->u.gobj);
                efReqAnim(O, mode, 0.0f);
                if (loop != 0) {
                    efSetAnimLoop(O);
                } else if (anim != -1) {
                    efModelSetEndMode(O, 1, 0, anim);
                } else {
                    efModelSetEndMode(O, 2, 0, 0);
                }
                HSD_JObjSetScaleX(jj, spd);
                HSD_JObjSetScaleY(jj, spd);
                efSetScale(O, spd);
                O->quake_src = lbQuakeCreateJointSrc(h, prio, 0, 0, O->u.gobj, desc.pos, 0, sc, sc);
            }
            break;
        case EfKind_PushchargeEnd:
            CHK(0xC8, 0x493);
            break;
        case EfKind_PushchargeStarNormal:
            CHK(1, 0x4A1);
            O = efModelCreateGObj(EfKind_PushchargeStarNormal, group, 1);
            if (O != NULL) {
                efSetRenderCb(O, efPushchargeStarGX);
                if (desc.callback == NULL) {
                    efReqAnim(O, 0, 0.0f);
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                    efControlSetup(O, NULL, efChargeFade_Think, efChargeFade_Init, &desc);
                }
            }
            break;
        case EfKind_PushchargeStarLight:
            CHK(1, 0x4AF);
            O = efModelCreateGObj(EfKind_PushchargeStarLight, group, 1);
            if (O != NULL) {
                efSetRenderCb(O, efPushchargeStarGX);
                if (desc.callback == NULL) {
                    efReqAnim(O, 0, 0.0f);
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                    efControlSetup(O, NULL, efChargeFade_Think, efChargeFade_Init, &desc);
                }
            }
            break;
        case EfKind_PushchargeStarDevil:
            CHK(1, 0x4BD);
            O = efModelCreateGObj(EfKind_PushchargeStarDevil, group, 1);
            if (O != NULL) {
                efSetRenderCb(O, efPushchargeStarGX);
                if (desc.callback == NULL) {
                    efReqAnim(O, 0, 0.0f);
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                    efControlSetup(O, NULL, efChargeFade_Think, efChargeFade_Init, &desc);
                }
            }
            break;
        case EfKind_PushchargeStarWing:
            CHK(1, 0x4CB);
            O = efModelCreateGObj(EfKind_PushchargeStarWing, group, 1);
            if (O != NULL) {
                efSetRenderCb(O, efPushchargeStarGX);
                if (desc.callback == NULL) {
                    efReqAnim(O, 0, 0.0f);
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                    efControlSetup(O, NULL, efChargeFade_Think, efChargeFade_Init, &desc);
                }
            }
            break;
        case EfKind_PushchargeStarHydra:
            CHK(1, 0x4D9);
            O = efModelCreateGObj(EfKind_PushchargeStarHydra, group, 1);
            if (O != NULL) {
                efSetRenderCb(O, efPushchargeStarGX);
                if (desc.callback == NULL) {
                    efReqAnim(O, 0, 0.0f);
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                    efControlSetup(O, NULL, efChargeFade_Think, efChargeFade_Init, &desc);
                }
            }
            break;
        case EfKind_Copyfire3Run1:
            if (cmd != 0xC8) {
                Vec3 v;
                CHK(0x69, 0x53F);
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[0], desc.vec[1]);
                O = efCreatePtclAtPosRot(EfKind_P_1_CopyFireRunFire8FAll, group, desc.pos, &v);
            }
            break;
        case EfKind_Copyfire3Run2:
            if (cmd != 0xC8) {
                Vec3 v;
                CHK(0x69, 0x54D);
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[0], desc.vec[1]);
                O = efCreatePtclAtPosRot(EfKind_P_1_CopyFireRunFire16FAll, group, desc.pos, &v);
            }
            break;
        case EfKind_Copyfireput:
            CHK(0xC8, 0x55C);
            O = efModelCreateGObj(EfKind_Copyfireput, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, fn_efCopyfireput_Think, fn_efCopyfireput_Init, &desc);
            }
            break;
        case EfKind_CopyfireputEnd:
            CHK(0xC8, 0x565);
            O = efModelCreateGObj(EfKind_Copyfireput, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efControlSetup(O, NULL, fn_efCopyfireputEnd_Think, fn_efCopyfireputEnd_Init, &desc);
            }
            break;
        case EfKind_DamageFire:
            CHK(0xD5, 0x56E);
            O = efCreatePtclFollowPosRot(EfKind_P_1_DamageFAll, group, desc.jobj);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case EfKind_DamageFireSmoke:
            CHK(0xD5, 0x578);
            O = efCreatePtclFollowPosRot(EfKind_P_1_DamageFE, group, desc.jobj);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case EfKind_DamageThunder:
            CHK(0xD5, 0x582);
            O = efCreatePtclFollowPosRot(EfKind_P_1_DamagePAll, group, desc.jobj);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case EfKind_DamageFlat:
            CHK(0xD5, 0x58C);
            O = efCreatePtclFollowPosRot(EfKind_P_1_DamageFlat, group, desc.jobj);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case EfKind_DamageFreeze:
            CHK(0xD5, 0x596);
            O = efModelCreateGObj(EfKind_DamageFreeze, group, 1);
            if (O != NULL && desc.callback == NULL) {
                HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
            }
            break;
        case EfKind_DamageTornado:
            CHK(0xD5, 0x5A2);
            O = efModelCreateGObj(EfKind_DamageTornado, group, 1);
            if (O != NULL && desc.callback == NULL) {
                HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efReqAnim(O, 0, 0.0f);
                efSetAnimLoop(O);
            }
            break;
        case EfKind_DamageTornadoEnd:
            CHK(0xD5, 0x5AE);
            O = efModelCreateGObj(EfKind_DamageTornado, group, 1);
            if (O != NULL && desc.callback == NULL) {
                HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 1, 0.0f);
            }
            break;
        case EfKind_DamageFreezeBreak:
            O = efCreatePtclFollowPosRot(EfKind_P_1_IceBlockBreakAll, group, desc.jobj);
            if (O != NULL) {
                SCALE(O, desc.scale);
            }
            break;
        case EfKind_Copysleep:
            CHK(0xC8, 0x5C4);
            O = efCreatePtclFollowPos(EfKind_P_1_SleepEfAll, group, desc.jobj);
            break;
        case EfKind_CopysleepHana:
            CHK(0xC8, 0x5C8);
            O = efCreatePtclFollowPos(EfKind_P_1_SleepEfHanatyoutin, group, desc.jobj);
            break;
        case EfKind_Spinturn:
            O = efModelCreateGObj(EfKind_Spinturn, group, 1);
            if (O != NULL && desc.callback == NULL) {
                if (cmd == 0xD4) {
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                } else if (cmd == 0xD6) {
                    EffectModel_AttachToJObj(O, desc.jobj, 3);
                    efSetScale(O, desc.scale);
                } else {
                    __assert(FILE_, 0x5DA, CND);
                }
                if (desc.ival[0] == 0) {
                    efReqAnim(O, 3, 0.0f);
                } else {
                    efReqAnim(O, 0, 0.0f);
                }
                efControlSetup(O, efSpinturn_Think, NULL, fn_efSpinturn_Init, &desc);
            }
            break;
        case EfKind_SpinturnEnd:
            O = efModelCreateGObj(EfKind_Spinturn, group, 1);
            if (O != NULL && desc.callback == NULL) {
                if (cmd == 0xD4) {
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                } else if (cmd == 0xD6) {
                    EffectModel_AttachToJObj(O, desc.jobj, 3);
                    efSetScale(O, desc.scale);
                } else {
                    __assert(FILE_, 0x5F1, CND);
                }
                efModelSetEndMode(O, 2, 0, 0);
                if (desc.ival[0] == 0) {
                    efReqAnim(O, 5, 0.0f);
                } else {
                    efReqAnim(O, 2, 0.0f);
                }
            }
            break;
        case EfKind_Panicspinturn:
            CHK(0xD4, 0x5FA);
            O = efModelCreateGObj(EfKind_Panicspinturn, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                if (desc.ival[0] == 0) {
                    efReqAnim(O, 3, 0.0f);
                } else {
                    efReqAnim(O, 0, 0.0f);
                }
                efControlSetup(O, fn_efPanicspinturn_Think, NULL, fn_efPanicspinturn_Init, &desc);
            }
            break;
        case EfKind_PanicspinturnEnd:
            CHK(0xD4, 0x607);
            O = efModelCreateGObj(EfKind_Panicspinturn, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                if (desc.ival[0] == 0) {
                    efReqAnim(O, 5, 0.0f);
                } else {
                    efReqAnim(O, 2, 0.0f);
                }
            }
            break;
        case EfKind_Airwallhit:
            CHK(0x6E, 0x614);
            O = efModelCreateGObj(EfKind_Airwallhit, group, 0);
            if (O != NULL && desc.callback == NULL) {
                Vec3 v;
                j = HSD_GObjGetHSDObj(O->u.gobj);
                HSD_JObjSetTranslate(j, desc.pos);
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[0], desc.vec[1]);
                HSD_JObjSetRotationX(j, v.x);
                HSD_JObjSetRotationY(j, v.y);
                HSD_JObjSetRotationZ(j, v.z);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
                efControlSetup(O, efAirwallhit_Think, NULL, efAirwallhit_Init, &desc);
            }
            break;
        case EfKind_Kirbywaterripple:
            CHK(0x6D, 0x626);
            O = efModelCreateGObj(EfKind_Kirbywaterripple, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efSetOrientationMtx(O, desc.pos, desc.vec[0], desc.vec[1], desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Starshotbroken:
            CHK(0x68, 0x630);
            O = efModelCreateGObj(EfKind_Starshotbroken, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efControlSetup(O, efStarshotbroken_Think, NULL, efStarshotbroken_Init, &desc);
            }
            break;
        case EfKind_CheckBreakdoor:
            CHK(0x6E, 0x63B);
            frames = 0x3C;
            eid = EfKind_P_check_BreakDoorSmokeC;
            goto L_sub;
        case EfKind_IceBreakpoleB:
            CHK(0x6E, 0x641);
            frames = 0x3C;
            eid = EfKind_P_ice_IcePoleBreakB;
            goto L_sub;
        case EfKind_IceBreakpoleC:
            CHK(0x6E, 0x647);
            frames = 0x3C;
            eid = EfKind_P_ice_IcePoleBreakC;
            goto L_sub;
        case EfKind_MachineBreakfanA:
            CHK(0x6E, 0x64D);
            frames = 0x3C;
            eid = EfKind_P_machine_FanBreakA;
            goto L_sub;
        case EfKind_MachineBreakfanB:
            CHK(0x6E, 0x653);
            frames = 0x3C;
            eid = EfKind_P_machine_FanBreakB;
            goto L_sub;
        case EfKind_MachineBreakfanC:
            CHK(0x6E, 0x659);
            frames = 0x3C;
            eid = EfKind_P_machine_FanBreakC;
            goto L_sub;
        case EfKind_CityBreakEtc:
            CHK(0x6E, 0x65F);
            frames = 0x3C;
            eid = EfKind_P_yakumono_CityEtcBreakAll;
            goto L_sub;
        case EfKind_CityBreakStar:
            CHK(0x6E, 0x665);
            frames = 0x3C;
            eid = EfKind_P_yakumono_CityStarBreakAll;
            goto L_sub;
        case EfKind_Housedamage:
            CHK(0x6E, 0x66B);
            frames = 0x3C;
            eid = EfKind_P_yakumono_CityHouseDamageAll;
            goto L_sub;
        case 0x5A5B5:
            CHK(0x6E, 0x671);
            frames = 0x46;
            eid = EfKind_P_valley_KanbanBreakA;
            goto L_sub;
        case 0x5A5B6:
            CHK(0x6E, 0x677);
            frames = 0x46;
            eid = EfKind_P_valley_KanbanBreakB;
            goto L_sub;
        case 0x5A5B7:
            CHK(0x6E, 0x67D);
            frames = 0x46;
            eid = EfKind_P_valley_KanbanBreakC;
        L_sub:
            O = efModelCreateGObj(0x5A5B9, group, 1);
            if (O != NULL && desc.callback == NULL) {
                HSD_JObj* jj; jj = HSD_GObjGetHSDObj(O->u.gobj);
                efModelSetEndMode(O, 1, 0, frames);
                efControlSetup(O, efMove_Think, NULL, efMove_Init, &desc);
                objs[1] = efCreatePtclFollowPosRot(eid, group, jj);
            }
            break;
        case EfKind_Starslip:
            CHK(0xD7, 0x691);
            O = efCreatePtclFollowPos(EfKind_P_1_StarSlip, group, desc.jobj);
            if (O != NULL && O->u.gen.gp->appsrt != NULL) {
                Vec3 rot;
                Vec3 up = {0.0f, 1.0f, 0.0f};
                Vec3 side;
                f32 d = cmVec_Dot(&up, desc.vec[0]);
                if (d < 0.0f) {
                    d = -d;
                }
                if (d > 0.9f) {
                    up.x = desc.vec[0]->y;
                    up.y = desc.vec[0]->z;
                    up.z = desc.vec[0]->x;
                }
                lbvector_CrossNormalize(&up, desc.vec[0], &side);
                lbvector_CrossNormalize(desc.vec[0], &side, &up);
                lbVector_EulerAnglesFromPartialONB(&rot, desc.vec[0], &up);
                ROT(O, rot);
            }
            break;
        case 0x3A9A1:
            CHK(0x69, 0x6B3);
            O = efModelCreateGObj(0x3A9A1, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efSetOrientation(O, desc.pos, desc.vec[0], desc.vec[1]);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Nicelanding:
            CHK(0xD5, 0x6BD);
            O = efModelCreateGObj(EfKind_Nicelanding, group, 1);
            if (O != NULL && desc.callback == NULL) {
                HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Badlanding:
            CHK(0xDC, 0x6C9);
            O = efModelCreateGObj(EfKind_Badlanding, group, 1);
            if (O != NULL && desc.callback == NULL) {
                Vec3 v;
                HSD_JObj* jj; jj = HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.jobj, 1);
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[0], desc.vec[1]);
                HSD_JObjSetRotationX(jj, v.x);
                HSD_JObjSetRotationY(jj, v.y);
                HSD_JObjSetRotationZ(jj, v.z);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Normallanding:
            CHK(0xDC, 0x6DA);
            O = efCreatePtclFollowPos(EfKind_P_2_NormalLandingAll, group, desc.jobj);
            if (O != NULL && O->u.gen.gp->appsrt != NULL) {
                Vec3 v;
                lbVector_EulerAnglesFromPartialONB(&v, desc.vec[0], desc.vec[1]);
                ROT(O, v);
                O->u.gen.gp->appsrt->scale.x = desc.scale;
                O->u.gen.gp->appsrt->scale.y = desc.scale;
                O->u.gen.gp->appsrt->scale.z = desc.scale;
            }
            break;
        case EfKind_Ridestar:
            CHK(0xD5, 0x6FA);
            O = efModelCreateGObj(EfKind_Ridestar, group, 1);
            if (O != NULL && desc.callback == NULL) {
                HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_SnowCam:
            CHK(0x12C, 0x706);
            O = efModelCreateGObj(0x5A5B9, group, 0);
            if (O != NULL) {
                HSD_JObj* jj; jj = HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.cobj, 0x10);
                objs[1] = efCreatePtclFollowPos(EfKind_P_stadium_Snow, group, jj);
                efSetGroupOnlyCObj(group, desc.cobj);
            }
            break;
        case EfKind_Wheeldash:
            CHK(0xC8, 0x715);
            O = efModelCreateGObj(EfKind_Wheeldash, group, 0);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Waterripple:
            CHK(0x69, 0x71F);
            O = efModelCreateGObj(EfKind_Waterripple, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efSetOrientation(O, desc.pos, desc.vec[0], desc.vec[1]);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Oilripple:
            CHK(0x69, 0x729);
            O = efModelCreateGObj(EfKind_Oilripple, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efSetOrientation(O, desc.pos, desc.vec[0], desc.vec[1]);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Gravityhalf:
            CHK(0xC8, 0x733);
            O = efModelCreateGObj(EfKind_Gravityhalf, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efReqAnim(O, 0, 0.0f);
                efSetAnimLoop(O);
            }
            break;
        case EfKind_Hphalf:
            CHK(0xC8, 0x73D);
            O = efModelCreateGObj(EfKind_Hphalf, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efReqAnim(O, 0, 0.0f);
                efControlSetup(O, efHphalf_Think, NULL, fn_efHphalf_Init, &desc);
            }
            break;
        case EfKind_Meteobreak:
            CHK(0xC8, 0x747);
            O = efModelCreateGObj(EfKind_Meteobreak, group, 1);
            if (O != NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 7);
                efReqAnim(O, 0, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
            }
            break;
        case EfKind_Powerup:
            CHK(0xD5, 0x751);
            O = efModelCreateGObj(EfKind_Powerup, group, 1);
            if (O != NULL && desc.callback == NULL) {
                HSD_GObjGetHSDObj(O->u.gobj);
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_StationfireStart:
            O = efModelCreateGObj(0x57E44, group, 1);
            if (O != NULL) {
                if (cmd == 0xC8) {
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                } else if (cmd == 0x6D) {
                    Vec3 v;
                    HSD_GObjGetHSDObj(O->u.gobj);
                    lbVector_EulerAnglesFromPartialONB(&v, desc.vec[0], desc.vec[1]);
                    efSetTransRot(O, desc.pos, &v);
                    efSetScale(O, desc.scale);
                } else {
                    __assert(FILE_, 0x770, CND);
                }
                efReqAnim(O, 0, 0.0f);
                efControlSetup(O, efStationfireStart_Think, NULL, efStationfireStart_Init, &desc);
            }
            break;
        case EfKind_StationfireEnd:
            O = efModelCreateGObj(0x57E44, group, 1);
            if (O != NULL) {
                if (cmd == 0xC8) {
                    EffectModel_AttachToJObj(O, desc.jobj, 7);
                } else if (cmd == 0x6D) {
                    Vec3 v;
                    HSD_GObjGetHSDObj(O->u.gobj);
                    lbVector_EulerAnglesFromPartialONB(&v, desc.vec[0], desc.vec[1]);
                    efSetTransRot(O, desc.pos, &v);
                    efSetScale(O, desc.scale);
                } else {
                    __assert(FILE_, 0x788, CND);
                }
                efReqAnim(O, 2, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
            }
            break;
        case EfKind_Timebomb:
            CHK(0x6D, 0x78E);
            O = efModelCreateGObj(EfKind_Timebomb, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efSetOrientation(O, desc.pos, desc.vec[0], desc.vec[1]);
                efReqAnim(O, 0, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
                efSetAnimRate(O, desc.scale);
            }
            break;
        case EfKind_Timebombbreak:
            CHK(1, 0x79A);
            O = efModelCreateGObj(EfKind_Timebombbreak, group, 1);
            if (O != NULL) {
                efReqAnim(O, 0, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
                if (desc.callback == NULL) {
                    efSetTransRot(O, desc.pos, NULL);
                }
            }
            break;
        case EfKind_Starshot:
            CHK(0x68, 0x7A7);
            O = efModelCreateGObj(EfKind_Starshot, group, 0);
            if (O != NULL) {
                Vec3 v = {0.0f, 1.0f, 0.0f};
                Vec3 w;
                efVecCross(&v, desc.vec[0], &w);
                if (PSVECMag(&w) < 1e-5f) {
                    v.x = 1.0f;
                    v.z = 0.0f;
                    v.y = 0.0f;
                    efVecCross(&v, desc.vec[0], &w);
                }
                lbvector_NormalizeWithAxisFallback(&w, &w);
                lbvector_CrossNormalize(desc.vec[0], &w, &v);
                efSetOrientation(O, desc.pos, desc.vec[0], &v);
                j = GObj_GetJObjAtIndex(O->u.gobj, 1);
                HSD_JObjSetRotationZ(j, 6.283185307179586 * efRandf());
                efReqAnim(O, 0, 0.0f);
                efModelSetEndMode(O, 2, 0, 0);
            }
            break;
        case EfKind_Bombonebreak:
            O = efModelCreateGObj(EfKind_Bombonebreak, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efSetTransRot(O, desc.pos, NULL);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Icerunsmoke:
            O = efModelCreateGObj(EfKind_Icerunsmoke, group, 0);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efReqAnim(O, 0, 0.0f);
                efSetAnimLoop(O);
            }
            break;
        case EfKind_Paneleffect:
            CHK(0xD5, 0x7D4);
            O = efModelCreateGObj(EfKind_Paneleffect, group, 0);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, 0, 0.0f);
            }
            break;
        case EfKind_Bombpoint:
            CHK(0x64, 0x7DF);
            O = efModelCreateGObj(EfKind_Bombpoint, group, 0);
            if (O != NULL && desc.callback == NULL) {
                efSetTransRot(O, desc.pos, NULL);
                efReqAnim(O, 0, 0.0f);
                efSetAnimLoop(O);
            }
            break;
        case EfKind_Dededehammer:
            CHK(0xD6, 0x7E9);
            O = efModelCreateGObj(EfKind_Dededehammer, group, 1);
            if (O != NULL && desc.callback == NULL) {
                EffectModel_AttachToJObj(O, desc.jobj, 3);
                efSetScale(O, desc.scale);
                efModelSetEndMode(O, 2, 0, 0);
                efReqAnim(O, desc.ival[0], 0.0f);
            }
            break;
        case 0x5A5B8:
            CHK(1, 0x7F4);
            O = efModelCreateGObj(0x5A5B9, group, 1);
            if (O != NULL) {
                objs[1] = efCreatePtclFollowSRT(EfKind_P_2_GoalEffectAll, group, HSD_GObjGetHSDObj(O->u.gobj));
            }
            break;
        }
    }

    for (i = 0; i < 5; i++) {
        if (objs[i] != NULL) {
            objs[i]->owner = owner;
            efSetPly(objs[i], ply);
        }
    }
    if (objs[0] != NULL) {
        if (desc.callback != NULL) {
            desc.callback(objs[0]);
        }
        result = objs[0]->id;
    }
    return result;
}
