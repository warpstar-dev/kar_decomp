#include "types.h"
#include "game/a2d_gameeffect.h"

/* the particle bank of effect `id`: the ids from 1000 on are the course's */
extern "C" u16 GameEffect_GetBank(GameEffect* self, s32 id) {
    if (id > 999) {
        return self->memento->course_bank;
    }
    return self->memento->common_bank;
}
