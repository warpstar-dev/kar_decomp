#include "types.h"
#include "game/gmglobal.h"
#include "game/a2d_game_lib.h"

/* the live RaceInfo (game/a2d_raceinfo.h): the gmGlobal block gmGetRaceInfo returns */
struct RaceInfo* RaceInfo_Get() {
    return gmGetRaceInfo();
}
