#ifndef _GAME_A2D_WINDOW_H_
#define _GAME_A2D_WINDOW_H_

/*
 * The widget tree and the windows of the a2d debug menus (class names and bases from the RTTI):
 *   WindowMgr : Singleton<WindowMgr>, StdWindowMgr : WindowMgr       updates and draws the open windows
 *   Window : ObjCollect<Window>, WinStdBase, WinTag, WinListBox      a frame around a content widget
 *   Window::Handle : ObjCollect<Window::Handle>                      is told when its window closes
 *   Widget : FL_Tree<Widget>, WidgetSheet, WidgetLabel, WidgetNumber
 *   MenuItem                                                         the second base of the rows a menu can select
 *   WidgetScale, WidgetScaleSet, WidgetButton, WidgetButtonSet ..    the rows
 *   WidgetScroll, WidgetMenuBox, WidgetMenuItemBox                   what holds the rows
 * The folders, the spin box and the ctors only they expand are in game/a2d_menufolder.h.
 *
 * C++ only.
 */

#include "types.h"
#include "game/kar_cpp.h"
#include "game/objcollect.h"
#include "msl/ansi_files.h"
#include "msl/bitset_t.h"
#include "msl/stdio.h"
#include "msl/stdlib.h"
#include "msl/vector_t.h"
#include "game/a2d_sheet.h"
#include "game/a2d_font.h"
#include "game/fl_jobj.h" /* FL_Lerp */

struct Widget;
class Window;

/* Updates and draws every open window. It is also what the widgets draw through: the origin is the widget's position on the
 * screen, the clip rectangle what is visible of it. */
class WindowMgr : public Singleton<WindowMgr> {
public:
    WindowMgr()
    {
        x = 0;
        y = 0;
        x0 = 0;
        y0 = 0;
        x1 = 640;
        y1 = 480;
    }
    ~WindowMgr() {}
    virtual void Update();                  /* the windows' updates */
    virtual void Draw();                    /* lays out and draws every window */
    virtual void SetOrigin(s32 x, s32 y) = 0;
    virtual void SetClip(s32 x0, s32 y0, s32 x1, s32 y1) = 0;
    void setClip(s32 l, s32 t, s32 r, s32 b)
    {
        x0 = l;
        y0 = t;
        x1 = r;
        y1 = b;
        SetClip(l, t, r, b);
    }

    s32 x, y;                               /* 0x04 the origin */
    s32 x0, y0, x1, y1;                     /* 0x0C the clip rectangle */
};

/* every widget under `node` and `node` itself get OnOpen, children first */
extern "C" void Window_NotifyOpen(Window* owner, Widget* node);
/* every Window::Handle of `owner` gets OnWindowClose, then the same for each child widget of `node`, depth first, then the
 * widget gets OnClose */
extern "C" void Window_NotifyClose(Window* owner, Widget* node);
/* Update of `node` and of every widget under it; a widget one of whose children changed its size is laid out again */
extern "C" void WindowMgr_UpdateWidget(WindowMgr* mgr, Widget* node, Window* window, s32 x, s32 y);
/* the sheet, Draw, the children and DrawOverlay of a widget at x, y, clipped to l, t, r, b */
extern "C" void WindowMgr_DrawWidget(WindowMgr* mgr, Widget* w, s32 x, s32 y, s32 l, s32 t, s32 r, s32 b);

/* private and empty: gives every ctor the copy of `this` the game has, as SingletonBase does. The name is ours. */
class TreeBase {
public:
    TreeBase() {}
};

/* an intrusive tree; the dtor detaches the node */
template <class T>
class FL_Tree : private TreeBase {
public:
    void init()
    {
        parent = 0;
        head = 0;
        tail = 0;
        prev = 0;
        next = 0;
    }
    FL_Tree() { init(); }
    virtual ~FL_Tree() { Detach(); }
    virtual BOOL HasParent() const { return parent != 0; }
    virtual void SetParent(FL_Tree<T>* p);  /* becomes the last child of p */
    virtual T* Detach();                    /* the previous sibling, or the old parent */
    virtual T* GetNextInTree() const;       /* pre-order */
    virtual T* GetPrev() const { return dynamic_cast<T*>(prev); }
    virtual T* GetNext() const { return dynamic_cast<T*>(next); }
    virtual T* GetParent() const { return dynamic_cast<T*>(parent); }
    virtual T* GetFirstChild() const { return dynamic_cast<T*>(head); }
    virtual T* GetLastChild() const { return dynamic_cast<T*>(tail); }

    FL_Tree<T>* parent;                     /* 0x04 */
    FL_Tree<T>* head;                       /* 0x08 first child */
    FL_Tree<T>* tail;                       /* 0x0C last child */
    FL_Tree<T>* prev;                       /* 0x10 siblings */
    FL_Tree<T>* next;                       /* 0x14 */
};

template <class T>
void FL_Tree<T>::SetParent(FL_Tree<T>* p)
{
    parent = p;
    prev = p->tail;
    if (prev)
        prev->next = this;
    p->tail = this;
    if (p->head == 0)
        p->head = this;
}

template <class T>
T* FL_Tree<T>::Detach()
{
    T* r = 0;
    if (parent) {
        if (prev)
            prev->next = next;
        else
            parent->head = next;
        if (next)
            next->prev = prev;
        else
            parent->tail = prev;
        r = dynamic_cast<T*>(prev ? prev : parent);
        parent = prev = next = 0;
    }
    return r;
}

template <class T>
T* FL_Tree<T>::GetNextInTree() const
{
    if (head)
        return GetFirstChild();
    if (next)
        return GetNext();
    FL_Tree<T>* p;
    for (p = parent; p != 0 && p->next == 0; p = p->parent) {
    }
    return dynamic_cast<T*>(p ? p->next : p);
}

struct Widget : FL_Tree<Widget> {
    void init()
    {
        x = 0;
        y = 0;
        w = 0;
        h = 0;
        dirty = 0;
        sheet = 0;
    }
    Widget() { init(); }
    virtual ~Widget() {}
    virtual void OnOpen() { CalcSize(); }
    virtual void OnClose() {}
    virtual void CalcSize() {}                              /* sets w and h from the content */
    virtual void Update(Window* window, s32 x, s32 y) {}    /* x, y: the widget's place on the screen */
    virtual void Draw(WindowMgr* mgr) const {}              /* called before the children are drawn */
    virtual void DrawOverlay(WindowMgr* mgr) {}             /* called after them */
    s32 top() const { return sheet ? sheet->GetTop() : 0; }
    s32 bottom() const { return sheet ? sheet->GetBottom() : 0; }
    s32 left() const { return sheet ? sheet->GetLeft() : 0; }
    s32 right() const { return sheet ? sheet->GetRight() : 0; }
    u32 outerW() const { return w + left() + right(); }
    u32 outerH() const { return h + top() + bottom(); }
    void setSize(u32 sw, u32 sh)
    {
        w = sw;
        dirty = 1;
        h = sh;
        dirty = 1;
    }
    void setSheet(Sheet* s) { sheet = s; }
    void setOuterW(u32 ow) { w = ow - left() - right(); }
    void fitW(u32 ow)
    {
        w = ow - left() - right();
        bottom();
        top();
    }
    void fitOuter(u32 ow, u32 oh)
    {
        w = ow - left() - right();
        h = oh - top() - bottom();
    }
    void setPos(s32 px, s32 py)
    {
        x = px;
        y = py;
    }
    /* a parent takes its children in a chain; the item box, the menu box and the folder have their own */
    Widget& operator<<(Widget& c)
    {
        c.SetParent(this);
        return *this;
    }

    s16 x, y;                               /* 0x18 position in the parent */
    u16 w, h;                               /* 0x1C inner size; the sheet's borders are outside it */
    u8 dirty;                               /* 0x20 set with every size change */
    Sheet* sheet;                           /* 0x24 */
};

/* a window links itself into the list of open windows while it is open; the last one is on top */
class Window : public ObjCollect<Window> {
public:
    Window(Widget* c) : content(c), sheet(0) { unlink(); }
    ~Window() {}
    virtual void Open()
    {
        Window_NotifyOpen(this, content);
        link();
    }
    Window* GetNext() const { return nextT(); }
    virtual void Close()
    {
        Window_NotifyClose(this, content);
        unlink();
    }
    virtual bool Update() { return true; }  /* the content is updated only while it returns true */
    virtual bool Draw() const               /* the same for the drawing */
    {
        sheet->Draw(0, 0, content->outerW(), content->outerH());
        return true;
    }
    class Handle;
    s32 left() const { return sheet ? sheet->GetLeft() : 0; }
    s32 top() const { return sheet ? sheet->GetTop() : 0; }
    s32 right() const { return sheet ? sheet->GetRight() : 0; }
    s32 bottom() const { return sheet ? sheet->GetBottom() : 0; }

    Widget* content;                        /* 0x0C */
    Sheet* sheet;                           /* 0x10 */
};

class Window::Handle : private ObjCollect<Window::Handle> {     /* private: the RTTI lists no base */
public:
    Handle(Window* w) : window(w) {}
    ~Handle() {}
    virtual void OnWindowClose(Window* window) {}
    using ObjCollect<Window::Handle>::nextT;

    Window* window;                         /* 0x0C */
};

/* the first open window */
inline Window* FirstWindow() { return dynamic_cast<Window*>(ObjCollect<Window>::head); }

/* behind it: the records of its cast stand in front of the SheetTexMgr's in every file */
#include "game/a2d_sheettex.h"

struct WidgetSheet : Widget {
    WidgetSheet() { setSheet(&tex); }
    ~WidgetSheet() {}

    SheetTex tex;                           /* 0x28 */
};

struct MenuItem {
    void setSelected(u8 v) { selected = v; }
    MenuItem() { setSelected(0); }
    virtual ~MenuItem() {}
    virtual void Activate(Window* win, s32 x, s32 y) {}     /* button A on the selected item */

    u8 selected;                            /* 0x04 1 while the item is its container's selection */
};

struct WidgetLabel : WidgetSheet {
    void setText(char* s) { text = s; }
    WidgetLabel(char* s)
    {
        setText(s);
        CalcSize();
    }
    ~WidgetLabel() {}
    virtual void CalcSize();
    virtual void Draw(WindowMgr* mgr) const;

    mutable WinFontHandle font;             /* 0x30 mutable: keeps the loads of Draw const in place */
    char* text;                             /* 0x40 */
};

/* a number, shown with `digits` integer and `decimals` fraction digits */
struct WidgetNumber : WidgetSheet {
    WidgetNumber()
    {
        digits = 3;
        decimals = 1;
        value = 0.0f;
    }
    WidgetNumber(int n)
    {
        digits = n;
        decimals = 0;
        value = 0.0f;
    }
    WidgetNumber(s16 n, s16 d)
    {
        digits = n;
        decimals = d;
        value = 0.0f;
    }
    WidgetNumber(f32 min, f32 max, int decimals);   /* the integer digits from the wider bound */
    ~WidgetNumber() {}
    virtual void CalcSize()
    {
        s32 n = decimals != 0 ? digits + decimals + 1 : digits;
        w = (u32)(font.scale * (f32)(n * 14));
        dirty = 1;
        h = (u32)(24.0f * font.scale);
        dirty = 1;
    }
    virtual void Draw(WindowMgr* mgr) const;

    mutable WinFontHandle font;             /* 0x30 mutable: keeps the loads of Draw const in place */
    u16 digits, decimals;                   /* 0x40 */
    f32 value;                              /* 0x44 */
};

/* a label with a lamp: the sheet "button_on" or "button_off" */
struct WidgetButtonLabel : WidgetLabel, MenuItem {
    WidgetButtonLabel(char* text, bool on);
    ~WidgetButtonLabel() {}
    virtual void Activate(Window* win, s32 x, s32 y)
    {
        on = !on;
        tex.set(on ? "button_on" : "button_off");
    }
    static char* sheetName(bool v) { return v ? "button_on" : "button_off"; }
    void setOn(bool v)
    {
        on = v;
        tex.set(sheetName(on));
    }
    void toggle() { setOn(!on); }

    bool on;                                /* 0x4C */
};

/* a window with an opening and closing animation that closes on button B and reads the pad for its content */
class WinStdBase : public Window {
public:
    WinStdBase(Widget* c);
    ~WinStdBase() {}
    virtual bool Update();
    virtual bool Draw() const;
    virtual void OpenAnim(s16 frames);
    virtual void CloseAnim(s16 n)
    {
        anim_count = n;
        anim_frames = n;
    }
    /* the window's rectangle at t (0 .. 1) of the animation */
    virtual void CalcOpenRect(s32* x0, s32* y0, s32* x1, s32* y1, f32 t) const = 0;
    bool isTop() const { return nextT() == 0; }
    /* the pad, by button bit; 0 while another window is open above this one */
    bool IsButtonHeld(u32 button);
    bool IsButtonTriggered(u32 button);
    bool IsButtonRepeated(u32 button);
    f32 GetStickX();
    f32 GetStickY();
    f32 GetSubStickX();
    f32 GetSubStickY();
    f32 GetAnalogL();
    f32 GetAnalogR();
    s32 inX() const { return content->x - left() + left(); }
    s32 inY() const { return content->y - top() + top(); }
    s32 totW() const { return (s32)content->outerW() + left() + right(); }
    s32 totH() const { return (s32)content->outerH() + top() + bottom(); }

    u32 inputsRead;                         /* 0x14 the pad inputs read this frame; WinTag shows the tags of the inputs in it */
    bool closable;                          /* 0x18 button B closes the window */
    SheetTex tex;                           /* 0x1C */
    s16 anim_count;                         /* 0x24 the animation: from -anim_frames to 0 while it opens, down to 0 while it closes */
    s16 anim_frames;                        /* 0x26 its length */
};

/* a folder's window: its title above the frame and the pad inputs its content reads below */
class WinTag : public WinStdBase {
public:
    WinTag(char* text, Widget* c);
    ~WinTag() {}
    virtual void Open() { OpenAnim(10); }
    virtual void Close() { CloseAnim(10); }
    virtual bool Update()
    {
        tex.set(isTop() ? "window_enable" : "window_disable");
        return WinStdBase::Update();
    }
    virtual bool Draw() const;
    virtual void CalcOpenRect(s32* x0, s32* y0, s32* x1, s32* y1, f32 t) const;

    char* text;                             /* 0x28 */
    s16 var_openX, var_openY;               /* 0x2C the point the window opens out of (ctor: the screen centre) */
    SheetTex tags[10];                      /* 0x30 */
};

/* the window a row opens for its editor or its choices */
class WinListBox : public WinStdBase {
public:
    WinListBox(char* sheet) : WinStdBase(0) { tex.set(sheet); }
    ~WinListBox() {}
    virtual void Open() { OpenAnim(5); }
    virtual void Close() { CloseAnim(5); }
    virtual void CalcOpenRect(s32* x0, s32* y0, s32* x1, s32* y1, f32 t) const;
};

/* a number row; Activate opens its editor in a list box */
struct WidgetScalePlain : MenuItem, WidgetNumber {
    /* the editor: left / right pick a digit, up / down change it, button A stores the value */
    struct Sub : WidgetNumber {
        Sub(int decimals, f32* target, f32 min, f32 max);
        ~Sub() {}
        virtual void OnOpen() { value = *target; }
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void DrawOverlay(WindowMgr* mgr);

        f32* target;                        /* 0x48 */
        f32 min, max;                       /* 0x4C */
        s32 digit;                          /* 0x54 the edited one: digits - 1 down to -decimals */
        SheetTex arrow;                     /* 0x58 "arrow_u" over the edited digit */
    };
    WidgetScalePlain(s32 decimals, f32 min, f32 max);
    ~WidgetScalePlain() {}
    void Setup(s32 decimals, f32 min, f32 max);
    WidgetScalePlain(s32 decimals, f32* p, f32 min, f32 max)
        : WidgetNumber(min, max, decimals),
          target(p),
          init(*p),
          box("window_s")
    {
        Setup(decimals, min, max);
    }
    f32& cell() { return target ? *target : init; }
    f32 get() const { return target ? *target : init; }
    void put(f32 v) { cell() = v; }
    virtual void Activate(Window* win, s32 x, s32 y)
    {
        editor->CalcSize();
        y += h;
        box.content->x = x + box.left();
        box.content->y = y + box.top();
        box.Open();
    }
    virtual void Update(Window* window, s32 x, s32 y) { WidgetNumber::value = target ? *target : init; }

    kar::auto_ptr<Sub> editor;              /* 0x50 the list box's content */
    f32* target;                            /* 0x54 the float the row edits; NULL: init is the value */
    f32 init;                               /* 0x58 */
    s32 x5C;                                /* no reader or writer found */
    WinListBox box;                         /* 0x60 */
};

struct WidgetScale : MenuItem, WidgetSheet {
    WidgetScale(char* text, s32 decimals, f32* target, f32 min, f32 max);
    WidgetScale(char* text, s32 decimals, f32 min, f32 max);
    ~WidgetScale() {}
    virtual void Activate(Window* win, s32 x, s32 y) { plain.Activate(win, label.w + label.left() + label.right() + x, y); }
    virtual void CalcSize();

    WidgetLabel label;                      /* 0x38 */
    WidgetScalePlain plain;                 /* 0x7C */
};

/* a labelled line of numbers with one editor */
struct WidgetScaleSet : MenuItem, WidgetSheet {
    struct Sub : WidgetNumber {
        Sub(s32 decimals, f32 min, f32 max);
        ~Sub() {}
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void DrawOverlay(WindowMgr* mgr);

        f32 min, max;                       /* 0x48 */
        s32 digit;                          /* 0x50 */
        f32* target;                        /* 0x54 */
        f32 edit;                           /* 0x58 */
        SheetTex arrow;                     /* 0x5C */
    };
    WidgetScalePlain& cur() { return *rows[cursorIndex]; }
    WidgetScaleSet(char* text, s32 decimals, u32 count, f32 min, f32 max);
    ~WidgetScaleSet()
    {
        for (u32 i = 0; i < rows.size; i++)
            delete rows.data[i];
    }
    virtual void Activate(Window* win, s32 x, s32 y)
    {
        s32 w = rows.data[0]->outerW();
        s32 labelW = label.w + label.left() + label.right();
        cur().Activate(win, labelW + cursorIndex * w + x, y);
    }
    virtual void CalcSize();
    virtual void Update(Window* window, s32 x, s32 y);
    virtual void DrawOverlay(WindowMgr* mgr);

    u32 cursorIndex;                        /* 0x38 */
    SheetTex cursor;                        /* 0x3C */
    Vector<WidgetScalePlain*> rows;         /* 0x44 owned */
    kar::auto_ptr<Sub> editor;              /* 0x50 */
    WidgetLabel label;                      /* 0x54 */
    WinListBox list;                        /* 0x98 */
};

/* a labelled line of on / off boxes */
struct WidgetButtonSet : WidgetSheet, MenuItem {
    WidgetButtonSet(char* text, u32 count);
    ~WidgetButtonSet() {}
    virtual void CalcSize();
    virtual void Update(Window* window, s32 x, s32 y);
    virtual void Draw(WindowMgr* mgr) const;
    virtual void Activate(Window* win, s32 x, s32 y)
    {
        checked.flip(cursor);
        boxes.data[cursor].setName(checked.test(cursor) ? "toggle_on" : "toggle_off");
    }
    void set(u32 pos, u8 v)
    {
        checked.set(pos, v);
        boxes.data[pos].setName(v ? "toggle_on" : "toggle_off");
    }

    u16 cursor;                             /* 0x38 the highlighted box */
    std::bitset<32> checked;                /* 0x3C */
    WidgetLabel label;                      /* 0x40 */
    Vector<SheetTex> boxes;                 /* 0x84 a sheet per box */
    SheetTex cursorSheet;                   /* 0x90 */
};

/* an on / off box */
struct WidgetButtonPlain : WidgetSheet, MenuItem {
    WidgetButtonPlain(bool on);
    ~WidgetButtonPlain() {}
    virtual void CalcSize()
    {
        w = 0x20;
        dirty = 1;
        h = 0x20;
        dirty = 1;
    }
    virtual void Draw(WindowMgr* mgr) const { toggleSheet.Draw(0x10, 0x10, 0x10, 0x10); }
    virtual void Activate(Window* win, s32 x, s32 y)
    {
        on = !on;
        toggleSheet.set(on ? "toggle_on" : "toggle_off");
    }
    void setOn(bool v)
    {
        on = v;
        toggleSheet.set(on ? "toggle_on" : "toggle_off");
    }
    bool isOn() const { return on; }

    bool on;                                /* 0x38 */
    SheetTex toggleSheet;                   /* 0x3C */
};

struct WidgetButton : WidgetSheet, MenuItem {
    WidgetButton(char* text, bool on);
    ~WidgetButton() {}
    virtual void CalcSize()
    {
        s32 a, b, t, u;
        plain.x = label.w + label.left() + label.right() + label.x;
        b = plain.outerH();
        a = label.h + label.top() + label.bottom();
        plain.y = label.y + (a - b) / 2;
        t = label.h + label.top() + label.bottom();
        u = plain.outerH();
        setSize(label.w + label.left() + label.right() + u, t);
    }
    virtual void Activate(Window* win, s32 x, s32 y) { plain.Activate(win, x, y); }

    WidgetLabel label;                      /* 0x38 */
    WidgetButtonPlain plain;                /* 0x7C */
};

inline WidgetButton::WidgetButton(char* text, bool on) : label(text), plain(on)
{
    label.SetParent(this);
    plain.SetParent(this);
    CalcSize();
}

/* shows a part of its first child, with scroll bars beside it */
struct WidgetScroll : Widget {
    struct ScrollSheet : SheetTex {
        ScrollSheet()
            : bar("bar"),
              carve("carve_s"),
              drawBarX(0),
              drawBarY(0),
              barStartX(0.0f),
              barEndX(1.0f),
              barStartY(0.0f),
              barEndY(1.0f)
        {
            id = lookup("carve");
        }
        ~ScrollSheet() {}
        virtual s32 GetBottom() const
        {
            s32 a = (id ? id->bottom : 0);
            s32 b = (drawBarX ? 0x12 : 0);
            return b + a;
        }
        virtual s32 GetRight() const
        {
            s32 a = id ? id->right : 0;
            s32 b = drawBarY ? 0x12 : 0;
            return b + a;
        }
        virtual void Draw(s32 x0, s32 y0, s32 x1, s32 y1) const;

        SheetTex bar, carve;                /* 0x08 */
        bool drawBarX, drawBarY;            /* 0x18 */
        f32 barStartX, barEndX;             /* 0x1C the visible part, 0 .. 1 */
        f32 barStartY, barEndY;             /* 0x24 */
    };
    WidgetScroll();
    ~WidgetScroll() {}
    virtual void CalcSize();

    ScrollSheet scroll;                     /* 0x28 */
};

/* a scrolled column of rows; it is as wide as they are and at most as high as its ctor or its owner says */
struct WidgetMenuBox : WidgetScroll {
    struct Container : Widget {
        Container() : arrow("arrow_r"), cursor("cursor"), selected(0), arrowY(0.0f) {}
        ~Container() {}
        Widget* const& GetSelected() const { return selected; }
        void GetSelectedRange(s32* top, u32* bottom) const;
        s32 GetSelectedCenter() { return selected->y + (selected->outerH() >> 1); }
        virtual void CalcSize();
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void DrawOverlay(WindowMgr* mgr);

        SheetTex arrow, cursor;             /* 0x28 */
        mutable Widget* selected;           /* 0x38 the selected row, a MenuItem; mutable: GetSelectedRange const reads it again after a store */
        f32 arrowY;                         /* 0x3C eased towards the selected row's centre */
    };

    /* a line between two groups of rows */
    struct Border : WidgetSheet {
        Border(char* sheet)
        {
            setSize(0, 1);
            tex.set(sheet);
        }
        ~Border() {}
    };
    WidgetMenuBox& operator<<(Widget& c)
    {
        container << c;
        return *this;
    }
    WidgetMenuBox();
    ~WidgetMenuBox();
    virtual void CalcSize()
    {
        w = container.outerW();
        dirty = 1;
        if (container.outerH() < h) {
            h = container.outerH();
            dirty = 1;
        }
    }
    virtual void Update(Window* window, s32 x, s32 y);

    Container container;                    /* 0x54 */
};

/* a line of items; left / right move the cursor between those that are MenuItems */
struct WidgetMenuItemBox : MenuItem, WidgetSheet {
    WidgetMenuItemBox(char* sheet) : index(0), cursor(sheet) {}
    ~WidgetMenuItemBox() {}
    WidgetMenuItemBox& operator<<(Widget& c)
    {
        c.SetParent(this);
        return *this;
    }
    virtual void Activate(Window* win, s32 x, s32 y);
    virtual void CalcSize();
    virtual void Update(Window* window, s32 x, s32 y);
    virtual void DrawOverlay(WindowMgr* mgr);

    u32 index;                              /* 0x38 the selected one of the MenuItem children */
    SheetTex cursor;                        /* 0x3C */
};

#include "game/a2d_autorepeatbutton.h"

/* the window manager of the debug scenes: it draws in the pixels of the a2d ortho */
class StdWindowMgr : public WindowMgr {
public:
    StdWindowMgr() : visible(true) {}
    ~StdWindowMgr() {}
    virtual void Update();
    virtual void Draw()
    {
        if (visible)
            WindowMgr::Draw();
    }
    virtual void SetOrigin(s32 x, s32 y);
    virtual void SetClip(s32 x0, s32 y0, s32 x1, s32 y1);
    bool isPressed(u32 button) const { return buttons[button].fired != 0; }

    AutoRepeatButton buttons[19];           /* 0x1C one per pad button */
    bool visible;                           /* 0x100 */
};

#endif
