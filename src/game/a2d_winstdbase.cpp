#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "game/heap.h"
#include "sysdolphin/baselib/controller.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "game/a2d_color.h"
#include "game/a2d_window.h"
static void setWindowOrtho(Mtx44 proj, f32 x, f32 y) { C_MTXOrtho(proj, -y, 480.0f - y, -x, 640.0f - x, 0.0f, 2.0f); }
static inline void lookAt(MtxPtr view) {
    Vec3 eye = { 0.0f, 0.0f, 1.0f };
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    Vec3 at = { 0.0f, 0.0f, 0.0f };
    C_MTXLookAt(view, &eye, &up, &at);
}
inline StdWindowMgr* GetStdWindowMgr() { return dynamic_cast<StdWindowMgr*>(getInstance<WindowMgr>()); }
WinStdBase::WinStdBase(Widget* c) : Window(c), inputsRead(0), closable(0), anim_count(0) { sheet = &tex; }
static u32 ButtonMasks[19] = { 0x100, 0x200, 0x40, 0x20, 0x400, 0x800, 0x10, 0x8, 0x4, 0x1, 0x2, 0x10000, 0x20000, 0x40000, 0x80000, 0x100000, 0x200000, 0x400000, 0x800000 };
template <u32 N> static inline void setbit(u32& bits, u32 idx) { if (idx >= N) { fprintf(&__files[2], "index out of range of bitset::set"); abort(); } bits |= 1 << idx; }
bool WinStdBase::IsButtonHeld(u32 button) { if (GetNext() != NULL) return false; setbit<19>(inputsRead, button); s32 t = ButtonMasks[button]; return (t & HSD_PadCopyStatus[0].button) != 0; }
bool WinStdBase::IsButtonTriggered(u32 button) { if (GetNext() != NULL) return false; setbit<19>(inputsRead, button); s32 t = ButtonMasks[button]; return (t & HSD_PadCopyStatus[0].trigger) != 0; }
bool WinStdBase::IsButtonRepeated(u32 button) { if (GetNext() != NULL) return false; setbit<19>(inputsRead, button); return GetStdWindowMgr()->isPressed(button); }
f32 WinStdBase::GetStickX() { if (GetNext() != 0) return 0.0f; inputsRead |= 0x2000; inputsRead |= 0x4000; return HSD_PadCopyStatus[0].nml_stickX; }
f32 WinStdBase::GetStickY() { if (GetNext() != 0) return 0.0f; inputsRead |= 0x800; inputsRead |= 0x1000; return HSD_PadCopyStatus[0].nml_stickY; }
f32 WinStdBase::GetSubStickX() { if (GetNext() != 0) return 0.0f; inputsRead |= 0x20000; inputsRead |= 0x40000; return HSD_PadCopyStatus[0].nml_subStickX; }
f32 WinStdBase::GetSubStickY() { if (GetNext() != 0) return 0.0f; inputsRead |= 0x20000; inputsRead |= 0x40000; return HSD_PadCopyStatus[0].nml_subStickY; }
f32 WinStdBase::GetAnalogL() { if (GetNext() != 0) return 0.0f; inputsRead |= 4; return HSD_PadCopyStatus[0].nml_analogL; }
f32 WinStdBase::GetAnalogR() { if (GetNext() != 0) return 0.0f; inputsRead |= 8; return HSD_PadCopyStatus[0].nml_analogR; }
static inline s32 innerW(Widget* c) { return c->w + c->left() + c->right(); }
static inline s32 innerH(Widget* c) { return c->h + c->top() + c->bottom(); }
static inline s32 width(Window* w) { return innerW(w->content) + w->left() + w->right(); }
static inline s32 height(Window* w) { return innerH(w->content) + w->top() + w->bottom(); }
static inline s32 getX(Window* w) { return w->content->x - w->left(); }
static inline void setX(Window* w, s32 v) { w->content->x = v + w->left(); }
static inline s32 getY(Window* w) { return w->content->y - w->top(); }
static inline void setY(Window* w, s32 v) { w->content->y = v + w->top(); }
void WinStdBase::OpenAnim(s16 frames)
{
    Window::Open();
    if ((u32)(getX(this) + width(this)) > 600) {
        if (getX(this) - width(this) < 40) {
            setX(this, 40);
        } else {
            setX(this, getX(this) - width(this));
        }
    }
    if ((u32)(getY(this) + height(this)) > 440) {
        if (getY(this) - height(this) < 40) {
            setY(this, 40);
        } else {
            setY(this, getY(this) - height(this));
        }
    }
    anim_count = -frames;
    anim_frames = frames;
}
bool WinStdBase::Update()
{
    s16 c = anim_count;
    if (c == 0) {
        if (GetNext() == 0 && closable != 0 &&
            (HSD_PadCopyStatus[0].trigger & 0x200)) {
            Close();
        }
        inputsRead = 0;
        return true;
    }
    if (c < 0) {
        anim_count = c + 1;
    } else {
        c--;
        anim_count = c;
        if (c == 0) {
            Window::Close();
        }
    }
    return false;
}
bool WinStdBase::Draw() const
{
    f32 t;
    s32 x;
    s32 y;
    s32 w;
    s32 h;

    t = 1.0f;
    if (anim_count < 0) {
        t = (f32)(anim_frames + anim_count) / (f32)anim_frames;
    } else if (anim_count > 0) {
        t = (f32)anim_count / (f32)anim_frames;
    }
    x = inX();
    y = inY();
    w = totW() - right() - left() + x;
    h = totH() - bottom() - top() + y;
    CalcOpenRect(&x, &y, &w, &h, t);
    x -= inX();
    y -= inY();
    w -= inX();
    h -= inY();
    tex.Draw(x, y, w, h);
    return anim_count == 0;
}
WinTag::WinTag(char* name, Widget* x) : WinStdBase(x), text(name), var_openX(0x140), var_openY(0xf0)
{
    s32 i;
    tex.set("window_enable");
    char* names[10] = { "pad_l", "pad_r", "pad_f", "pad_s", "pad_a", "pad_b", "pad_x", "pad_y", "pad_c", "pad_z" };
    for (i = 0; i < 10; i++) {
        tags[i].id = lookup(names[i]);
    }
}
static inline u32 heldButtons() { return HSD_PadCopyStatus[0].button; }
/* one of the four bits from s up */
static inline u8 anyOfFour(u32 f, u32 s) {
    u8 b = (f >> s) & 1;
    if (!b) b = (f >> (s + 1)) & 1;
    if (!b) b = (f >> (s + 2)) & 1;
    if (!b) b = (f >> (s + 3)) & 1;
    return b;
}
/* the ten button tags' flags; set without the range check of std::bitset */
struct ButtonTagSet {
    ButtonTagSet() : bits(0) {}
    static void setBit(u32* m, s32 pos, u32 v)
    {
        u32 bit = 1 << pos;
        if (v) {
            *m |= bit;
        } else {
            *m &= ~bit;
        }
    }
    void set(s32 pos, u32 v) { setBit(&bits, pos, v); }
    u32 test(u32 pos)
    {
        if (pos >= 10) {
            fprintf(&__files[2], "index out of range of bitset::test");
            abort();
        }
        return bits & (1 << pos);
    }

    u32 bits;
};
bool WinTag::Draw() const
{
    f32 view[3][4];
    f32 proj[4][4];
    bool ret = WinStdBase::Draw();
    if (ret) {
    if (closable) tags[5].Draw(totW() - 36, -17, totW() - 36, -17);
    u32 f = inputsRead;
    ButtonTagSet m;
    m.set(0, (f >> 2) & 1);
    m.set(1, f & 8);
    m.set(2, anyOfFour(f, 7));
    m.set(3, anyOfFour(f, 11));
    m.set(4, f & 1);
    m.set(5, f & 2);
    m.set(6, f & 0x10);
    m.set(7, f & 0x20);
    m.set(8, anyOfFour(f, 15));
    m.set(9, f & 0x40);
    s32 y = totW() - 36;
    for (s32 i = 9; i >= 0; i--) {
        if (m.test(i)) {
            tags[i].Draw(y, totH() - 58, y, totH() - 58);
            y -= 24;
        }
    }
    setWindowOrtho(proj, 0, 0);
    GXSetProjection(proj, 1);
    lookAt(view);
    GXLoadPosMtxImm(view, 0);
    GXSetScissor(0, 0, 640, 480);
    WinFontHandle t;
    WinFontLayout b(FontLayoutRect(0, 0, 0, 0));
    s32 yy = content->y - top() + 12;
    s32 xx = content->x - left() + left();
    b.setPos(xx, yy);
    t.scale = 0.75f;
    t.color = RGBA(255, 255, 255, 255);
    t.style |= 2;
    FontLayout_Print(&b, &t, text);
    }
    return ret;
}
void WinTag::CalcOpenRect(s32* x0, s32* y0, s32* x1, s32* y1, f32 t) const
{
    *x0 = (s32)FL_Lerp((f32)var_openX, (f32)*x0, t);
    *y0 = (s32)FL_Lerp((f32)var_openY, (f32)*y0, t);
    *x1 = (s32)FL_Lerp((f32)var_openX, (f32)*x1, t);
    *y1 = (s32)FL_Lerp((f32)var_openY, (f32)*y1, t);
}
void WinListBox::CalcOpenRect(s32* x0, s32* y0, s32* x1, s32* y1, f32 t) const { *y1 = (s32)FL_Lerp((f32)*y0, (f32)*y1, t); }
static inline f32 rat(s32 a, u32 b) { return (f32)a / (f32)b; }
static inline f32 urat(u32 a, u32 b) { return (f32)a / (f32)b; }
void WidgetScroll::CalcSize()
{
    u32 x;
    u32 y;
    s32 cx;
    s32 cy;

    {
        u32 m41 = scroll.drawBarY ? 16 : 0;
        x = m41 + w;
        u32 m40 = scroll.drawBarX ? 16 : 0;
        y = m40 + h;
    }
    cx = (x < GetFirstChild()->outerW()) ? -1 : (x - 16 >= GetFirstChild()->outerW());
    cy = (y < GetFirstChild()->outerH()) ? -1 : (y - 16 >= GetFirstChild()->outerH());
    scroll.drawBarX = (cx == -1 || (cx == 0 && cy == -1));
    scroll.drawBarY = (cy == -1 || (cy == 0 && cx == -1));
    setSize(x - (scroll.drawBarY ? 16 : 0), y - (scroll.drawBarX ? 16 : 0));
    scroll.barStartX = rat(-GetFirstChild()->x, GetFirstChild()->outerW());
    {
        s32 b = GetFirstChild()->x;
        u32 a = w;
        scroll.barEndX = urat(a - b, GetFirstChild()->outerW());
    }
    scroll.barStartY = rat(-GetFirstChild()->y, GetFirstChild()->outerH());
    {
        s32 b = GetFirstChild()->y;
        u32 a = h;
        scroll.barEndY = urat(a - b, GetFirstChild()->outerH());
    }
}
void WidgetScroll::ScrollSheet::Draw(s32 x0, s32 y0, s32 x1, s32 y1) const
{
    SheetTex::Draw(x0, y0, x1, y1);
    if (drawBarX != 0) {
        carve.Draw(x0, y1 + 0x12, x1, y1 + 0x12);
        bar.Draw((s32) (barStartX * (f32) (x1 - x0)), y1 + 0x12,
                                    (s32) (barEndX * (f32) (x1 - x0)), y1 + 0x12);
    }
    if (drawBarY != 0) {
        carve.Draw(x1 + 0x12, y0, x1 + 0x12, y1);
        bar.Draw(x1 + 0x12, (s32) (barStartY * (f32) (y1 - y0)),
                                    x1 + 0x12, (s32) (barEndY * (f32) (y1 - y0)));
    }
}
void StdWindowMgr::Update() {
    buttons[0].Update((heldButtons() >> 8) & 1);
    buttons[1].Update((heldButtons() >> 9) & 1);
    buttons[2].Update((heldButtons() >> 6) & 1);
    buttons[3].Update((heldButtons() >> 5) & 1);
    buttons[4].Update((heldButtons() >> 10) & 1);
    buttons[5].Update((heldButtons() >> 11) & 1);
    buttons[6].Update((heldButtons() >> 4) & 1);
    buttons[7].Update((heldButtons() >> 3) & 1);
    buttons[8].Update((heldButtons() >> 2) & 1);
    buttons[9].Update((heldButtons() >> 0) & 1);
    buttons[10].Update((heldButtons() >> 1) & 1);
    buttons[11].Update((heldButtons() >> 16) & 1);
    buttons[12].Update((heldButtons() >> 17) & 1);
    buttons[13].Update((heldButtons() >> 18) & 1);
    buttons[14].Update((heldButtons() >> 19) & 1);
    buttons[15].Update((heldButtons() >> 20) & 1);
    buttons[16].Update((heldButtons() >> 21) & 1);
    buttons[17].Update((heldButtons() >> 22) & 1);
    buttons[18].Update((heldButtons() >> 23) & 1);
    WindowMgr::Update();
}
void StdWindowMgr::SetOrigin(s32 x, s32 y) {
    f32 view[3][4];
    f32 proj[4][4];

    setWindowOrtho(proj, x, y);
    GXSetProjection(proj, 1);
    lookAt(view);
    GXLoadPosMtxImm(view, 0);
    GXSetScissor(0, 0, 0x280, 0x1e0);
}
static inline const s32& max_(const s32& a, const s32& b) { return a < b ? b : a; }
static inline const s32& min_(const s32& a, const s32& b) { return b < a ? b : a; }

void StdWindowMgr::SetClip(s32 x0, s32 y0, s32 x1, s32 y1)
{
    x0 = max_(x0, -0x400);
    y0 = max_(y0, -0x400);
    x1 = min_(x1, 0x400);
    y1 = min_(y1, 0x400);
    GXSetScissor((u16)x0, (u16)y0, (u16)(x1 - x0), (u16)(y1 - y0));
}
