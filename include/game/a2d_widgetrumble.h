#ifndef _GAME_A2D_WIDGETRUMBLE_H_
#define _GAME_A2D_WIDGETRUMBLE_H_

/* WidgetRumble : WidgetSheet: the rumble curve editor. It plays its curve on the first pad while it is open. */

#include "game/a2d_linearcurve.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_rumble.h"
#include "game/a2d_widgetgraph.h"

struct WidgetRumble : WidgetSheet {
    struct Envelope : WidgetGraph {
        Envelope(LinearCurve& curve, f32* length, f32* time);
        ~Envelope() {}
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void Draw(WindowMgr* mgr) const;
        virtual f32 Eval(f32 t) const { return curve.Eval(t); }
        virtual void Plot(const GXColor& color, s32 width) const;

        f32* length;                        /* 0x44 the owner's */
        f32* time;                          /* 0x48 the owner's */
        u8 editing;                         /* 0x4C the keys can be edited; not while the curve plays */
        u32 sel;                            /* 0x50 the selected key */
        LinearCurve curve;                  /* 0x54 (time, power) keys */
    };
    WidgetRumble(LinearCurveCP* keys, s32 n);
    ~WidgetRumble() {}
    virtual void OnClose() { rumble.reset(); }
    virtual void CalcSize();
    virtual void Update(Window* window, s32 x, s32 y);
    virtual void Draw(WindowMgr* mgr) const;

    LinearCurve curve;                      /* 0x30 */
    f32 length;                             /* 0x38 the last key's x plus a margin; buttons 2 / 3 change it */
    f32 time;                               /* 0x3C the play position */
    Envelope envelope;                      /* 0x40 */
    u8 playing;                             /* 0x9C button 0 starts and stops it */
    s32 xA0;                                /* no writer or reader found */
    WidgetNumber xMinNum, xMaxNum;          /* 0xA4 the plot's x range: 0 and `length` */
    RumbleMgr::Handle rumble;               /* 0x134 port 0 */
};

struct WidgetRumbleFolder : WidgetFolder {
    WidgetRumbleFolder(char* name, LinearCurveCP* keys, s32 n);
    ~WidgetRumbleFolder() {}

    WidgetRumble rumble;                    /* 0x118 the tag's content */
};

inline WidgetRumbleFolder::WidgetRumbleFolder(char* name, LinearCurveCP* keys, s32 n) : WidgetFolder(name, 0), rumble(keys, n)
{
    content = &rumble;
    tag.content = content;
}

#endif
