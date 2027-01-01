#ifndef GAME_SCTYPES_H
#define GAME_SCTYPES_H

/* Scene description types (Melee sc/types.h). DynamicModelDesc is what an archive's "<name>_scene_models" symbol
 * lists (a NULL-terminated DynamicModelDesc* array): the menus' scene-model sets (mnglobal.h) and JObj_AddAnimSet use
 * it, so it has a header of its own that the menu headers include without the Air Ride library prototypes. */

#include "types.h"

union HSD_CObjDesc;
struct HSD_CameraAnim;

/* A model with its animations (Melee sc/types.h DynamicModelDesc): the joint desc and the NULL-terminated anim /
 * matanim / shapeanim joint lists; JObj_AddAnimSet(jobj, idx, desc) adds the idx-th entry of each list. */
typedef struct DynamicModelDesc {
    struct HSD_Joint* joint;
    struct HSD_AnimJoint** anims;
    struct HSD_MatAnimJoint** matanims;
    struct HSD_ShapeAnimJoint** shapeanims;
} DynamicModelDesc;

/* A scene's camera (Melee sc/types.h SceneCameraDesc): the CObj desc and its NULL-terminated camera-anim list. The menu
 * and HUD camera builders load desc with lbcamera_LoadDescUpdateAspect, ScMenMcard's with HSD_CObjLoadDesc. */
typedef struct SceneCameraDesc {
    union HSD_CObjDesc* desc;
    struct HSD_CameraAnim** anims;
} SceneCameraDesc;

/* A scene's fog (Melee sc/types.h SceneFogDesc): the fog desc and its NULL-terminated anim list (FL_PrintSceneInfo's "Fog"
 * section). */
struct HSD_FogDesc;
struct SceneFogAnim;
typedef struct SceneFogDesc {
    struct HSD_FogDesc* desc;
    struct SceneFogAnim** anims;
} SceneFogDesc;

#endif
