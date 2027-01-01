#include "types.h"
#include "game/plclearchecker.h"
#include "game/efrequest.h"

/* Effect kinds that are not spawned in split screen: one table for two views, a second one that
 * also applies with three or four. Both hold a single -1 entry. */
#define EF_SPLIT_SKIP_NUM 1
s32 var_efSplitSkipKinds[EF_SPLIT_SKIP_NUM] = { -1 };
s32 var_efMultiSplitSkipKinds[EF_SPLIT_SKIP_NUM] = { -1 };

static inline BOOL efKindNotInTable(s32* tbl, s32 kind) {
    s32 i;
    s32* p = tbl;
    for (i = 0; i < EF_SPLIT_SKIP_NUM; i++, p++) {
        if (*p == kind) {
            return FALSE;
        }
    }
    return TRUE;
}

/* Whether effect `kind` may be spawned with the current number of player views. */
BOOL efCheckToCreate(s32 kind) {
    s8 n = gmGetPlyViewNum();
    if (n == 1) {
        return TRUE;
    }
    if (n == 2) {
        return efKindNotInTable(var_efSplitSkipKinds, kind);
    }
    if (n > 2) {
        if (!efKindNotInTable(var_efSplitSkipKinds, kind)) {
            return FALSE;
        }
        return efKindNotInTable(var_efMultiSplitSkipKinds, kind);
    }
    return TRUE;
}
