#ifndef _GAME_FL_COBJ_INL_H_
#define _GAME_FL_COBJ_INL_H_

/* FL_CObj's members (game/fl_cobj.h), all inline: for the files that build or destroy one. */

#include "game/fl_cobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/sctypes.h"

inline s32 objRefDec(HSD_Obj* o)
{
    s32 ret;
    if ((ret = (o->ref_count == (u16)-1))) {
        return ret;
    }
    return o->ref_count-- == 0;
}
inline void objUnref(HSD_Obj* o)
{
    if (o != NULL && objRefDec(o)) {
        hsdDelete(o);
    }
}

inline FL_CObj::FL_CObj(SceneCameraDesc* d) : desc(d) { cobj = HSD_CObjLoadDesc(desc->desc); }
extern FL_CObj* FL_CObj_current;
inline FL_CObj::~FL_CObj()
{
    if (cobj != NULL)
        objUnref(&cobj->parent);
}
inline void FL_CObj::anim() { HSD_CObjAnim(cobj); }
inline bool FL_CObj::setCurrent()
{
    s32 r = HSD_CObjSetCurrent(cobj);
    FL_CObj_current = this;
    return r != 0;
}
inline void FL_CObj::endCurrent()
{
    HSD_CObjEndCurrent();
    FL_CObj_current = 0;
}

#endif
