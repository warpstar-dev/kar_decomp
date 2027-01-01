#ifndef GAME_EMUPDATE_H
#define GAME_EMUPDATE_H

/* emupdate.c (proven text 0x8020335C..0x802038C4): the enemy move update. Prototypes, address order. */

#include "types.h"
#include "game/emwork.h"

#ifdef __cplusplus
extern "C" {
#endif

void EnemyActor_FlyForward(EmWork* p);

#ifdef __cplusplus
}
#endif

#endif
