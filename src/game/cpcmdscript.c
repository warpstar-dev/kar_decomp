#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "game/rdwork.h"
#include "game/cpwork.h"
#include "game/cpdata.h"

void cpcmdscript_TickCommandStream(RdWork* g)
{
    CpWork* cp = g->cpu;
    u8* p;
    s32 c;

    if (cp->cmd_read_ptr == NULL) {
        return;
    }
    if (cp->wait == 0) {
        return;
    }
    cp->wait--;
    if (cp->wait != 0) {
        return;
    }
    p = cp->cmd_read_ptr;
    if (!(cp->cmd_read_ptr >= cp->cmd_buff)) {
        OSReport("cmd_read_ptr bad address\n");
        __assert("cpcmdscript.c", 0x25, "cp->cmd_read_ptr>=cp->cmd_buff");
    }
    if (!(cp->cmd_read_ptr < cp->cmd_buff + Cp_CmdBuff_Max)) {
        OSReport("cmd_read_ptr over address\n");
        __assert("cpcmdscript.c", 0x26, "cp->cmd_read_ptr<cp->cmd_buff+Cp_CmdBuff_Max");
    }
    while (cp->wait == 0) {
        c = *p++;
        switch (c) {
        default:
            OSReport("no support cmd %d\n", c);
            __assert("cpcmdscript.c", 0x2F, "0");
            break;
        case Cp_Cmd_AOn:
            cp->buttons |= 0x100;
            break;
        case Cp_Cmd_AOff:
            cp->buttons &= ~0x100;
            break;
        case Cp_Cmd_Clear:
            cp->buttons = 0;
            break;
        case Cp_Cmd_StickX:
            cp->stickX = (s8)*p++;
            break;
        case Cp_Cmd_StickY:
            cp->stickY = (s8)*p++;
            break;
        case Cp_Cmd_AOnWait:
            cp->buttons |= 0x100;
            cp->wait = *p++;
            break;
        case Cp_Cmd_AOffWait:
            cp->buttons &= ~0x100;
            cp->wait = *p++;
            break;
        case Cp_Cmd_Wait:
            cp->wait = *p++;
            break;
        case Cp_Cmd_StickXAdd: {
            s32 m = (s8)p[1];
            s32 d = (s8)p[0];
            s32 v;
            p += 2;
            v = cp->stickX + d;
            if (v > m) {
                v = m;
            } else if (v < -m) {
                v = -m;
            }
            cp->stickX = v;
            break;
        }
        case Cp_Cmd_StickXToward: {
            s32 m = ((s8*)p)[0];
            s32 t = ((s8*)p)[1];
            s32 dd;
            s32 v;
            p += 2;
            dd = t - cp->stickX;
            if (dd > m) {
                v = cp->stickX + m;
            } else if (dd < -m) {
                v = cp->stickX - m;
            } else {
                v = t;
            }
            if (v > 0x7F) {
                v = 0x7F;
            } else if (v < -0x80) {
                v = -0x80;
            }
            cp->stickX = v;
            break;
        }
        case Cp_Cmd_End:
            cp->wait = 0;
            cp->cmd_read_ptr = NULL;
            return;
        }
    }
    cp->cmd_read_ptr = p;
}

void cpcmdscript_BeginCommandBuffer(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    p->cmd_write_ptr = p->cmd_buff;
    cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOff);
}

void cpcmdscript_AppendCommandByte(RdWork* gobj, u8 cmd) {
    CpWork* cp = gobj->cpu;
    if (cp->cmd_read_ptr >= cp->cmd_buff + Cp_CmdBuff_Max) {
        OSReport("cmd_read_ptr over\n");
        __assert("cpcmdscript.c", 0x96, "cp->cmd_read_ptr<cp->cmd_buff+Cp_CmdBuff_Max");
    }
    *cp->cmd_write_ptr = cmd;
    cp->cmd_write_ptr++;
}

void cpcmdscript_AppendCommandBytes2(RdWork* gobj, u8 a, u8 b) {
    cpcmdscript_AppendCommandByte(gobj, a);
    cpcmdscript_AppendCommandByte(gobj, b);
}

void cpcmdscript_AppendCommandBytes3(RdWork* gobj, u8 a, u8 b, u8 c) {
    cpcmdscript_AppendCommandByte(gobj, a);
    cpcmdscript_AppendCommandByte(gobj, b);
    cpcmdscript_AppendCommandByte(gobj, c);
}

void cpcmdscript_FinalizeCommandBuffer(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    if (p->cmd_read_ptr >= p->cmd_buff + Cp_CmdBuff_Max) {
        OSReport("cmd_read_ptr over\n");
        __assert("cpcmdscript.c", 0x96, "cp->cmd_read_ptr<cp->cmd_buff+Cp_CmdBuff_Max");
    }
    *p->cmd_write_ptr = Cp_Cmd_End;
    p->cmd_write_ptr++;
    p->cmd_read_ptr = p->cmd_buff;
    p->wait = 1;
}

void cpcmdscript_ResetCommandStreamState(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    p->buttons = 0;
    p->stickX = 0;
    p->stickY = 0;
    p->cmd_read_ptr = NULL;
    p->wait = 0;
    p->cmd_write_ptr = p->cmd_buff;
}
