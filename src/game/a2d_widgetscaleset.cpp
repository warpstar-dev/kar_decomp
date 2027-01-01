#include "types.h"
#include "msl/math.h"
#include "msl/stdio.h"
#include "game/heap.h"
#include "game/a2d_window.h"
#include "msl/math_inline.h"
/* the records of FL_Tree<Widget> and Widget stand ahead of the strings of this file: a helper with a cast of both, that nothing here expands */
inline bool IsSameWidget(FL_Tree<Widget>* node, Widget* widget) { return dynamic_cast<void*>(node) == dynamic_cast<void*>(widget); }
inline f32 fabsf_(f32 x) { return (f32)fabs(x); }
inline u32 numDigits(f32 v) { return (0.0f != v ? (u32)(f32)log10(fabsf_(v)) : 0) + (v < 0.0f ? 2 : 1); }
inline const u32& umax(const u32& a, const u32& b) { return (a < b) ? b : a; }
WidgetNumber::WidgetNumber(f32 x, f32 y, int k)
{
    value = 0.0f;
    u32 dx = numDigits(x);
    u32 dy = numDigits(y);
    digits = umax(dx, dy);
    decimals = k;
}
void WidgetNumber::Draw(WindowMgr* mgr) const
{
    char buf1[0xC];
    char buf2[0x10];
    u16 a = decimals;
    u16 b = digits;
    sprintf(buf1, "%%%d.%df", b + a + !!a, a);
    sprintf(buf2, buf1, value);
    FontLayout obj;
    FontLayout_Print(&obj, &font, buf2);
}
void WidgetScalePlain::Setup(s32 arg, f32 min, f32 max)
{
    editor = kar::auto_ptr<Sub>(new Sub(arg, target ? target : &init, min, max));
    box.content = editor.get();
    box.closable = 1;
    tex.set("carve_white");
    font.scale = 0.75f;
}
WidgetScalePlain::Sub::Sub(int decimals, f32* target, f32 min, f32 max)
    : WidgetNumber(min, max, decimals), target(target), min(min), max(max), digit(0), arrow("arrow_u")
{
    tex.set("carve_white");
    value = *target;
}
void WidgetScalePlain::Sub::Update(Window* obj, s32, s32)
{
    WinStdBase* p = dynamic_cast<WinStdBase*>(obj);
    if (p->IsButtonRepeated(0xD)) {
        s32 v = digit;
        if (v < digits - 1) {
            digit = v + 1;
        }
    }
    if (p->IsButtonRepeated(0xE)) {
        s32 v = digit;
        if (v > -decimals) {
            digit = v - 1;
        }
    }
    if (p->IsButtonRepeated(0xB)) {
        value += (f32) pow(10.0, (f32) digit);
    }
    if (p->IsButtonRepeated(0xC)) {
        value -= (f32) pow(10.0, (f32) digit);
    }
    value = *(value < min ? &min : &value);
    value = *(max < value ? &max : &value);
    if (p->IsButtonTriggered(0)) {
        f32 v = value;
        *target = v;
        obj->Close();
    }
}
void WidgetScalePlain::Sub::DrawOverlay(WindowMgr* mgr)
{
    s32 n;
    s32 r4;
    s32 t5;

    mgr->setClip(0, 0, 0x280, 0x1e0);
    n = digit;
    {
        f32 cv = (f32) (s32) (((s32) digits - n - 1) * 0xe);
        r4 = (s32) (cv * font.scale) + 7;
    }
    if (n < 0) {
        r4 = (s32) (14.0f * font.scale + (f32) r4);
    }
    t5 = h + 0xc;
    arrow.Draw(r4, t5, r4, t5);
}
void WidgetScale::CalcSize()
{
    plain.x = label.outerW() + 4;
    plain.y = (s32)(label.outerH() - plain.outerH()) / 2;
    s32 hh = label.outerH();
    s32 ww = plain.outerW();
    setSize(label.outerW() + 4 + ww, hh);
}
WidgetScaleSet::WidgetScaleSet(char* text, s32 k, u32 cnt, f32 x, f32 y) : cursorIndex(0), cursor("cursor"), label(text), list("window_s")
{
    rows.reserve(cnt);
    for (u32 i = 0; i < cnt; i++) {
        rows.push_back(new WidgetScalePlain(k, x, y));
        rows.data[i]->tex.set("carve_white");
        rows.data[i]->font.scale = 0.75f;
        rows.data[i]->SetParent(this);
    }
    label.SetParent(this);
    editor = kar::auto_ptr<Sub>(new Sub(k, x, y));
    list.content = editor.get();
}
WidgetScalePlain::WidgetScalePlain(s32 b, f32 fa, f32 fb) : WidgetNumber(fa, fb, b), target(0), init(0.0f), box("window_s")
{
    Setup(b, fa, fb);
}
void WidgetScaleSet::CalcSize()
{
    for (u32 i = 0; i < rows.size; i++) {
        rows.data[i]->x = label.outerW() + 4 + i * rows.data[i]->outerW();
        rows.data[i]->y = (s32)(label.outerH() - rows.data[i]->outerH()) / 2;
    }
    s32 hh = label.outerH();
    s32 ww = rows.data[0]->outerW();
    u32 n = rows.size;
    s32 lw = label.outerW() + 4;
    setSize(lw + ww * n, hh);
}
void WidgetScaleSet::Update(Window* arg1, s32, s32)
{
    WinStdBase* p = dynamic_cast<WinStdBase*>(arg1);
    if (p->IsButtonRepeated(0xD)) {
        u32 v = cursorIndex;
        if (v != 0) {
            cursorIndex = v - 1;
        }
    }
    if (p->IsButtonRepeated(0xE)) {
        u32 a = rows.size;
        u32 b = cursorIndex;
        if (b < a - 1) {
            cursorIndex = b + 1;
        }
    }
}
void WidgetScaleSet::DrawOverlay(WindowMgr* mgr)
{
    if (selected) {
        s32 h = cur().outerH();
        s32 y = cur().y;
        s32 w = cur().outerW();
        cursor.Draw(cur().x + 4, cur().y + 4, cur().x + w - 4, y + h - 4);
    }
}
WidgetScaleSet::Sub::Sub(s32 decimals, f32 min, f32 max)
    : WidgetNumber(min, max, decimals), min(min), max(max), digit(0), target(0), edit(0.0f), arrow("arrow_u")
{
    tex.set("carve_white");
}
void WidgetScaleSet::Sub::Update(Window* obj, s32, s32)
{
    WinStdBase* p = dynamic_cast<WinStdBase*>(obj);
    if (p->IsButtonRepeated(0xD)) {
        s32 v = digit;
        if (v < digits - 1) {
            digit = v + 1;
        }
    }
    if (p->IsButtonRepeated(0xE)) {
        s32 v = digit;
        if (v > -decimals) {
            digit = v - 1;
        }
    }
    if (p->IsButtonRepeated(0xB)) {
        edit += (f32) pow(10.0, (f32) digit);
    }
    if (p->IsButtonRepeated(0xC)) {
        edit -= (f32) pow(10.0, (f32) digit);
    }
    edit = *(edit < min ? &min : &edit);
    edit = *(max < edit ? &max : &edit);
    value = edit;
    if (p->IsButtonTriggered(0)) {
        *target = edit;
        obj->Close();
    }
}
void WidgetScaleSet::Sub::DrawOverlay(WindowMgr* mgr)
{
    s32 n;
    s32 r4;
    s32 t5;

    mgr->setClip(0, 0, 0x280, 0x1e0);
    n = digit;
    {
        f32 cv = (f32) (s32) (((s32) digits - n - 1) * 0xe);
        r4 = (s32) (cv * font.scale) + 7;
    }
    if (n < 0) {
        r4 = (s32) (14.0f * font.scale + (f32) r4);
    }
    t5 = h + 0xc;
    arrow.Draw(r4, t5, r4, t5);
}
