#ifndef _KAR_LBCBLIST_H_
#define _KAR_LBCBLIST_H_

/*
 * a keyed callback list (0x80072514..0x800726E0, no file string): nodes of 0xC bytes from the pool
 * lbCbList_node_alloc_data (HSD_ObjAllocInit(.., sizeof(LbCbNode), 4) in lbCbListInit). lbCbListAdd appends {key, cb}
 * and returns the head, lbCbListRemove unlinks and frees every node with key, lbCbListRun calls cb(key) for each node
 * and frees the list (returns NULL, the new head). Holders keep the head: RdWork.cb_list (Rider_AddCallback add /
 * Rider_RemoveCallback remove / Rider_RunCallbacks run; wnguided registers itself with its WnGuided as the key) and the
 * enemy work's cb_list.
 */

#include "types.h"
#include "sysdolphin/baselib/objalloctypes.h"

typedef struct LbCbNode {
    struct LbCbNode* next;
    void* key;                          /* compared unsigned (lbCbListRemove); wnguided passes its WnGuided */
    void (*cb)(void* key);
} LbCbNode;

extern HSD_ObjAllocData lbCbList_node_alloc_data;

LbCbNode* lbCbListAdd(LbCbNode* head, void* key, void (*cb)(void* key));
LbCbNode* lbCbListRemove(LbCbNode* head, void* key);
LbCbNode* lbCbListRun(LbCbNode* head);

void lbCbListInit(void);

#endif
