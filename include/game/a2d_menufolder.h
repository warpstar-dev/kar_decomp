#ifndef _GAME_A2D_MENUFOLDER_H_
#define _GAME_A2D_MENUFOLDER_H_

/*
 * WidgetSpinBox, WidgetFolder and WidgetMenuFolder, and the inline ctors of the rows (game/a2d_window.h) that only the files with
 * menus expand. The casts stand here because they put the records of StdWindowMgr and WidgetSpinBox::Menu into every file that
 * parses them.
 */

#include "game/a2d_window.h"

inline StdWindowMgr* GetStdWindowMgr() { return dynamic_cast<StdWindowMgr*>(Singleton<WindowMgr>::instance); }

inline WidgetButtonLabel::WidgetButtonLabel(char* text, bool on) : WidgetLabel(text), on(on)
{
    setOn(on);
    font.setScale(0.75f);
}

inline WidgetButtonPlain::WidgetButtonPlain(bool on) : on(on), toggleSheet(on ? "toggle_on" : "toggle_off") { CalcSize(); }
inline WidgetScroll::WidgetScroll() { sheet = &scroll; }
inline WidgetMenuBox::WidgetMenuBox()
{
    container.SetParent(this);
    setSize(100, 200);
}

/* a row that shows the chosen one of a list of names; Activate opens the list */
struct WidgetSpinBox : MenuItem, WidgetSheet {
    struct Menu : WidgetMenuBox {
        struct Item : MenuItem, WidgetLabel {
            Item(char* text) : WidgetLabel(text) {}
            ~Item() {}
        };
        Menu();
        ~Menu();
        void AddItem(char* text);
        void SetIndex(u32 index);
        virtual void CalcSize();
        virtual void Update(Window* window, s32 x, s32 y);
        char* GetItemText(u32 index) const;

        u16 index;                          /* 0x94 the chosen name */
        u16 cursor;                         /* 0x96 */
        u16 count;                          /* 0x98 */
    };

    struct CurrentItem : Window::Handle, WidgetLabel {
        CurrentItem(Window* list);
        ~CurrentItem() {}
        virtual void OnWindowClose(Window* w)
        {
            Menu* m = dynamic_cast<Menu*>(w->content);
            text = m->GetItemText(m->index);
        }
        virtual void CalcSize()
        {
            Menu* m = dynamic_cast<Menu*>(window->content);
            text = m->GetItemText(m->index);
        }
        virtual void SetParent(FL_Tree<Widget>* p) { WidgetLabel::SetParent(p); }
    };
    WidgetSpinBox(char* text);
    ~WidgetSpinBox() {}
    virtual void Activate(Window* win, s32 x, s32 y)
    {
        s32 x1;
        s32 y1;
        y1 = y + h / (s32)2;
        x1 = x + w;
        list.content->x = x1 + list.left();
        list.content->y = y1 + list.top();
        list.Open();
    }
    virtual void CalcSize();

    Menu menu;                              /* 0x038 */
    WinListBox list;                        /* 0x0D4 */
    WidgetLabel label;                      /* 0x0FC */
    CurrentItem current;                    /* 0x140 */
};

/* a row that opens a window of its own: its title and an arrow */
struct WidgetFolder : MenuItem, WidgetSheet, Window::Handle {
    WidgetFolder(char* title, Widget* content);
    ~WidgetFolder() {}
    virtual void Activate(Window* win, s32 x, s32 y);
    virtual void CalcSize()
    {
        u32 hh = label.outerH();
        setSize(label.outerW() + 0x20, hh);
    }
    virtual void Draw(WindowMgr* mgr) const
    {
        arrow.Draw((s32)label.outerW() + 0xC, (s32)label.outerH() / 2, (s32)label.outerW() + 0xC, (s32)label.outerH() / 2);
    }

    WidgetLabel label;                      /* 0x048 */
    SheetTex arrow;                         /* 0x08C */
    WinTag tag;                             /* 0x094 */
    Widget* content;                        /* 0x114 the tag's content */
};

/* a folder whose content is a menu box */
struct WidgetMenuFolder : WidgetFolder {
    WidgetMenuFolder(char* title);
    ~WidgetMenuFolder() {}
    WidgetMenuFolder& operator<<(Widget& c)
    {
        box << c;
        return *this;
    }

    WidgetMenuBox box;                      /* 0x118 */
};

inline WidgetScalePlain::WidgetScalePlain(s32 decimals, f32 min, f32 max)
    : WidgetNumber(min, max, decimals),
      target(0),
      init(0.0f),
      box("window_s")
{
    Setup(decimals, min, max);
}

inline WidgetScale::WidgetScale(char* text, s32 decimals, f32* target, f32 min, f32 max) : label(text), plain(decimals, target, min, max)
{
    label.SetParent(this);
    plain.SetParent(this);
}

inline WidgetScale::WidgetScale(char* text, s32 decimals, f32 min, f32 max) : label(text), plain(decimals, min, max)
{
    label.SetParent(this);
    plain.SetParent(this);
}

inline WidgetMenuFolder::WidgetMenuFolder(char* title) : WidgetFolder(title, 0)
{
    content = &box;
    tag.content = content;
}

#endif
