#ifndef _GAME_A2D_SHEET_H_
#define _GAME_A2D_SHEET_H_

/* Sheet: what a widget or a window is drawn on; SheetTex is game/a2d_sheettex.h's. */

#include "types.h"

/* its border widths outside the widget's rectangle, and the drawing itself: Draw(x0, y0, x1, y1) puts the frame's corners
 * outside the rectangle by the border widths, y down (the a2d ortho) */
class Sheet {
public:
    virtual ~Sheet() {}
    virtual s32 GetTop() const = 0;
    virtual s32 GetBottom() const = 0;
    virtual s32 GetLeft() const = 0;
    virtual s32 GetRight() const = 0;
    virtual void Draw(s32 x0, s32 y0, s32 x1, s32 y1) const = 0;
};

#endif
