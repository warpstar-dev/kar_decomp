#ifndef _GAME_FL_COBJ_H_
#define _GAME_FL_COBJ_H_

/*
 * FL_CObj (RTTI: __vt__7FL_CObj 804BD26C, no bases; slot 0 the dtor __dt__7FL_CObjFv
 * FL_CObj::~FL_CObj, slots FL_CObj::anim / FL_CObj::setCurrent / FL_CObj::endCurrent): the FL wrapper of one camera object, like FL_JObj
 * for joints. Layout from the inline ctor __ct__10GameCameraFP15SceneCameraDesc expands first: vt, the desc reference x4
 * (the ctor argument), cobj = HSD_CObjLoadDesc(*desc); 0xC (GameCamera's Singleton<GameCamera> base at +0xC).
 * The dtor stores its vtable and drops one reference of cobj (HSD_Obj ref_count, release + destroy at 0).
 * GameCamera (a2d_base.h) starts with it: a non-public base (the GameCamera RTTI lists only Singleton<GameCamera>).
 */

#include "types.h"
#include "game/a2d_vec3.h"

struct HSD_CObj;
union HSD_CObjDesc;              /* cobj.h: a union of the perspective / frustum / ortho forms */
struct SceneCameraDesc;          /* sctypes.h: a scene camera, the CObj desc and its camera anims */


struct FL_CObj {
    FL_CObj(struct SceneCameraDesc* desc);
    inline virtual ~FL_CObj();
    inline virtual void anim();
    inline virtual bool setCurrent();
    inline virtual void endCurrent();
    struct SceneCameraDesc* desc;
    struct HSD_CObj* cobj;
};

/* pos on the screen, through the camera's projection and viewport */
extern "C" Vec FL_CObj_ProjectPos(const FL_CObj* cam, const Vec3& pos);

#endif
