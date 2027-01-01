#ifndef _GAME_LBLIGHT_H_
#define _GAME_LBLIGHT_H_

/*
 * lblight (0x80057514-0x800577B8; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

/* A scene archive's light entry (Melee's LightList, sc/types.h): the light desc and its anim list. */
typedef struct LightList {
    struct HSD_LightDesc* desc;
    struct HSD_LightAnim** anims;
} LightList;

struct HSD_LObj;
struct HSD_LObj* LObj_FindAmbient(struct HSD_LObj* cur);
struct HSD_LObj* LObj_FindInfinite(struct HSD_LObj* cur);
void LObj_Scale(struct HSD_LObj* lobj, f32 scale);
/* loads a NULL-terminated LightList* array (a scene desc's lights) as a chain of LObjs; returns the first */
struct HSD_LObj* LObj_CreateAll(LightList** list);

#endif
