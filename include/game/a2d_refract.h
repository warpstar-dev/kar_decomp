#ifndef _GAME_A2D_REFRACT_H_
#define _GAME_A2D_REFRACT_H_

struct RefractDisplay;

/*
 * The refraction display (RTTI names; kar_wj splits: a2d_refract.cpp starts at RefractDisplay's ctor RefractDisplay::RefractDisplay).
 *
 * RefractDisplay : Singleton<RefractDisplay> (RTTI 804BE028; ctor RefractDisplay::RefractDisplay, dtor __dt__14RefractDisplayFv
 *   RefractDisplay::~RefractDisplay): tobj_ the HSD texture object list (HSD_TObjRemoveAll'd by the dtor), screen /
 *   refract the two images the ctor builds (the dtor FL_ImageFree's both). 0x38 (KirbyDisplayMgr embeds it at +4, the
 *   struct ends at 0x3C: KirbyMgr's display_mgr spans 0x3FE4..0x4020).
 * KirbyDisplayMgr : Singleton<KirbyDisplayMgr> (RTTI 804BE050; ctor KirbyDisplayMgr::KirbyDisplayMgr, dtor __dt__15KirbyDisplayMgrFv
 *   KirbyDisplayMgr::~KirbyDisplayMgr): owns the RefractDisplay.
 */
#include "types.h"
#include "game/singleton.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/tobj.h"

extern "C" {
void FL_ImageFree(HSD_ImageDesc* desc);
}

struct RefractDisplay : Singleton<RefractDisplay> {
    HSD_TObj* tobj_;         /* 0x04 */
    HSD_ImageDesc screen;   /* 0x08 the screen copy (FL_ImageAlloc RGB565 in the ctor; RefractDisplay::CaptureScreen copies the EFB into it) */
    HSD_ImageDesc refract;  /* 0x20 the 32x32 IA8 refraction map the ctor computes */
    RefractDisplay();       /* RefractDisplay::RefractDisplay */
    ~RefractDisplay()
    {
        HSD_TObjRemoveAll(tobj_);
        tobj_ = 0;
        FL_ImageFree(&refract);
        FL_ImageFree(&screen);
    }
    void CaptureScreen(HSD_CObj* cobj);
};                          /* 0x38 */

struct KirbyDisplayMgr : Singleton<KirbyDisplayMgr> {
    RefractDisplay refract; /* 0x04 */
    KirbyDisplayMgr();      /* KirbyDisplayMgr::KirbyDisplayMgr */
    ~KirbyDisplayMgr() {}
    void CaptureScreen(); /* the screen copy for the KirbyDisplays in a refract mode (2 / 3) */
};                          /* 0x3C */

extern "C" {
/* functions defined in the a2d files of this header's classes */
void RefractMObj_Setup(struct HSD_MObj* mobj, u32 rendermode, GXColor amb, GXColor dif);
/* __dt__18SharedCollDObjDescFv is SharedCollDObjDesc::~SharedCollDObjDesc: game/colldobjdesc.h */
/* __as__18SharedCollDObjDescFRC18SharedCollDObjDesc is SharedCollDObjDesc::operator=: game/colldobjdesc.h */

}

#endif
