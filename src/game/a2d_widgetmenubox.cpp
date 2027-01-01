#include "types.h"
#include "msl/ansi_files.h"
#include "game/heap.h"
#include "game/a2d_menufolder.h"
WidgetMenuBox::~WidgetMenuBox()
{
    Widget* p = GetFirstChild()->GetFirstChild();
    while (p != NULL) {
        Widget* next = p->GetNext();
        if (dynamic_cast<Border*>(p) != 0) delete p;
        p = next;
    }
}
void WidgetMenuBox::Update(Window*, s32, s32)
{
    s32 spC;
    u32 sp8;
    s32 x;
    s32 n;

    container.GetSelectedRange(&spC, &sp8);
    x = spC + container.y;
    spC = x;
    sp8 = sp8 + container.y;
    if (x < 0) {
        n = (s32)(0.3f * (f32)x);
        spC = n;
        if (n == 0) {
            n = -1;
        }
        container.y = container.y - n;
    } else if (h < sp8) {
        n = (s32)(0.3f * (f32)(sp8 - h));
        sp8 = n;
        if (n == 0) {
            n = 1;
        }
        container.y = container.y - n;
    }
    WidgetScroll::CalcSize();
}
static inline u32& maxU(u32& a, u32& b) { return a < b ? b : a; }
void WidgetMenuBox::Container::CalcSize()
{
    u32 maxw = 0;
    u32 w;
    s32 y = 0;
    Widget* n;
    Widget* d;

    for (n = GetFirstChild(); n != NULL; n = n->GetNext()) {
        n->x = 0;
        n->y = y;
        y = n->h + n->top() + n->bottom() + y;
        w = n->outerW();
        maxw = maxU(maxw, w);
    }
    for (n = GetFirstChild(); n != NULL; n = n->GetNext()) {
        d = dynamic_cast<WidgetMenuBox::Border*>(n);
        if (d != NULL) {
            d->setOuterW(maxw);
        }
    }
    setSize(maxw, y);
    n = selected;
    if (n != NULL) {
        arrowY = (f32) (selected->y + ((u32) (n->h + n->top() + n->bottom()) >> 1));
    }
}
void WidgetMenuBox::Container::GetSelectedRange(s32* top, u32* bottom) const
{
    if (GetSelected() != NULL) {
        *top = selected->y;
        *bottom = selected->outerH() + selected->y;
    } else {
        *bottom = 0;
        *top = 0;
    }
}
void WidgetMenuBox::Container::Update(Window* obj, s32 a, s32 b)
{
    WinStdBase* d;
    Widget* n;
    Widget* m;
    s32 top;
    Widget* n2;
    Widget* m2;

    d = dynamic_cast<WinStdBase*>(obj);
    if (selected != NULL) {
        if (d->IsButtonRepeated(0xb)) {
            for (n = selected->GetPrev(); n != NULL && dynamic_cast<MenuItem*>(n) == NULL; n = n->GetPrev()) {
            }
            if (n != NULL) {
                dynamic_cast<MenuItem*>(selected)->selected = 0;
                selected = n;
                dynamic_cast<MenuItem*>(selected)->selected = 1;
            }
        } else if (d->IsButtonRepeated(0xc)) {
            for (n = selected->GetNext(); n != NULL && dynamic_cast<MenuItem*>(n) == NULL; n = n->GetNext()) {
            }
            if (n != NULL) {
                dynamic_cast<MenuItem*>(selected)->selected = 0;
                selected = n;
                dynamic_cast<MenuItem*>(selected)->selected = 1;
            }
        }
        m = selected;
        arrowY += 0.3f * ((f32) (selected->y + ((u32) (m->h + m->top() + m->bottom()) >> 1)) - arrowY);
        if (obj->nextT() == NULL && d->IsButtonTriggered(0)) {
            m2 = selected;
            top = m2->y;
            {
                MenuItem* it = dynamic_cast<MenuItem*>(m2);
                it->Activate(obj, a + m2->x, b + top);
            }
        }
    } else {
        for (n2 = GetFirstChild(); n2 != NULL && dynamic_cast<MenuItem*>(n2) == NULL; n2 = n2->GetNext()) {
            }
        selected = n2;
        m = selected;
        if (m != NULL) {
            arrowY = (f32) (selected->y + ((u32) (m->h + m->top() + m->bottom()) >> 1));
        }
    }
}
void WidgetMenuBox::Container::DrawOverlay(WindowMgr* mgr)
{
    Widget* n;
    s32 h;
    s32 y;
    Widget* n2;
    s32 i;
    if (selected != NULL && dynamic_cast<MenuItem*>(selected) != NULL) {
        mgr->setClip(mgr->x0 - 8, mgr->y0 - 8, mgr->x1 + 8, mgr->y1 + 8);
        n = selected;
        h = n->h + n->top() + n->bottom();
        n2 = selected;
        y = n2->y;
        cursor.Draw(4, selected->y + 4, n2->w + n2->left() + n2->right() - 4, y + h - 4);
        mgr->setClip(0, 0, 0x280, 0x1e0);
        i = arrowY;
        arrow.Draw(-8, i, -8, i);
    }
}
void WidgetMenuItemBox::CalcSize()
{
    u32 maxh = 0;
    u32 h;
    Widget* n;
    Widget* p;

    for (n = GetFirstChild(); n != NULL; n = n->GetNext()) {
        h = n->outerH();
        maxh = maxU(maxh, h);
    }
    for (n = GetFirstChild(); n != NULL; n = n->GetNext()) {
        if (n == GetFirstChild()) {
            n->setPos(0, (maxh - n->outerH()) >> 1);
        } else {
            p = n->GetPrev();
            n->x = p->x + p->outerW();
            p = n->GetPrev();
            n->y = p->y + (s32)(p->outerH() - n->outerH()) / 2;
        }
        if (n->GetNext() == NULL) {
            setSize(n->x + n->outerW(), maxh);
        }
    }
}
void WidgetMenuItemBox::Activate(Window* win, s32 x, s32 y)
{
    u32 i = 0;
    Widget* it = GetFirstChild();
    while (it != NULL) {
        MenuItem* d = dynamic_cast<MenuItem*>(it);
        if (d != NULL) {
            if (index == i) {
                d->Activate(win, x + it->x, y);
                return;
            }
            i++;
        }
        it = it->GetNext();
    }
}
void WidgetMenuItemBox::Update(Window* obj, s32, s32)
{
    if (selected) {
        WinStdBase* d = dynamic_cast<WinStdBase*>(obj);
        u32 n = 0;
        Widget* it = GetFirstChild();
        while (it != NULL) {
            if (dynamic_cast<MenuItem*>(it) != NULL) {
                n++;
            }
            it = it->GetNext();
        }
        if (d->IsButtonRepeated(0xd) && index != 0) {
            index--;
        }
        if (d->IsButtonRepeated(0xe) && index < n - 1) {
            index++;
        }
    }
}
void WidgetMenuItemBox::DrawOverlay(WindowMgr* mgr)
{
    u32 idx;
    MenuItem* found;
    u32 i;
    Widget* n;
    s32 y;
    s32 h;

    if (!selected) {
        return;
    }
    i = 0;
    found = 0;
    n = GetFirstChild();
    idx = index;
    for (; n != 0; n = n->GetNext()) {
        found = dynamic_cast<MenuItem*>(n);
        if (found) {
            if (idx == i) {
                break;
            }
            i++;
        }
    }
    if (!found) {
        return;
    }
    h = n->h + n->top() + n->bottom();
    y = n->y;
    cursor.Draw(n->x + 4, n->y + 4, n->w + n->left() + n->right() + n->x - 4, y + h - 4);
}
WidgetFolder::WidgetFolder(char* text, Widget* w) : Window::Handle(&tag), label(text), arrow("folder"), tag(text, 0), content(w)
{
    label.SetParent(this);
    tag.content = w;
    tag.closable = 1;
}
void WidgetFolder::Activate(Window*, s32 x, s32 y)
{
    s32 px;
    s32 py;
    py = y + h / (s32)2;
    px = x + w;
    tag.content->x = px + tag.left();
    tag.content->y = tag.top() + py;
    s32 hh = h / (s32)2;
    tag.var_openX = x + w;
    tag.var_openY = y + hh;
    tag.Open();
}
WidgetSpinBox::WidgetSpinBox(char* t) : list("window_s"), label(t), current(&list)
{
    list.content = &menu;
    list.closable = 1;
    label.SetParent(this);
    current.SetParent(this);
}
WidgetSpinBox::CurrentItem::CurrentItem(Window* w) : Window::Handle(w), WidgetLabel("a")
{
    tex.set("carve_white");
    font.scale = 0.75f;
    WidgetLabel::CalcSize();
}
void WidgetSpinBox::CalcSize()
{
    menu.CalcSize();
    current.setOuterW((u32)(0.75f * (f32)menu.outerW()));
    current.x = label.outerW() + 4;
    current.y = (s32)(label.outerH() - current.outerH()) / 2;
    setSize(label.outerW() + 4 + current.outerW(), label.outerH());
}
WidgetSpinBox::Menu::Menu() : index(0), cursor(0), count(0) { scroll.set("carve_white"); }
WidgetSpinBox::Menu::~Menu()
{
    Widget* n = GetFirstChild()->GetFirstChild();
    while (n != NULL) { Widget* next = n->GetNext(); delete n; n = next; }
}
static inline const u32& maxC(const u32& a, const u32& b) { return a < b ? b : a; }
void WidgetSpinBox::Menu::CalcSize()
{
    u32 mw = 0;
    Widget* n;
    for (n = GetFirstChild()->GetFirstChild(); n != NULL; n = n->GetNext()) mw = maxC(mw, n->outerW());
    for (n = GetFirstChild()->GetFirstChild(); n != NULL; n = n->GetNext()) n->fitW(mw);
    w = mw;
    dirty = 1;
}
void WidgetSpinBox::Menu::AddItem(char* text)
{
    if (*text != 0) {
        Item* t = new Item(text);
        t->tex.set(count++ % 2 != 0 ? "base0" : "base1");
        t->SetParent(&container);
    } else {
        Border* b = new Border("border0");
        b->SetParent(&container);
    }
}
void WidgetSpinBox::Menu::SetIndex(u32 k)
{
    Widget* it;
    Widget* m;
    s32 top;
    Widget* m2;
    u32 bot;
    Widget* n;
    index = k;
    for (n = GetFirstChild()->GetFirstChild(); n != NULL; n = n->GetNext()) {
        if (dynamic_cast<WidgetSpinBox::Menu::Item*>(n) != NULL) {
            if (k == 0) {
                CalcSize();
                container.CalcSize();
                container.selected = n;
                for (it = container.GetFirstChild(); it != NULL; it = it->GetNext()) {
                    if (it == container.selected) {
                        break;
                    }
                }
                m = container.selected;
                container.arrowY = (f32) (container.selected->y + ((u32) (m->h + m->top() + m->bottom()) >> 1));
                m2 = container.selected;
                if (m2 != NULL) {
                    top = m2->y;
                    bot = m2->h + m2->top() + m2->bottom() + container.selected->y;
                } else {
                    bot = 0;
                    top = 0;
                }
                if (top + container.y < 0) {
                    container.y = -top;
                }
                if (bot + container.y > h) {
                    container.y = h - bot;
                }
                return;
            }
            k--;
        }
    }
}
char* WidgetSpinBox::Menu::GetItemText(u32 n) const
{
    Widget* it = GetFirstChild()->GetFirstChild();
    while (it != NULL) {
        if (dynamic_cast<WidgetSpinBox::Menu::Item*>(it) != NULL) {
            if (n == 0) {
                return (dynamic_cast<WidgetSpinBox::Menu::Item*>(it))->text;
            }
            n--;
        }
        it = it->GetNext();
    }
    return 0;
}
void WidgetSpinBox::Menu::Update(Window* obj, s32, s32)
{
    WinStdBase* d;
    s32 top;
    Widget* sel;
    Widget* m;
    u32 bot;
    u32 b;
    s32 k;
    Widget* it;

    d = dynamic_cast<WinStdBase*>(obj);
    m = container.selected;
    if (m != NULL) {
        top = m->y;
        bot = m->h + m->top() + m->bottom() + container.selected->y;
    } else {
        bot = 0;
        top = 0;
    }
    top += container.y;
    b = bot + container.y;
    if (top < 0) {
        k = (s32) (0.3f * (f32) top);
        container.y = container.y - (k != 0 ? k : -1);
    } else {
        u32 h = this->h;
        if (h < b) {
        k = (s32) (0.3f * (f32) (b - h));
        container.y = container.y - (k != 0 ? k : 1);
        }
    }
    WidgetScroll::CalcSize();
    sel = container.selected;
    cursor = 0;
    for (it = GetFirstChild()->GetFirstChild(); it != NULL; it = it->GetNext()) {
        if (dynamic_cast<WidgetSpinBox::Menu::Item*>(it) != NULL) {
            if (it == sel) {
                break;
            }
            cursor++;
        }
    }
    if (d->IsButtonTriggered(0)) {
        index = cursor;
        obj->Close();
    }
}
