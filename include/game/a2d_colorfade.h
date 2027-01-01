#ifndef _GAME_A2D_COLORFADE_H_
#define _GAME_A2D_COLORFADE_H_

/*
 * The full-screen colour fade the game object keeps at +0x68C (a2d_gameobj.h colorFade).
 * Producer: its ctor ColorFadeObj::ColorFadeObj (which also makes it the current fade var_currentColorFade; the game
 * object's dtor ~GameModeOperate_Component clears that and frees orthoCObj / image). Consumers: ColorFadeObj::Start starts a fade, ColorFadeObj::Update
 * steps it (after ColorFadeObj::RunScript has run one step of its script), ColorFadeObj::Draw draws it; ColorFadeObj::StartScript / ColorFade_StartScriptByKey start
 * a fade script on it. Field names from those uses.
 */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"


/* one command of a fade script (a2d_colorfade.cpp has the scripts, ColorFadeObj::RunScript runs them) */
typedef struct ColorFadeCmd {
    u8 op;                  /* 0 nop, 1 wait color[0] frames, 2 fade from the current colour to color in frames, 3 set the
                             * colour, 4 end */
    u8 color[4];
    u8 frames;
} ColorFadeCmd;

typedef struct ColorFadeObj {
    struct HSD_CObj* cobj;  /* 0x00 the camera the fill is drawn through (ctor: HSD_CObjLoadDesc) */
    GXColor from;           /* 0x04 */
    GXColor to;             /* 0x08 */
    GXColor color;          /* 0x0C the current colour, from + t * (to - from); drawn as one word */
    f32 step;               /* 0x10 1 / the fade's frame count */
    f32 t;                  /* 0x14 0..1, advanced by step each frame */
    u8 active;              /* 0x18 */
    u8 hold;                /* 0x19 keep drawing once t reaches 1 */
    u8 pad1A[2];
    void* orthoCObj;        /* 0x1C FL_CObjCreateOrtho(0x280, 0x1E0) (ctor): the 640 x 480 orthographic CObj */
    HSD_ImageDesc image;    /* 0x20 FL_ImageAlloc(.., 0x80, 0x80, 5) (ctor) */
    ColorFadeCmd* script;   /* 0x38 the running fade script, 0 = none */
    u16 pos;                /* 0x3C index of the next command */
    u8 wait;                /* 0x3E frames left before the next command */
    u8 keepActive;                      /* 0x3F: nonzero: the end command leaves the fade active */
    ~ColorFadeObj();
    ColorFadeObj();
    void Update();
    void RunScript();       /* one step of the fade script */
    void Draw();
    /* fades from one colour to the other in the given number of frames; hold: keep drawing the last colour */
    void Start(GXColor from, GXColor to, u32 frames, u8 hold);
    void StartScript(ColorFadeCmd* script, u8 keepActive); /* starts a script; keepActive: its end command leaves the fade active */

} ColorFadeObj;             /* 0x40 */

extern "C" {


/* the current fade (set by ColorFadeObj::ColorFadeObj) */
extern ColorFadeObj* var_currentColorFade;

}


#endif
