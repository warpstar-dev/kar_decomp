#ifndef GAME_ABILITY_H
#define GAME_ABILITY_H

/*
 * Copy abilities (rdKirbyCopy<X>_GiveHat / rdKirbyCopy<X>_LoadHat): a model description of the
 * player's model table (models[k], k per ability), whose joint / material anim are loaded on the hat.
 */

#include "types.h"
#include "game/rdwork.h"

typedef struct ModelDesc {
    struct HSD_Joint* joint;
    struct HSD_MatAnimJoint* matanim;
    PartsVisDesc groups;                /* 0x08: the display-group table (the block rdInitModelGroups
                                         * reads; as RdModelBranchDesc.groups) */
    union {
        struct HSD_AnimJoint* animjoint; /* 0x18: the hat's joint animation (HSD_JObjAddAnimAll(jobj, animjoint, NULL, NULL)) */
        struct HSD_AnimJoint* animjoints[4]; /* 0x18: Spike (models[6]): one per needle state (rdKirbyCopyNeedle_SetHatAnim) */
        RdModelBranchDesc branch;       /* 0x18: Wing (models[10]): the Bird hat's branch block (rdKirbyCopyWing_GiveHat ->
                                         * Rider_AttachModel, rdKirbyCopyWing_RemoveHat -> Rider_DetachModel) */
    };
} ModelDesc;

/* the hat code's rider work is RdWork (game/rdwork.h): data->models (RdData 0x24), hat (RdKirbyHat at 0x08FC),
 * hat_loaded (set once the hat model is loaded), ability.spike.needle.st (the Spike needle state). */

#endif
