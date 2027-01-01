#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "game/heap.h"
#include "game/a2d_menufolder.h"
WidgetButtonSet::WidgetButtonSet(char* text, u32 count) : cursor(0), label(text)
{
    label.SetParent(this);
    boxes.reserve(count);
    for (u32 i = 0; i < count; i++) {
        boxes.push_back(SheetTex());
        boxes.data[i].setName("toggle_off");
    }
    cursorSheet.set("cursor");
    CalcSize();
}
void WidgetButtonSet::CalcSize()
{
    s32 a, b, c, d, w, n;
    a = label.bottom();
    b = label.top();
    w = label.h + b + a;
    n = boxes.size;
    c = label.right();
    d = label.left();
    setSize(label.w + d + c + n * 0x1C, w);
}
void WidgetButtonSet::Update(Window* window, s32, s32)
{
    WinStdBase* win = dynamic_cast<WinStdBase*>(window);
    if (win->IsButtonRepeated(0xd)) {
        if (cursor != 0) cursor--;
    }
    if (win->IsButtonRepeated(0xe)) {
        if (cursor < boxes.size - 1) cursor++;
    }
}
void WidgetButtonSet::Draw(WindowMgr* mgr) const
{
    for (u32 i = 0; i < boxes.size; i++) {
        boxes.data[i].Draw(label.outerW() + 0x10 + (s32)i * 0x1C, (s32)label.outerH() / 2, label.outerW() + 0x10 + (s32)i * 0x1C, (s32)label.outerH() / 2);
    }
    if (selected) {
        cursorSheet.Draw(label.outerW() + cursor * 0x1C + 8, 4, cursor * 0x1C + label.outerW() + 0x18, label.outerH() - 4);
    }
}
