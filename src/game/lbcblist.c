#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/lbcblist.h"

HSD_ObjAllocData lbCbList_node_alloc_data; 

void lbCbListInit(void) {
    HSD_ObjAllocInit(&lbCbList_node_alloc_data, sizeof(LbCbNode), 4);
}

LbCbNode* lbCbListAdd(LbCbNode* head, void* key, void (*cb)(void* key)) {
    LbCbNode* n = HSD_ObjAlloc(&lbCbList_node_alloc_data);
    LbCbNode* p;
    n->key = key;
    n->cb = cb;
    n->next = NULL;
    if (head != NULL) {
        p = head;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = n;
        n = head;
    }
    return n;
}

LbCbNode* lbCbListRemove(LbCbNode* head, void* key) {
    LbCbNode* cur;
    LbCbNode* first;
    LbCbNode* next;
    LbCbNode* prev;
    if (head != NULL) {
        first = cur = head;
        while (cur != NULL) {
            next = cur->next;
            if (cur->key == key) {
                if (cur == first) {
                    first = cur->next;
                } else {
                    prev->next = cur->next;
                }
                HSD_ObjFree(&lbCbList_node_alloc_data, cur);
            } else {
                prev = cur;
            }
            cur = next;
        }
        return first;
    }
    return NULL;
}

LbCbNode* lbCbListRun(LbCbNode* head) {
    LbCbNode* cur;
    LbCbNode* next;
    if (head != NULL) {
        cur = head;
        while (cur != NULL) {
            next = cur->next;
            cur->cb(cur->key);
            HSD_ObjFree(&lbCbList_node_alloc_data, cur);
            cur = next;
        }
    }
    return NULL;
}
