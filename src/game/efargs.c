#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "msl/stdarg.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "game/plclearchecker.h"
#include "game/cmlib.h"
#include "game/efrequest.h"
#include "game/plwork.h"
#include "sysdolphin/baselib/gobjtypes.h"

static Vec3 var_efArgPos;
static Vec3 lbl_8055DBA4;
static Vec3 var_efArgForward;
static Vec3 var_efArgUp;

s32 efReadArgs(s32 cmd, va_list ap, EfArgs* args, s32 kind)
{
    s32 r;
    args->callback = NULL;
    args->vec[0] = NULL;
    args->vec[1] = NULL;
    args->vec[2] = NULL;
    args->pos = NULL;
    args->jobj = NULL;
    args->var_second_jobj = NULL;
    args->ival[0] = 0;
    args->ival[1] = 0;
    args->ival[2] = 0;
    args->scale = 0.0f;
    args->var_vel_keep = 0.0f;
    args->cobj = NULL;
    r = 0;
    switch (cmd) {
    case 0x1:
        args->callback = va_arg(ap, EfArgsCallback);
        break;
    case 0x64:
        args->pos = va_arg(ap, void*);
        break;
    case 0x67:
        args->pos = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x190:
        args->vec[0] = va_arg(ap, void*);
        break;
    case 0x12C:
        args->cobj = va_arg(ap, void*);
        break;
    case 0xC8:
    case 0xC9:
    case 0xCA:
    case 0xCB:
    case 0xCC:
    case 0xCD:
    case 0xCE:
    case 0xCF:
        args->jobj = va_arg(ap, void*);
        break;
    case 0xD0:
    case 0xD1:
        args->jobj = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0xD2:
        args->jobj = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        break;
    case 0xD3:
        args->jobj = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        break;
    case 0x1F4:
        args->ival[0] = va_arg(ap, s32);
        break;
    case 0x1F5:
        args->ival[0] = va_arg(ap, s32);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x1F6:
        args->ival[0] = va_arg(ap, s32);
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x1F7:
        args->ival[0] = va_arg(ap, s32);
        args->ival[1] = va_arg(ap, s32);
        break;
    case 0x1F8:
        args->ival[0] = va_arg(ap, s32);
        args->ival[1] = va_arg(ap, s32);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x1F9:
        args->ival[0] = va_arg(ap, s32);
        args->ival[1] = va_arg(ap, s32);
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x1FA:
        args->ival[0] = va_arg(ap, s32);
        args->ival[1] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        break;
    case 0x1FB:
        args->ival[0] = va_arg(ap, s32);
        args->ival[1] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        args->ival[2] = va_arg(ap, s32);
        break;
    case 0x1FC:
        args->ival[0] = va_arg(ap, s32);
        args->ival[1] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x1FD:
        args->ival[0] = va_arg(ap, s32);
        args->ival[1] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x1FE:
        args->ival[0] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        break;
    case 0x1FF:
        args->ival[0] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        args->ival[1] = va_arg(ap, s32);
        break;
    case 0x200:
        args->ival[0] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x201:
        args->ival[0] = va_arg(ap, s32);
        args->pos = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x258:
        args->scale = *va_arg(ap, f32*);
        break;
    case 0xD4:
        args->jobj = va_arg(ap, void*);
        args->ival[0] = va_arg(ap, s32);
        break;
    case 0xD5:
        args->jobj = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0xD6:
        args->jobj = va_arg(ap, void*);
        args->ival[0] = va_arg(ap, s32);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0xDA:
        args->jobj = va_arg(ap, void*);
        args->var_second_jobj = va_arg(ap, void*);
        args->ival[0] = va_arg(ap, s32);
        break;
    case 0xD7:
        args->jobj = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        break;
    case 0xD8:
        args->jobj = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        break;
    case 0xD9:
        args->jobj = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        args->vec[2] = va_arg(ap, void*);
        break;
    case 0xDB:
        args->jobj = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0xDC:
        args->jobj = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x65:
        args->pos = va_arg(ap, void*);
        args->ival[0] = va_arg(ap, s32);
        break;
    case 0x68:
        args->pos = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        break;
    case 0x66:
        args->pos = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x6A:
        args->pos = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x69:
        args->pos = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        break;
    case 0x6B:
        args->pos = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x6C:
        args->pos = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x6D:
        args->pos = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x6E:
        args->pos = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        args->vec[2] = va_arg(ap, void*);
        break;
    case 0x6F:
        args->pos = va_arg(ap, void*);
        args->vec[0] = va_arg(ap, void*);
        args->vec[1] = va_arg(ap, void*);
        args->vec[2] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x191:
        args->vec[0] = va_arg(ap, void*);
        args->ival[0] = va_arg(ap, s32);
        break;
    case 0x192:
        args->vec[0] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        break;
    case 0x193:
        args->vec[0] = va_arg(ap, void*);
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x259:
        args->scale = *va_arg(ap, f32*);
        args->var_vel_keep = *va_arg(ap, f32*);
        break;
    case 0x3E8:
    case 0x3E9:
    case 0x3EA:
    case 0x3EB:
    case 0x3EC:
    case 0x3ED:
    case 0x3EE:
    case 0x3EF:
    case 0x3F0:
    case 0x3F1:
    case 0x3F2:
        r = 1;
        if (kind == 5) {
            kind = 0;
        }
        if (cmd == 0x3EA) {
            var_efArgPos.x = var_efArgPos.y = var_efArgPos.z = 0.0f;
        } else {
            plGetPosition(kind, &var_efArgPos);
        }
        args->pos = &var_efArgPos;
        lbl_8055DBA4.x = lbl_8055DBA4.y = 0.0f;
        lbl_8055DBA4.z = (-1.0f);
        args->vec[0] = &lbl_8055DBA4;
        var_efArgForward.x = var_efArgForward.y = 0.0f;
        var_efArgForward.z = 1.0f;
        args->vec[1] = &var_efArgForward;
        var_efArgUp.x = var_efArgUp.z = 0.0f;
        var_efArgUp.y = 1.0f;
        args->vec[2] = &var_efArgUp;
        if (cmd == 0x3F2) {
            plGetForwardAndUpVector(kind, &var_efArgForward, &lbl_8055DBA4);
        }
        args->jobj = args->var_second_jobj = plGetRiderGObj(kind)->hsd_obj
;
        args->cobj = camGetCObj(0);
        args->ival[0] = args->ival[1] = 0;
        args->scale = args->var_vel_keep = 1.0f;
        if (cmd == 0x3EB || cmd == 0x3F1) {
            args->scale = 10.0f;
        }
        break;
    case 0x0:
        break;

    default:
        OSReport("effect: no support arg type = %d ", cmd);
        __assert("efargs.c", 0x13F, "0");
        break;
    }
    return r;
}
