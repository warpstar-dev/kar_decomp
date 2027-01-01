#include "types.h"
#include "dolphin/gx.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "msl/string.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "game/mnmenu.h"
#include "game/lbhvqm.h"
#include "game/lbmemcard.h"

static struct LbMovie* mnTopMenuMovie;
static struct HSD_TObj* mnTopMenuMovieTObj;
static struct HSD_ImageDesc* mnTopMenuMovieImage;
static s32 mnTopMenuMovieRectIdx;

typedef struct Rect {
    f32 x0;
    f32 y0;
    f32 pad8;
    f32 x1;
    f32 y1;
    f32 pad14;
} Rect;

/* [mnTopMenuMovieRectIdx]: where the 640 x 480 picture goes in the 256 x 192 texture: over three of them side by side, over two
 * (the right one first), over one */
Rect mnTopMenuMovieRects[3] = {
    { 0.0f, 0.0f, 0.0f, 768.0f, 192.0f, 0.0f },
    { -256.0f, 0.0f, 0.0f, 512.0f, 192.0f, 0.0f },
    { -512.0f, 0.0f, 0.0f, 256.0f, 192.0f, 0.0f },
};

void MainMenu_ClearMovie(void)
{
    mnTopMenuMovie = NULL;
}

HSD_TObjDesc mnTopMenuMovieTObjDesc = {
    NULL, NULL, 0xFF, 4, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0, 1, 1, 0x450010, 1.0f, 1, NULL, NULL, NULL, NULL,
};

HSD_TObj* MainMenu_OpenMovie(u8 buf_count) {
    u32 size;
    mnTopMenuMovieRectIdx = 0;
    mnTopMenuMovieImage = HSD_ImageDescAlloc();
    mnTopMenuMovieImage->width = 0x100;
    mnTopMenuMovieImage->height = 0xC0;
    mnTopMenuMovieImage->format = 6;
    size = GXGetTexBufferSize(mnTopMenuMovieImage->width, mnTopMenuMovieImage->height,
                                 mnTopMenuMovieImage->format, 0, 0);
    mnTopMenuMovieImage->image_ptr = HSD_Alloc((size + 0x1F) & ~0x1F);
    memset(mnTopMenuMovieImage->image_ptr, 0, size);
    DCFlushRange(mnTopMenuMovieImage->image_ptr, size);
    mnTopMenuMovieTObj = HSD_TObjLoadDesc(&mnTopMenuMovieTObjDesc);
    mnTopMenuMovieTObj->imagedesc = mnTopMenuMovieImage;
    lbhvqm_InitMovieSystem();
    mnTopMenuMovie = lbhvqm_OpenMovie("MvTopMenu.h4m", 0, 1, buf_count, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (mnTopMenuMovie == NULL) {
        return NULL;
    }
    lbhvqm_StartMovie(mnTopMenuMovie);
    return mnTopMenuMovieTObj;
}

static inline void HSD_ObjUnref(HSD_Obj* o)
{
    if (o != NULL) {
        if (ref_DEC(o)) {
            if (o != NULL) {
                o->parent.class_info->release((HSD_Class*) o);
                o->parent.class_info->destroy((HSD_Class*) o);
            }
        }
    }
}

HSD_WObjDesc var_mnTopMenuMovieEyeDesc = { NULL, { 0.0f, 0.0f, 1.0f }, NULL };
HSD_WObjDesc var_mnTopMenuMovieInterestDesc = { NULL, { 0.0f, 0.0f, 0.0f }, NULL };
HSD_CameraDescFrustum mnTopMenuMovieCObjDesc = {
    NULL, 0, PROJ_ORTHO, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &var_mnTopMenuMovieEyeDesc, &var_mnTopMenuMovieInterestDesc, 0.0f, NULL,
    0.0f, 32768.0f, 0.0f, 480.0f, 0.0f, 640.0f,
};

void MainMenu_RenderMovieToTexture(void) {
    u8* a;
    s32 b;
    s32 c;
    HSD_CObj* cobj;
    if (mnTopMenuMovie != NULL) {
        lbhvqm_CheckDiskError();
        lbhvqm_GetPicture(mnTopMenuMovie, &a, &b, &c);
        if (a != NULL) {
            cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&mnTopMenuMovieCObjDesc);
            HSD_CObjSetOrtho(cobj, 0.0f, 192.0f,
                                0.0f, 256.0f);
            HSD_CObjSetViewportfx4(cobj, 0.0f, 256.0f,
                                      0.0f, 192.0f);
            HSD_CObjSetScissorx4(cobj, 0, 0x100, 0, 0xC0);
            HSD_StartRender(3);
            if (HSD_CObjSetCurrent(cobj) != 0) {
                lbhvqm_DrawPicture(a, b, c, 0x46, 0, mnTopMenuMovieRects[mnTopMenuMovieRectIdx].x0,
                            mnTopMenuMovieRects[mnTopMenuMovieRectIdx].y0,
                            mnTopMenuMovieRects[mnTopMenuMovieRectIdx].x1,
                            mnTopMenuMovieRects[mnTopMenuMovieRectIdx].y1);
                HSD_CObjEndCurrent();
            }
            HSD_EndRender();
            HSD_ImageDescCopyFromEFB(mnTopMenuMovieImage, 0, 0, 1, 1);
            DCFlushRange(mnTopMenuMovieImage->image_ptr,
                         GXGetTexBufferSize(mnTopMenuMovieImage->width, mnTopMenuMovieImage->height,
                                               mnTopMenuMovieImage->format, 0, 0));
            HSD_ObjUnref(&cobj->parent);
        }
    }
}

void MainMenu_CloseMovie(void) {
    if (mnTopMenuMovie != NULL) {
        lbhvqm_ExitMovie(mnTopMenuMovie);
        while (lbhvqm_IsMovieRunning(mnTopMenuMovie) != 0) {
            VIWaitForRetrace();
        }
        lbhvqm_CloseMovie(mnTopMenuMovie);
        mnTopMenuMovie = NULL;
        lbhvqm_ExitMovieSystem();
        mnTopMenuMovieTObj = NULL;
        mnTopMenuMovieImage = NULL;
    }
}

s32 fn_MainMenu_SetMovieRect(s8 idx) {
    s32 changed = 0;
    if (mnTopMenuMovieTObj == NULL) {
        return 0;
    }
    idx = (s8)idx;
    if (mnTopMenuMovieRectIdx != idx) {
        changed = 1;
    }
    mnTopMenuMovieRectIdx = idx;
    if (idx > 2) {
        mnTopMenuMovieTObj->flags &= 0xFF00FFFF;
        mnTopMenuMovieTObj->flags |= 0x560000;
    } else {
        mnTopMenuMovieTObj->flags &= 0xFF00FFFF;
        mnTopMenuMovieTObj->flags |= 0x450000;
    }
    return changed;
}

void MainMenu_PauseMovie(void) {
    if (mnTopMenuMovie != NULL) {
        lbhvqm_PausePlayer(mnTopMenuMovie);
    }
}

void MainMenu_ResumeMovie(void) {
    if (mnTopMenuMovie != NULL) {
        lbhvqm_ResumePlayer(mnTopMenuMovie);
    }
}
