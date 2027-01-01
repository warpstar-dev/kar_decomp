/* The window list's walks: the notes to a window's widgets when it opens and closes, and WindowMgr's update and draw. */
#include "types.h"
#include "game/a2d_window.h"

extern "C" void Window_NotifyOpen(Window* owner, Widget* node) {
    Widget* v1;
    Widget* v2;
    Widget* v3;
    Widget* v4;
    Widget* v5;
    Widget* v6;
    Widget* v7;
    Widget* v8;
    Widget* v9;

    v1 = node->GetFirstChild();
    while (v1 != NULL) {
        v2 = v1->GetFirstChild();
        while (v2 != NULL) {
            v3 = v2->GetFirstChild();
            while (v3 != NULL) {
                v4 = v3->GetFirstChild();
                while (v4 != NULL) {
                    v5 = v4->GetFirstChild();
                    while (v5 != NULL) {
                        v6 = v5->GetFirstChild();
                        while (v6 != NULL) {
                            v7 = v6->GetFirstChild();
                            while (v7 != NULL) {
                                v8 = v7->GetFirstChild();
                                while (v8 != NULL) {
                                    v9 = v8->GetFirstChild();
                                    while (v9 != NULL) {
                                        Window_NotifyOpen(owner, v9);
                                        v9 = v9->GetNext();
                                    }
                                    v8->OnOpen();
                                    v8 = v8->GetNext();
                                }
                                v7->OnOpen();
                                v7 = v7->GetNext();
                            }
                            v6->OnOpen();
                            v6 = v6->GetNext();
                        }
                        v5->OnOpen();
                        v5 = v5->GetNext();
                    }
                    v4->OnOpen();
                    v4 = v4->GetNext();
                }
                v3->OnOpen();
                v3 = v3->GetNext();
            }
            v2->OnOpen();
            v2 = v2->GetNext();
        }
        v1->OnOpen();
        v1 = v1->GetNext();
    }
    node->OnOpen();
}

/* the first live Window::Handle (dynamic_cast of ObjCollect<Window::Handle>'s list head) */
inline Window::Handle* FirstWindowHandle(void)
{
    return dynamic_cast<Window::Handle*>(ObjCollect<Window::Handle>::head);
}

/* Window slot 9 (Window::Close) passes the window and its content widget (Window::content): every Window::Handle of the
 * window gets OnWindowClose, then the same for each child widget, depth first, then the widget's OnClose. */
extern "C" {
void Window_NotifyClose(Window* owner, Widget* node)
{
    Window::Handle* o;
    Widget* c;

    for (o = FirstWindowHandle(); o != NULL; o = o->nextT()) {
        if (o->window == owner) {
            o->OnWindowClose(owner);
        }
    }
    for (c = node->GetFirstChild(); c; c = c->GetNext()) {
        Window_NotifyClose(owner, c);
    }
    node->OnClose();
}
}

void WindowMgr::Update()
{
    Window* n = FirstWindow();
    while (n != NULL) {
        if (n->Update()) {
            WindowMgr_UpdateWidget(this, n->content, n, 0, 0);
        }
        n = n->GetNext();
    }
}

/* lays out and draws every window (ObjCollect<Window> walk) on the 640x480 screen */
void WindowMgr::Draw()
{
    Window* n;
    s32 w;
    s32 h;
    for (n = FirstWindow(); n != NULL; n = n->GetNext()) {
        h = n->content->y - n->top() + n->top();
        w = n->content->x - n->left() + n->left();
        this->x = w;
        this->y = h;
        SetOrigin(w, h);
        setClip(0, 0, 0x280, 0x1e0);
        if (n->Draw()) {
            WindowMgr_DrawWidget(this, n->content, 0, 0, 0, 0, 0x280, 0x1e0);
        }
    }
}

extern "C" void WindowMgr_UpdateWidget(WindowMgr* mgr, Widget* node, Window* window, s32 x, s32 y)
{
    bool any;
    Widget* c;

    x = node->x + node->left() + x;
    y = node->y + node->top() + y;
    node->Update(window, x, y);
    any = false;
    for (c = node->GetFirstChild(); c != NULL; c = c->GetNext()) {
        WindowMgr_UpdateWidget(mgr, c, window, x, y);
        any = any || c->dirty;
        c->dirty = 0;
    }
    if (any) {
        node->CalcSize();
        node->dirty = 1;
    }
}

static inline const s32& maxv(const s32& a, const s32& b) {
    return (a < b) ? b : a;
}

static inline const s32& minv(const s32& a, const s32& b) {
    return (b < a) ? b : a;
}

static inline void setOrigin(WindowMgr* mgr, s32 x, s32 y) {
    mgr->x = x;
    mgr->y = y;
    mgr->SetOrigin(x, y);
}

extern "C" void WindowMgr_DrawWidget(WindowMgr* mgr, Widget* w, s32 x, s32 y, s32 l, s32 t, s32 r, s32 b) {
    Widget* c;

    setOrigin(mgr, x + w->x + w->left(), y + w->y + w->top());
    x += w->x;
    y += w->y;
    if (w->sheet != NULL) {
        l = maxv(l, x);
        t = maxv(t, y);
        { s32 e = w->right(); s32 o = w->left(); r = minv(r, w->w + o + e + x); }
        { s32 e = w->bottom(); s32 o = w->top(); b = minv(b, w->h + o + e + y); }
        if (l <= r && t <= b) {
            mgr->setClip(l, t, r, b);
            w->sheet->Draw(0, 0, w->w, w->h);
        }
    }
    x += w->left();
    y += w->top();
    l = maxv(l, x);
    t = maxv(t, y);
    r = minv(r, x + w->w);
    b = minv(b, y + w->h);
    if (r < l || b < t) {
        return;
    }
    mgr->setClip(l, t, r, b);
    w->Draw(mgr);
    for (c = w->GetFirstChild(); c != NULL; c = c->GetNext()) {
        WindowMgr_DrawWidget(mgr, c, x, y, l, t, r, b);
    }
    setOrigin(mgr, x, y);
    mgr->setClip(l - w->left(), t - w->top(), r + w->right(), b + w->bottom());
    w->DrawOverlay(mgr);
}
