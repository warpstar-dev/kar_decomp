#include "types.h"
#include "game/a2d_kirbydisp.h"

/* GameScript's per-frame step: count the wait down, or run commands until one waits or the script ends */
extern "C" void GameScript_Update(GameScript* s) {
    if (s->script != 0 && s->var_paused == 0) {
        if (s->wait != 0) {
            s->wait -= 1;
        } else {
            while (s->script != 0 && s->wait == 0) {
                s32 idx = s->pos;
                ScriptOpEntry* entry = &((ScriptOpEntry*)s->script)[idx];
                switch (entry->op) {
                case 1:
                    s->wait = entry->arg;
                    break;
                case 2:
                    s->loopPos = idx;
                    break;
                case 3:
                    if (s->looping == 0) {
                        if (entry->arg > 0) {
                            s->loopCount = entry->arg - 1;
                        } else {
                            s->loopCount = -1;
                        }
                        s->looping = 1;
                    }
                    if (s->loopCount < 0 || s->loopCount-- != 0) {
                        s->pos = s->loopPos;
                    } else {
                        s->looping = 0;
                    }
                    break;
                case 4:
                    s->run(entry->op, entry->arg);
                    break;
                case 5:
                    s->script = 0;
                    break;
                default:
                    break;
                }
                s->pos += 1;
            }
            if (s->wait != 0) {
                s->wait -= 1;
            }
        }
    }
}
