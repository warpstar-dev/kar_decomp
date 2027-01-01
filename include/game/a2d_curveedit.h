#ifndef _GAME_A2D_CURVEEDIT_H_
#define _GAME_A2D_CURVEEDIT_H_

/* The curve editors WidgetHermitCurveEdit and WidgetConstantCurveEdit, each a plot with its title and the range numbers at the
 * plot's corners, and the folders that hold one. */

#include "game/a2d_constantcurve.h"
#include "game/a2d_hermitcurve.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_widgetgraph.h"

struct WidgetConstantCurveEdit : WidgetSheet {
    struct Graph : WidgetGraph {
        Graph(LinearCurveCP* key, s32 n, f32 xMin, f32 xMax, f32 yMin, f32 yMax);
        ~Graph() {}
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void Draw(WindowMgr* mgr) const;
        virtual f32 Eval(f32 t) const;

        mutable ConstantCurve keys;          /* 0x44 mutable: as above */
        WidgetNumber var_keyX, var_keyY;    /* 0x4C children of the plot that nothing places or sets: the counterparts of
                                             * WidgetHermitCurveEdit::keyX / keyY by their number and class */
        u32 sel;                            /* 0xDC the selected key */
    };
    WidgetConstantCurveEdit(char* title, LinearCurveCP* keys, s32 n, f32 xMin, f32 xMax, f32 yMin, f32 yMax);
    ~WidgetConstantCurveEdit() {}
    virtual void CalcSize();

    Graph graph;                            /* 0x030 */
    WidgetLabel title;                      /* 0x110 */
    WidgetNumber xMinNum, xMaxNum, yMinNum, yMaxNum;    /* 0x154 the plot range */
};

/* the edited keys: a HermitCurve with the selected key */
struct HermitCurveKeys : HermitCurve {
    u32 sel;
};

struct WidgetHermitCurveEdit : WidgetSheet {
    struct Graph : WidgetGraph {
        Graph(HermitCurveCP* key, s32 n, f32 xMin, f32 xMax, f32 yMin, f32 yMax);
        ~Graph() {}
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void Draw(WindowMgr* mgr) const;
        virtual f32 Eval(f32 t) const;

        mutable HermitCurveKeys keys;       /* 0x44 mutable: keeps the loads of Draw const in place */
    };
    WidgetHermitCurveEdit(char* title, HermitCurveCP* keys, s32 n, f32 xMin, f32 xMax, f32 yMin, f32 yMax);
    ~WidgetHermitCurveEdit() {}
    virtual void CalcSize();
    virtual void Update(Window* window, s32 x, s32 y);

    Graph graph;                            /* 0x030 */
    WidgetLabel title;                      /* 0x080 */
    WidgetNumber keyX, keyY;                /* 0x0C4 the selected key's x and the curve there */
    WidgetNumber xMinNum, xMaxNum, yMinNum, yMaxNum;    /* 0x154 the plot range */
};

struct WidgetHermitCurveEditFolder : WidgetFolder {
    WidgetHermitCurveEditFolder(char* name, char* title, HermitCurveCP* keys, s32 n, f32 xMin, f32 xMax, f32 yMin, f32 yMax);
    ~WidgetHermitCurveEditFolder() {}

    WidgetHermitCurveEdit edit;             /* 0x118 the tag's content */
};

struct WidgetConstantCurveEditFolder : WidgetFolder {
    WidgetConstantCurveEditFolder(char* name, char* title, LinearCurveCP* keys, s32 n, f32 xMin, f32 xMax, f32 yMin, f32 yMax);
    ~WidgetConstantCurveEditFolder() {}

    WidgetConstantCurveEdit edit;           /* 0x118 the tag's content */
};

inline WidgetHermitCurveEditFolder::WidgetHermitCurveEditFolder(char* name, char* title, HermitCurveCP* keys, s32 n, f32 xMin,
                                                                f32 xMax, f32 yMin, f32 yMax)
    : WidgetFolder(name, 0),
      edit(title, keys, n, xMin, xMax, yMin, yMax)
{
    content = &edit;
    tag.content = content;
}

inline WidgetConstantCurveEditFolder::WidgetConstantCurveEditFolder(char* name, char* title, LinearCurveCP* keys, s32 n, f32 xMin,
                                                                    f32 xMax, f32 yMin, f32 yMax)
    : WidgetFolder(name, 0),
      edit(title, keys, n, xMin, xMax, yMin, yMax)
{
    content = &edit;
    tag.content = content;
}

#endif
