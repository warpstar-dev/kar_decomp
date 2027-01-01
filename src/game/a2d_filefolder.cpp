#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "msl/string.h"
#include "dolphin/card.h"
#include "game/heap.h"
#include "game/fl_card.h"
#include "game/a2d_filefolder.h"
#include "game/a2d_tuningdb.h"
inline TuningDB* GetTuningDB() { return dynamic_cast<TuningDB*>(Singleton<TuningDB>::instance); }
#include "game/kar_vector.h"
extern "C" { extern u8 var_cardWorkArea[]; Vector<char*> TuningDB_GetNames(TuningDB*); }
static inline FL_Tree<Widget>* rowsOf(WidgetMenuFolder* f) { return &f->box.container; }
static inline u8& flagOf(char* k) { return GetTuningDB()->map[k].load; }
void WidgetFileFolder::FileMenu::Activate(Window* win, s32 x, s32 y)
{
    HeapGuard bg;
    FL_Card g;
    s32 b;
    s32 a;
    CARDStat st;
    u32 i;
    s32 r;

    while (CARDProbeEx(0, &a, &b) == -1) {
    }
    while (SkipAddress_58[0] != 0) {
    }
    SkipAddress_58[0] = 1;
    CARDMountAsync(0, var_cardWorkArea, FL_Card_OnDetached, FL_Card_OnMounted);
    while (CARDGetResultCode(0) == -1) {
    }
    while (SkipAddress_58[0] != 0) {
    }
    for (i = 0; i < 0x7f; i++) {
        while (SkipAddress_58[0] != 0) {
        }
        CARDGetStatus(0, i, &st);
        while ((r = CARDGetResultCode(0)) == -1) {
        }
        if (r == 0 && (s32)memcmp(st.gameName, "RELS", 4) == 0 &&
            (s32)memcmp(st.company, "AB", 2) == 0) {
            CreateFileName(&st)->SetParent(rowsOf(this));
        }
    }
    while (SkipAddress_58[0] != 0) {
    }
    CARDUnmount(0);
    WidgetFolder::Activate(win, x, y); /* FileMenu : WidgetMenuFolder : WidgetFolder */
}
void WidgetFileFolder::FileMenu::OnWindowClose(Window* window)
{
    Widget* node = ((WinStdBase*)window)->content->GetFirstChild()->GetFirstChild();
    while (node != 0) {
        Widget* next = node->GetNext();
        delete node;
        node = next;
    }
}
void WidgetFileFolder::RemoveFileMenu::RemoveFileName::Activate(Window* win, s32, s32)
{
    FL_Card g;
    s32 b;
    s32 a;
    while (CARDProbeEx(0, &a, &b) == -1) {
    }
    while (SkipAddress_58[0] != 0) {
    }
    SkipAddress_58[0] = 1;
    CARDMountAsync(0, var_cardWorkArea, FL_Card_OnDetached, FL_Card_OnMounted);
    while (CARDGetResultCode(0) == -1) {
    }
    while (SkipAddress_58[0] != 0) {
    }
    SkipAddress_58[0] = 1;
    CARDDeleteAsync(0, name, FL_Card_OnDone);
    while (CARDGetResultCode(0) == -1) {
    }
    while (SkipAddress_58[0] != 0) {
    }
    CARDUnmount(0);
    win->Close();
}
WidgetFileFolder::SaveMenu::SaveMenu() : WidgetMenuFolder("セーブ"), entry("ファイル名"), label("セーブスタート", 0), timer(0)
{
    u32 i;
    strcpy(entry.entry.table.saved, "Ｄｅｆａｕｌｔ");
    entry.SetParent(&box.container);
    Vector<char*> list(TuningDB_GetNames(GetTuningDB()));
    buttons.reserve(list.size);
    label.SetParent(&box.container);
    (new WidgetMenuBox::Border("border0"))->SetParent(&box.container);
    for (i = 0; i < list.size; i++) {
        buttons.push_back(new WidgetButton(list.data[i], 0));
        if (flagOf(list.data[i])) { WidgetButtonPlain& p = buttons.data[i]->plain; p.on = 1; p.toggleSheet.set(p.on ? "toggle_on" : "toggle_off"); }
        buttons.data[i]->SetParent(&box.container);
    }
}
static inline void apply(WidgetButton* row)
{
    u8 on = row->plain.on;
    char* key = row->label.text;
    GetTuningDB()->map[key].load = on;
}
void WidgetFileFolder::SaveMenu::Update(Window*, s32, s32)
{
    u32 i;
    for (i = 0; i < buttons.size; i++) apply(buttons.data[i]);
    if (label.on) {
        if (timer++ == 10) {
            TuningDB_Save(GetTuningDB(), entry.entry.table.saved);
            timer = 0;
            label.setOn(0);
        }
    }
}
