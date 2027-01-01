#include "types.h"
#include "game/lbcolanim.h"
#include "game/cmlib.h"

void Command_Reset(Script* s) {
    s->cur = NULL;
}

void Command_SynchronousTimer(Script* s) {
    s->timer = s->timer + (f32)(*s->cur & 0x03FFFFFF);
    s->cur++;
}

void Command_AsynchronousTimer(Script* s) {
    s->timer = (f32)(*s->cur & 0x03FFFFFF) - s->frame;
    s->cur++;
}

void Command_SetLoop(Script* s) {
    s->stack[s->sp++] = (u32)(s->cur + 1);
    s->stack[s->sp++] = *s->cur & 0x03FFFFFF;
    s->cur++;
}

void Command_ExecuteLoop(Script* s) {
    s->stack[s->sp - 1]--;
    if ((s32)s->stack[s->sp - 1] != 0) {
        s->cur = (u32*)s->stack[s->sp - 2];
        return;
    }
    s->cur++;
    s->sp -= 2;
}

void Command_Subroutine(Script* s) {
    s->cur++;
    s->stack[s->sp++] = (u32)(s->cur + 1);
    s->cur = (u32*)*s->cur;
}

void Command_Return(Script* s) {
    s->cur = (u32*)s->stack[--s->sp];
}

void Command_Goto(Script* s) {
    s->cur++;
    s->cur = (u32*)*s->cur;
}

void Command_SetTimerAnimation(Script* s) {
    s->cur++;
    s->timer = 3.4028235e38f;
}

void Command_ApplyCamFlash(Script* s) {
    ScriptCmd* c = (ScriptCmd*)s->cur;
    camApplyFlashAll(c->a, c->b);
    s->cur++;
}

void Command_ResetCamFlash(Script* s) {
    camResetFlashAll();
    s->cur++;
}

void Command_Clear(Script* s) {
    s->cur = NULL;
}

/* the common opcodes */
void (*Command_FuncTable[11])(Script*) = {
    Command_Reset,
    Command_SynchronousTimer,
    Command_AsynchronousTimer,
    Command_SetLoop,
    Command_ExecuteLoop,
    Command_Subroutine,
    Command_Return,
    Command_Goto,
    Command_SetTimerAnimation,
    Command_ApplyCamFlash,
    Command_ResetCamFlash,
};

s32 Command_Execute(Script* s, u32 op) {
    if (op < 11) {
        Command_FuncTable[op](s);
        return 1;
    }
    return 0;
}
