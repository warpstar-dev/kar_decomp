#include "types.h"
#include "game/lbkdcoll.h"

s32 lbKdCollCollectKindNodes(LbKdColl* a, LbKdtree* tree, s32 c, MpCollAabb* box) {
    a->nodeNum = 0;
    return lbKdCollCollectKindNodesSub(a, tree, c, 0, box);
}
