#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_colorfade.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/hsd_3915.h"

/* game/a2d_colorfade.h's ColorFadeObj: this is its ctor */

/* the 640 x 480 screen seen from the front: 60 degrees, 240 / tan 30 away */
HSD_WObjDesc var_colorFadeEyeDesc = { 0, { 320.0f, -240.0f, 415.6922f }, 0 };
HSD_WObjDesc var_colorFadeInterestDesc = { 0, { 320.0f, -240.0f, 0.0f }, 0 };

HSD_CameraDescPerspective var_colorFadeCObjDesc = {
    0, 0, PROJ_PERSPECTIVE, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &var_colorFadeEyeDesc, &var_colorFadeInterestDesc, 0.0f, 0,
    0.1f, 30000.0f, 60.0f, 1.3333333f,
};

ColorFadeObj::ColorFadeObj()
{
    var_currentColorFade = this;
    cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&var_colorFadeCObjDesc);
    active = 0;
    script = 0;
    orthoCObj = FL_CObjCreateOrtho(0x280, 0x1e0);
    memset(&image, 0x18, 0);
    FL_ImageAlloc(&image, 0x80, 0x80, GX_TF_RGB5A3);
}

/* game/a2d_colorfade.h's ColorFadeObj, with the fade script this stepper runs */

/* the fade script's per-frame step */
void ColorFadeObj::RunScript() {
    ColorFadeCmd* e;
    GXColor tmp;

    if (script == 0) {
        return;
    }
    if (wait != 0) {
        wait = wait - 1;
        return;
    }
    e = &script[pos];
    switch (e->op) {
    case 0:
        pos += 1;
        return;
    case 1:
        wait = e->color[0];
        pos += 1;
        return;
    case 2:
        tmp.r = e->color[0];
        tmp.g = e->color[1];
        tmp.b = e->color[2];
        tmp.a = e->color[3];
        Start(color, tmp, e->frames, 1);
        pos += 1;
        return;
    case 3:
        tmp.r = e->color[0];
        tmp.g = e->color[1];
        tmp.b = e->color[2];
        tmp.a = e->color[3];
        color.r = tmp.r;
        color.g = tmp.g;
        color.b = tmp.b;
        color.a = tmp.a;
        from.r = color.r;
        from.g = color.g;
        from.b = color.b;
        from.a = color.a;
        pos += 1;
        return;
    case 4:
        script = 0;
        if (keepActive == 0) {
            active = 0;
        }
        break;
    }
}

/* game/a2d_colorfade.h's ColorFadeObj: ColorFadeObj::Start starts a fade, ColorFadeObj::Update steps it, ColorFadeObj::Draw draws it */

extern "C" {
f32 slideblur_stripped_pool_seed(s32 x, u32 y) {
    f32 v = 0.0f;
    if (x) v = 1.0f;
    v += (f32) x;
    return v + (f32) y;
}

void ColorFadeObj::Update() {
    f32 t;
    f32 fr, fg, fb, fa;
    s8 a;
    u8 ag;
    u8 bg;
    u8 ab;
    u8 bb;
    u8 aa;
    u8 ba;
    s8 r;
    u8 br;
    s8 g;
    s8 b;
    u8 ar;
    RunScript();
    if (active != 0) {
        t = this->t;
        if (t >= 1.0f) {
            this->t = 1.0f;
        } else if (t < 0.0f) {
            this->t = 0.0f;
        }
        bb = to.b;
        t = this->t;
        ab = from.b;
        ba = to.a;
        aa = from.a;
        ar = from.r;
        br = to.r;
        ag = from.g;
        bg = to.g;
        fr = (t * ((f32) br - (f32) ar)) + (f32) ar;
        fg = (t * ((f32) bg - (f32) ag)) + (f32) ag;
        fb = (t * ((f32) bb - (f32) ab)) + (f32) ab;
        fa = (t * ((f32) ba - (f32) aa)) + (f32) aa;
        color.r = (u8) fr;
        color.g = (u8) fg;
        color.b = (u8) fb;
        color.a = (u8) fa;
        this->t = this->t + step;
    }
}

/* a filled box in the 640 x 480 screen space; nothing at alpha 0 */
static inline void drawFill(f32 x, f32 y, f32 w, f32 h, GXColor color)
{
    f32 r[4] = { 0.0f, 640.0f, 0.0f, 480.0f };
    f32 sx;
    f32 sy;
    s32 y0;
    s32 x0;

    if (color.a == 0) {
        return;
    }
    sx = (r[1] - r[0]) / 640.0f;
    sy = (r[3] - r[2]) / 480.0f;
    x0 = x * sx + r[0];
    y0 = y * sy + r[2];
    DrawSetup(1.0f, 1.0f, 1);
    GXSetZMode(0, 7, 0);
    GXBegin(0x80, 0, 4);
    GXPosition2f32(x0, -y0);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition2f32(x0 + (s32)(w * sx), -y0);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition2f32(x0 + (s32)(w * sx), -(y0 + (s32)(h * sy)));
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition2f32(x0, -(y0 + (s32)(h * sy)));
    GXColor4u8(color.r, color.g, color.b, color.a);
}

void ColorFadeObj::Draw() {
    if (active != 0 && HSD_CObjSetCurrent(cobj)) {
        drawFill(0.0f, 0.0f, 640.0f, 480.0f, color);
        if (t >= 1.0f && hold == 0) {
            active = 0;
        }
        HSD_CObjEndCurrent();
    }
}

void ColorFadeObj::Start(GXColor from, GXColor to, u32 frames, u8 hold) {
    this->from.r = from.r; this->from.g = from.g; this->from.b = from.b; this->from.a = from.a;
    this->to.r = to.r; this->to.g = to.g; this->to.b = to.b; this->to.a = to.a;
    step = 1.0f / frames;
    t = 0.0f; active = 1; this->hold = hold;
}

void ColorFadeObj::StartScript(ColorFadeCmd* script, u8 keepActive)
{
    active = 0;
    wait = 0;
    pos = 0;
    this->script = script;
    this->keepActive = keepActive;
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = 0;
}

typedef struct Pair {
    s32 key;
    ColorFadeCmd* value;
} Pair;

ColorFadeCmd var_colorFadeScript1[] = {
    { 3, { 0x00, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0xFF, 0xFF, 0xFF, 0x50 }, 1 },
    { 1, { 0x01, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0x00, 0x00, 0x00, 0x00 }, 1 },
    { 1, { 0x01, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0xFF, 0xFF, 0xFF, 0x50 }, 1 },
    { 1, { 0x01, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0x00, 0x00, 0x00, 0x00 }, 1 },
    { 1, { 0x01, 0x00, 0x00, 0x00 }, 0 },
    { 4, { 0x00, 0x00, 0x00, 0x00 }, 0 },
};
ColorFadeCmd var_colorFadeScript2[] = {
    { 3, { 0x00, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0xFF, 0xFF, 0xFF, 0x64 }, 4 },
    { 1, { 0x04, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0x00, 0x00, 0x00, 0x00 }, 2 },
    { 1, { 0x02, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0xFF, 0xFF, 0xFF, 0x64 }, 4 },
    { 1, { 0x04, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0x00, 0x00, 0x00, 0x00 }, 2 },
    { 1, { 0x02, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0xFF, 0xFF, 0xFF, 0x32 }, 2 },
    { 1, { 0x02, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0x00, 0x00, 0x00, 0x00 }, 2 },
    { 1, { 0x02, 0x00, 0x00, 0x00 }, 0 },
    { 4, { 0x00, 0x00, 0x00, 0x00 }, 0 },
};
ColorFadeCmd var_colorFadeScript5[] = {
    { 3, { 0x00, 0x00, 0x00, 0x00 }, 0 },
    { 2, { 0x00, 0x00, 0x00, 0xFF }, 60 },
    { 1, { 0x3C, 0x00, 0x00, 0x00 }, 0 },
};
ColorFadeCmd var_colorFadeScript4[] = {
    { 3, { 0x00, 0x00, 0x00, 0xFF }, 0 },
    { 2, { 0x00, 0x00, 0x00, 0x00 }, 60 },
    { 1, { 0x3C, 0x00, 0x00, 0x00 }, 0 },
};
ColorFadeCmd var_colorFadeScript7[] = {
    { 3, { 0xFF, 0xFF, 0xFF, 0x00 }, 0 },
    { 2, { 0xFF, 0xFF, 0xFF, 0xFF }, 60 },
    { 1, { 0x3C, 0x00, 0x00, 0x00 }, 0 },
};
ColorFadeCmd var_colorFadeScript6[] = {
    { 3, { 0xFF, 0xFF, 0xFF, 0xFF }, 0 },
    { 2, { 0xFF, 0xFF, 0xFF, 0x00 }, 60 },
    { 1, { 0x3C, 0x00, 0x00, 0x00 }, 0 },
};

/* [i]: a key and its script */
Pair var_colorFadeScriptTable[7] = {
    { 1, var_colorFadeScript1 },
    { 2, var_colorFadeScript2 },
    { 3, var_colorFadeScript1 },
    { 4, var_colorFadeScript4 },
    { 5, var_colorFadeScript5 },
    { 6, var_colorFadeScript6 },
    { 7, var_colorFadeScript7 },
};

s32 ColorFade_StartScriptByKey(s32 *out, s32 key, s8 flag)
{
  ColorFadeCmd *value;
  ColorFadeObj *new_var;
  int i;
  for (i = 0; i < 7; i++)
  {
    if (key == var_colorFadeScriptTable[i].key)
    {
      value = var_colorFadeScriptTable[i].value;
      goto done;
    }
  }

  value = 0;
  done:
  if ((value != NULL) && ((new_var = var_currentColorFade) != 0))
  {
    new_var->StartScript(value, flag);
    *out = key;
    return 1;
  }

  return 0;
}
}
