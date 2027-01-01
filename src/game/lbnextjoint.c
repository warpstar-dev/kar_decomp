#include "types.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/lbairride.h"

HSD_MatAnimJoint* var_matAnimJointStack[20];

/* one step of a depth-first walk of a material-animation joint tree (*pn, stack depth *pd; the parents in var_matAnimJointStack) */
void lbNextMatAnimJoint(HSD_MatAnimJoint** pn, s32* pd) {
    HSD_MatAnimJoint* n = *pn;
    s32 d = *pd;

    if (n->child != NULL) {
        var_matAnimJointStack[d++] = n;
        n = n->child;
    } else if (n->next != NULL) {
        n = n->next;
    } else {
        while (1) {
            if (d == 0) {
                n = NULL;
                break;
            } else if (var_matAnimJointStack[d - 1]->next != NULL) {
                n = var_matAnimJointStack[--d]->next;
                break;
            } else {
                d--;
            }
        }
    }
    *pn = n;
    *pd = d;
}

HSD_Joint* var_jointStack[20];

/* one step of a depth-first walk of a joint desc tree (*pn, stack depth *pd; the parents in var_jointStack) */
void lbNextJoint(HSD_Joint** pn, s32* pd) {
    HSD_Joint* n = *pn;
    s32 d = *pd;

    if (n->child != NULL) {
        var_jointStack[d++] = n;
        n = n->child;
    } else if (n->next != NULL) {
        n = n->next;
    } else {
        while (1) {
            if (d == 0) {
                n = NULL;
                break;
            }
            if (var_jointStack[d - 1]->next != NULL) {
                n = var_jointStack[--d]->next;
                break;
            }
            d--;
        }
    }
    *pn = n;
    *pd = d;
}
