#ifndef _GAME_A2D_WIDGETCOURSE_H_
#define _GAME_A2D_WIDGETCOURSE_H_

/* WidgetCourse : WidgetSheet: the map of the course with a position the stick moves along the route. */

#include "game/a2d_menufolder.h"
#include "game/a2d_widgetgraph.h"
#include "game/collbox.h"

struct WidgetCourse : WidgetSheet {
    struct Map : WidgetGraph {
        Map(f32* posX, f32* posZ, f32* zoom);
        ~Map() {}
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void Draw(WindowMgr* mgr) const;
        virtual f32 Eval(f32 x) const { return 0.0f; }

        f32* posX;                          /* 0x44 the owner's */
        f32* posZ;                          /* 0x48 */
        f32* zoom;                          /* 0x4C */
        ::Box box;                          /* 0x50 the route's bounds */
        SheetTex beam;                      /* 0x6C marks the position */
    };
    WidgetCourse() : map(&posX, &posZ, &zoom), posX(0.0f), posZ(0.0f), zoom(1.0f)
    {
        tex.set("carve");
        map.SetParent(this);
    }
    ~WidgetCourse() {}
    virtual void CalcSize() { setSize(map.outerW(), map.outerH() + 0x24); }
    virtual void Update(Window* window, s32 x, s32 y);
    virtual void Draw(WindowMgr* mgr) const;

    Map map;                                /* 0x30 */
    f32 posX, posZ;                         /* 0xA4 the marked position */
    f32 zoom;                               /* 0xAC divides the stick's motion and the map's range; the L and R triggers change it */
};

struct WidgetCourseFolder : WidgetFolder {
    WidgetCourseFolder(char* name);
    ~WidgetCourseFolder() {}

    WidgetCourse course;                    /* 0x118 the tag's content */
};

inline WidgetCourseFolder::WidgetCourseFolder(char* name) : WidgetFolder(name, 0)
{
    content = &course;
    tag.content = content;
}

#endif
