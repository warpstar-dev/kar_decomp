#include "types.h"
#include "game/wnlib.h"
#include "game/efdata.h"
#include "game/wnwork.h"

void wnAllocEfGroups(WnWork* p) {
    p->ef_group[0] = efAllocGroup();
    p->ef_group[1] = efAllocGroup();
}

void wnFreeEfGroups(WnWork* p) {
    efKillGroup(p->ef_group[0]);
    efKillGroup(p->ef_group[1]);
    efFreeGroup(p->ef_group[0]);
    efFreeGroup(p->ef_group[1]);
}

/* kills the effect group in WnWork.ef_group */
void wnDestroyEfGroup(WnWork* p) {
    efDestroyGroup(p->ef_group[0]);
}

/* kills the effect group in WnWork.ef_group[1] */
void wnDestroyStateEfGroup(WnWork* p) {
    efDestroyGroup(p->ef_group[1]);
}
