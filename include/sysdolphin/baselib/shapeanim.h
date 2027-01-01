#ifndef _KAR_HSD_SHAPEANIM_H_
#define _KAR_HSD_SHAPEANIM_H_

/* HSD shape animation joint tree (HSD_ShapeAnimJoint, Melee sysdolphin/baselib/shapeanim.h). */

#include "types.h"

/* HSD_ShapeAnim and HSD_ShapeAnimDObj, Melee layout. */
typedef struct HSD_ShapeAnim {
    struct HSD_ShapeAnim* next;
    struct HSD_AObjDesc* aobjdesc;
} HSD_ShapeAnim;

typedef struct HSD_ShapeAnimDObj {
    struct HSD_ShapeAnimDObj* next;
    HSD_ShapeAnim* shapeanim;
} HSD_ShapeAnimDObj;

typedef struct HSD_ShapeAnimJoint {
    struct HSD_ShapeAnimJoint* child;
    struct HSD_ShapeAnimJoint* next;
    HSD_ShapeAnimDObj* shapeanimdobj;
} HSD_ShapeAnimJoint;

#endif
