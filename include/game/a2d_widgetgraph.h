#ifndef _GAME_A2D_WIDGETGRAPH_H_
#define _GAME_A2D_WIDGETGRAPH_H_

/* WidgetGraph : WidgetSheet: the plot under the curve editors, the rumble envelope and the course map. */

#include "dolphin/gxcolor.h"
#include "game/a2d_color.h"
#include "game/a2d_window.h"

inline void WinFontHandle::set(f32 sc)
{
    scale = sc;
    color = RGBA(0, 0, 0, 0xff);
}

struct WidgetGraph : WidgetSheet {
    WidgetGraph();                          /* the range -1 .. 1 in both directions, the sheet "graph" */
    ~WidgetGraph() {}
    virtual void Draw(WindowMgr* mgr) const;
    virtual f32 Eval(f32 x) const = 0;      /* the plotted curve */
    virtual void SetupGX() const;           /* the TEV and blend state for the lines */
    virtual void DrawXGrid(const GXColor& color, s32 n) const;  /* the vertical lines, n per tick */
    virtual void DrawYGrid(const GXColor& color, s32 n) const;  /* the horizontal ones */
    virtual void Plot(const GXColor& color, s32 width) const;
    u16 getW() const { return w; }
    u16 getH() const { return h; }
    /* a point of the plot on the screen, y upwards in the plot */
    f32 screenX(f32 x) const
    {
        f32 d = x - xMin;
        return (d * w) / (xMax - xMin);
    }
    f32 screenY(f32 y) const
    {
        f32 d = y - yMin;
        return h - (d * h) / (yMax - yMin);
    }

    s32 x30;                                /* no writer or reader found, in the subclasses either */
    f32 xMin, xMax, yMin, yMax;             /* 0x34 the plot range */
};

#endif
