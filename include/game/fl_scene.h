#ifndef _GAME_FL_SCENE_H_
#define _GAME_FL_SCENE_H_

/*
 * T_803919FC (placeholder name: its operator new, FL_LoadSceneData): the scene_data of a scene image, built in place.
 * 0x14 bytes, the first four words game/mnglobal.h's SceneDesc. A loader is one `new (image) T_803919FC`: the operator
 * relocates the image (a DVDData archive's entry, FL_ArchiveFindData / FL_ArchiveGetData) and returns its "scene_data",
 * the ctor prints it when SkipAddress_56 is set. The two class levels, each with a dtor, are proven by the register copies
 * of __ct__Q213CourseFactory7MementoFP8RaceInfo (a flat class or one without dtors loses them); the dtors are never called. C++ only.
 */

#include "types.h"
#include "game/mnglobal.h"
#include "game/fl_texture.h"

struct T_803919FC_Base {
    SceneDesc desc;
    ~T_803919FC_Base();
};
struct T_803919FC : T_803919FC_Base {
    u32 x10;
    T_803919FC() { if (SkipAddress_56) { FL_PrintSceneInfo(&desc); } }
    ~T_803919FC();
    static void* operator new(unsigned long size, void* image) { return FL_LoadSceneData(size, image); }
};  /* 0x14 */

extern "C" {
/* the scene's model i */
inline DynamicModelDesc* FL_GetSceneModel(SceneDesc* p, s32 i)
{
    if (p->models == NULL || p->models[i] == NULL) {
        return 0;
    }
    return p->models[i];
}
/* the scene_data of the .tm image `a`, relocated in place */
inline SceneDesc* FL_LoadScene(void* a) {
    T_803919FC* scene = new (a) T_803919FC;
    SceneDesc* desc = &scene->desc;
    return desc;
}
}

#endif
