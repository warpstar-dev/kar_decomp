#include "types.h"
#include "dolphin/arq.h"
#include "game/lbaudio.h"

/* The ARAM request queue's nodes (Melee's lbarq.c has the same object): a node is on the list of its state. Only the
 * init is left in this game; nothing takes a node off the free list,
 * and the tenth node is never put on it. */
enum {
    LbArqState_Free,
    LbArqState_Pending,
    LbArqState_Done,
    LbArqState_Max
};

typedef struct LbArqNode {
    /* 0x00 */ struct LbArqNode* next;
    /* 0x04 */ s32 state; /* LbArqState_* */
    /* 0x08 */ ARQRequest request;
    /* 0x28 */ void (*callback)(void* arg);
    /* 0x2C */ void* arg;
} LbArqNode; /* size 0x30 */

typedef struct LbArqGlobal {
    /* 0x000 */ LbArqNode nodes[10];
    /* 0x1E0 */ LbArqNode* list[LbArqState_Max]; /* by state */
} LbArqGlobal; /* size 0x1EC */

LbArqGlobal lbArqGlobal;

void lbArqInit(void)
{
    int i;

    lbArqGlobal.list[LbArqState_Free] = NULL;
    lbArqGlobal.list[LbArqState_Pending] = NULL;
    lbArqGlobal.list[LbArqState_Done] = NULL;
    lbArqGlobal.list[LbArqState_Free] = &lbArqGlobal.nodes[0];
    for (i = 0; i < 9; i++) {
        LbArqNode* n = &lbArqGlobal.nodes[i];
        n->next = n + 1;
        n->state = LbArqState_Free;
    }
    lbArqGlobal.nodes[8].next = NULL;
    lbArqGlobal.nodes[8].state = LbArqState_Free;
}
