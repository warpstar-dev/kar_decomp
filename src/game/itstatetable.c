#include "types.h"
#include "game/itwork.h"
#include "game/itcommonstate.h"

/* the states every item kind shares; no code */
ItStateDesc itCommon_StateTable[3] = {
    { -1, { itExpire_Anim, itExpire_Phys, itExpire_Coll, itExpire_PostColl } },
    { -1, { itBreak_Anim, itBreak_Phys, itBreak_Coll, itBreak_PostColl } },
    { -1, { fn_itAttach_Anim, fn_itAttach_Phys, fn_itAttach_Coll, itAttach_PostColl } },
};
