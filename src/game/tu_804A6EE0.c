#include "game/grwork.h"

/* kind 60: one state without callbacks; the file has no code of its own */
GroundYakuStateFuncs grYakuKind60_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
};

GroundYakuFuncs grYakuKind60_Funcs = { grYakuKind60_StateTable, NULL, NULL, NULL, NULL };
