#include "types.h"
#include "msl/ansi_files.h"
#include "msl/float.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "msl/math.h"
#include "msl/string.h"
#include "game/heap.h"
#include "game/a2d_entry.h"
/* the characters a voicing mark changes, and what they become, index by index (either way round) */
typedef struct CharPair { char* plain; char* marked; } CharPair;
extern "C" { extern CharPair var_widgetEntryDakutenPair, var_widgetEntryHandakutenPair; extern u16 var_widgetEntryDakutenKey[2], var_widgetEntryHandakutenKey[2]; extern Ent var_widgetEntryKeyPages[3]; void WidgetEntry_Entry_InputChar(WidgetEntry::Entry* e, u16 ch); void WidgetEntry_Entry_DeleteLast(WidgetEntry::Entry* e); }
WidgetEntry::WidgetEntry(Ent* tabs, s32 n) : table(&entry, tabs, n), entry(table.text)
{
    table.SetParent(this);
    entry.SetParent(this);
    entry.CalcSize();
}
WidgetEntry::Entry::Entry(char* b) : WidgetLabel(""), text(b), label(b), beam("beam") {
    blinkFrame = 0;
    label.SetParent(this);
    tex.set("carve_white");
}
WidgetEntry::Table::Table(Entry* owner, Ent* e, u32 n) : ok("Ok", 0), cancel("Cancel", 0), ents(e), arrow("arrow_u"), tab(0), col(0), row(0), arrowX(0.0f), arrowY(0.0f), entry(owner)
{
    u32 i;
    rows.reserve(n + 2);
    for (i = 0; i < n; i++) {
        rows.push_back(new WidgetButtonLabel(ents[i].name, 0));
        rows.data[i]->SetParent(this);
    }
    rows.push_back(&cancel);
    rows.push_back(&ok);
    ok.SetParent(this);
    cancel.SetParent(this);
    tex.set("carve");
    setSize(0x1a0, 0xd0);
    text[0] = 0;
    saved[0] = 0;
}
WidgetEntry::Table::~Table() { for (u32 i = 0; i < rows.size - 2; i++) delete rows.data[i]; }
static inline void setSel(WidgetButtonLabel* w, bool b)
{
    w->on = b;
    w->tex.set(w->on ? "button_on" : "button_off");
}

static inline s32 sheetTop(WidgetButtonLabel* w) { if (w->sheet) return w->sheet->GetTop(); return 0; }
static inline s32 sheetBottom(WidgetButtonLabel* w) { if (w->sheet) return w->sheet->GetBottom(); return 0; }
static inline s32 sheetLeft(WidgetButtonLabel* w) { if (w->sheet) return w->sheet->GetLeft(); return 0; }
static inline s32 sheetRight(WidgetButtonLabel* w) { if (w->sheet) return w->sheet->GetRight(); return 0; }

static inline s32 g10_td1i(WidgetButtonLabel* w) { return w->sheet->GetBottom(); }
static inline s32 g10_td1(WidgetButtonLabel* w) { if (w->sheet) return g10_td1i(w); return 0; }

static inline void placeNext(WidgetEntry::Table* self, WidgetButtonLabel* p, WidgetButtonLabel* c, u32 i, u32 j)
{
    s32 a;
    s32 b;
    s32 w;

    a = sheetRight(p);
    b = sheetLeft(p);
    c->x = p->w + b + a + p->x;
    c = self->rows.data[i];
    p = self->rows.data[j];
    a = sheetBottom(c);
    b = sheetTop(c);
    w = c->h + b + a;
    a = g10_td1(p);
    b = sheetTop(p);
    c->y = p->y + (s32)(p->h + b + a - w) / 2;
}

static inline WidgetButtonLabel* __ir1(WidgetButtonLabel* v) { return v; }
static inline void layoutEntry(WidgetEntry::Table* self, WidgetButtonLabel* p, WidgetButtonLabel* c, u32 i, u32 j)
{
    placeNext(self, p, c, i, j);
}
void WidgetEntry::Table::CalcSize()
{
    WidgetButtonLabel* p;
    u32 i;
    u32 j;
    s32 a;
    s32 b;
    s32 w;

    p = this->rows.data[0];
    a = sheetBottom(p);
    b = sheetTop(p);
    this->rows.data[0]->y = this->h - (p->h + b + a);
    setSel(this->rows.data[0], 1);
    for (i = 1; i < this->rows.size - 2; i++) {
        setSel(this->rows.data[i], 0);
        j = i - 1;
        p = __ir1(this->rows.data[j]);
        layoutEntry(this, p, this->rows.data[i], i, j);
    }
    a = sheetBottom(&this->ok);
    b = sheetTop(&this->ok);
    w = this->h - (this->ok.h + b + a);
    a = sheetRight(&this->ok);
    b = sheetLeft(&this->ok);
    this->ok.x = this->w - (this->ok.w + b + a);
    this->ok.y = w;
    a = sheetRight(&this->cancel);
    b = sheetLeft(&this->cancel);
    this->cancel.x = this->ok.x - (this->cancel.w + b + a);
    a = sheetBottom(&this->cancel);
    b = sheetTop(&this->cancel);
    w = this->cancel.h + b + a;
    a = sheetBottom(&this->ok);
    b = sheetTop(&this->ok);
    this->cancel.y = this->ok.y + (s32)(this->ok.h + b + a - w) / 2;
    setSel(&this->ok, 0);
    setSel(&this->cancel, 0);
    this->tab = 0;
    this->row = 0;
    this->col = 0;
    this->arrowY = 0.0f;
    this->arrowX = 0.0f;
    strcpy(this->text, this->saved);
}
static inline u32 boxLeft(WidgetButtonLabel* b) { return b->sheet ? b->sheet->GetRight() : 0; }
static inline u32 boxRight(WidgetButtonLabel* b) { return b->sheet ? b->sheet->GetLeft() : 0; }
static inline u32 boxTop(WidgetButtonLabel* b) { return b->sheet ? b->sheet->GetBottom() : 0; }
static inline u32 boxBottom(WidgetButtonLabel* b) { return b->sheet ? b->sheet->GetTop() : 0; }

static inline f32 approach(f32 cur, f32 dst) { return 0.5f * (dst - cur) + cur; }

/* the label's small font: a plain static helper, compiled (0.75f pooled) here, inlined into
 * WidgetEntryBasicFolder::WidgetEntryBasicFolder and dead-stripped by the linker */
static void setSmallFont(WidgetLabel* l) { l->font.scale = 0.75f; }

static inline f32 __aw1(f32 v) { return v; }
void WidgetEntry::Table::Update(Window* owner, s32, s32)
{
    WinStdBase* pad = dynamic_cast<WinStdBase*>(owner);
    f32 best;
    u32 sel;
    u32 ia;
    WidgetButtonLabel* ba;
    u32 la;
    
    f32 d;
    WidgetButtonLabel* bb;
    u32 lb;
    u32 rb;
    WidgetButtonLabel* bc;
    u32 t;
    
    WidgetButtonLabel* bd;
    u32 lc;
    u32 rc;

    if (this->row != 5) {
        if (pad->IsButtonTriggered(0)) {
            WidgetEntry_Entry_InputChar(this->entry, this->ents[this->tab].chars[this->col + this->row * 13]);
        } else if (pad->IsButtonTriggered(1)) {
            WidgetEntry_Entry_DeleteLast(this->entry);
        }
        if (pad->IsButtonRepeated(0xb)) {
            if (this->row > 0) {
                this->row--;
            }
        }
        if (pad->IsButtonRepeated(0xc)) {
            if (this->row < 5) {
                this->row++;
            }
        }
        if (pad->IsButtonRepeated(0xd)) {
            this->col--;
        }
        if (pad->IsButtonRepeated(0xe)) {
            this->col++;
        }
        this->col = (this->col + 13) % 13;
        if (this->row == 5) {
            best = FLT_MAX;
            for (ia = 0; ia < this->rows.size; ia++) {
                ba = __ir1(this->rows.data[ia]);
                la = boxLeft(ba);
                
                d = __fabs((f32)(ba->w + (boxRight(ba)) + la + this->rows.data[ia]->x - (this->col << 5) - 0x10));
                if (d < best) {
                    best = d;
                    sel = ia;
                }
            }
            this->col = sel;
            return;
        }
        this->arrowX += 0.5f * ((f32)((this->col << 5) + 0x10) - this->arrowX);
        this->arrowY += 0.5f * ((f32)((this->row << 5) + 0x1c) - this->arrowY);
        return;
    }

    if (pad->IsButtonTriggered(1)) {
        WidgetEntry_Entry_DeleteLast(this->entry);
    }
    if (pad->IsButtonTriggered(0xb)) {
        this->row--;
    }
    if (pad->IsButtonTriggered(0xd)) {
        this->col--;
    }
    if (pad->IsButtonTriggered(0xe)) {
        this->col++;
    }
    this->col = (this->col + this->rows.size) % this->rows.size;
    {
        bb = this->rows.data[this->col];
        lb = boxLeft(bb);
        rb = boxRight(bb);
        this->arrowX = approach(this->arrowX,__aw1( 0.5f * (f32)(bb->w + rb + lb) + (f32)this->rows.data[this->col]->x));
    }
    {
        bc = this->rows.data[this->col];
        t = boxTop(bc);
        
        this->arrowY += 0.5f * ((f32)(bc->h + (boxBottom(bc)) + t + this->rows.data[this->col]->y) - this->arrowY);
    }
    if (this->row != 5) {
        bd = this->rows.data[this->col];
        lc = boxLeft(bd);
        rc = boxRight(bd);
        { f32 k = 0.03125f; f32 v = 0.5f * (f32)(bd->w + rc + lc) + (f32)this->rows.data[this->col]->x; this->col = v * k; }
        return;
    }
    if (this->col == this->rows.size - 1) {
        if (pad->IsButtonTriggered(0)) {
            strcpy(this->saved, this->text);
            setSel(&this->ok, 1);
            owner->Close();
        }
    } else if (this->col == this->rows.size - 2) {
        if (pad->IsButtonTriggered(0)) {
            setSel(&this->cancel, 1);
            owner->Close();
        }
    } else if (pad->IsButtonTriggered(0)) {
        for (ia = 0; ia < this->rows.size; ia++) {
            setSel(this->rows.data[ia], ia == this->col);
        }
        this->tab = this->col;
    }
}
void WidgetEntry::Table::Draw(WindowMgr* mgr) const
{
    WinFontHandle font;
    u32 i;
    u32 j;
    font.SetupTev();
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 0xd; j++) {
            u16 ch = this->ents[this->tab].chars[i * 0xd + j];
            font.DrawChar(j * 0x20 + (0x20 - font.GetCharWidth(ch)) / 2, i * 0x20, ch);
        }
    }
}
extern "C" void WidgetEntry_Entry_InputChar(WidgetEntry::Entry* e, u16 ch)
{
    CharPair* p = 0;
    u32 len;
    char* f1;
    char* f2;
    u16 idx;

    len = strlen(e->text);
    if (len >= 0x10) {
        return;
    }
    if (ch == var_widgetEntryDakutenKey[0]) {
        p = &var_widgetEntryDakutenPair;
    } else if (ch == var_widgetEntryHandakutenKey[0]) {
        p = &var_widgetEntryHandakutenPair;
    }
    if (p != 0) {
        f1 = strstr(p->plain, &e->text[len - 2]);
        f2 = strstr(p->marked, &e->text[len - 2]);
        if (f1 != 0) {
            idx = (u32)(f1 - p->plain) / 2;
            *(u16*)(&e->text[len - 2]) = ((u16*)p->marked)[idx];
        } else if (f2 != 0) {
            idx = (u32)(f2 - p->marked) / 2;
            *(u16*)(&e->text[len - 2]) = ((u16*)p->plain)[idx];
        }
    } else {
        *(u16*)(e->text + len) = ch;
        (e->text + len)[2] = 0;
    }
}
extern "C" void WidgetEntry_Entry_DeleteLast(WidgetEntry::Entry* e)
{
    if (e->text[0] != 0) {
        s32 n = strlen(e->text);
        e->text[n - 1] = 0;
        e->text[n - 2] = 0;
    }
}
WidgetEntryBasicFolder::WidgetEntryBasicFolder(char* text) : WidgetFolder(text, 0), value("")
{
    content = &entry;
    tag.content = content;
    value.tex.set("carve_white");
    setSmallFont(&value);
    value.SetParent(this);
    tag.closable = 0;
}
WidgetEntryBasic::WidgetEntryBasic() : WidgetEntry(var_widgetEntryKeyPages, 3) {}
void WidgetEntryBasicFolder::CalcSize()
{
    value.fitOuter(0x90, 0x18);
    value.x = label.outerW() + 4;
    s32 t = label.outerH();
    s32 u = value.outerW();
    setSize(label.outerW() + 4 + u, t);
}
void WidgetEntryBasicFolder::Draw(WindowMgr* mgr) const {}
void WidgetEntryBasicFolder::Update(Window*, s32, s32) { value.text = entry.table.saved; }
void WidgetEntry::Table::DrawOverlay(WindowMgr* mgr) { s32 y = arrowY; s32 x = arrowX; arrow.Draw(x, y, x, y); }
extern "C" {
CharPair var_widgetEntryDakutenPair = {
    "かきくけこさしすせそたちつてとはひふへほぱぴぷぺぽカキクケコサシスセソタチツテトハヒフヘホパピプペポ",
    "がぎぐげござじずぜぞだぢづでどばびぶべぼばびぶべぼガギグゲゴザジズゼゾダヂヅデドバビブベボバビブベボ",
};
CharPair var_widgetEntryHandakutenPair = {
    "はひふへほハヒフヘホばびぶべぼバビブベボ",
    "ぱぴぷぺぽパピプペポぱぴぷぺぽパピプペポ",
};
u16 var_widgetEntryDakutenKey[2] = { 0x814A, 0 };       /* ゛ */
u16 var_widgetEntryHandakutenKey[2] = { 0x814B, 0 };    /* ゜ */

/* the keys of the three character tabs, as 2-byte characters: five rows of 13 */
u16 var_widgetEntryHiraganaKeys[66] = {
    0x82A0, 0x82A9, 0x82B3, 0x82BD, 0x82C8, 0x82CD, 0x82DC, 0x82E2, 0x82E7, 0x82ED, 0x829F, 0x82E1, 0x8140, /* あかさたなはまやらわぁゃ */
    0x82A2, 0x82AB, 0x82B5, 0x82BF, 0x82C9, 0x82D0, 0x82DD, 0x82EE, 0x82E8, 0x8140, 0x82A1, 0x82C1, 0x8140, /* いきしちにひみゐり　ぃっ */
    0x82A4, 0x82AD, 0x82B7, 0x82C2, 0x82CA, 0x82D3, 0x82DE, 0x82E4, 0x82E9, 0x82F1, 0x82A3, 0x82E3, 0x8140, /* うくすつぬふむゆるんぅゅ */
    0x82A6, 0x82AF, 0x82B9, 0x82C4, 0x82CB, 0x82D6, 0x82DF, 0x82EF, 0x82EA, 0x815B, 0x82A5, 0x8140, 0x814A, /* えけせてねへめゑれーぇ　゛ */
    0x82A8, 0x82B1, 0x82BB, 0x82C6, 0x82CC, 0x82D9, 0x82E0, 0x82E6, 0x82EB, 0x82F0, 0x82A7, 0x82E5, 0x814B, /* おこそとのほもよろをぉょ゜ */
    0,
};
u16 var_widgetEntryKatakanaKeys[66] = {
    0x8341, 0x834A, 0x8354, 0x835E, 0x8369, 0x836E, 0x837D, 0x8384, 0x8389, 0x838F, 0x8340, 0x8383, 0x8140, /* アカサタナハマヤラワァャ */
    0x8343, 0x834C, 0x8356, 0x8360, 0x836A, 0x8371, 0x837E, 0x8390, 0x838A, 0x8140, 0x8342, 0x8362, 0x8140, /* イキシチニヒミヰリ　ィッ */
    0x8345, 0x834E, 0x8358, 0x8363, 0x836B, 0x8374, 0x8380, 0x8386, 0x838B, 0x8393, 0x8344, 0x8385, 0x8140, /* ウクスツヌフムユルンゥュ */
    0x8347, 0x8350, 0x835A, 0x8365, 0x836C, 0x8377, 0x8381, 0x8391, 0x838C, 0x815B, 0x8346, 0x8395, 0x814A, /* エケセテネヘメヱレーェヵ゛ */
    0x8349, 0x8352, 0x835C, 0x8367, 0x836D, 0x837A, 0x8382, 0x8388, 0x838D, 0x8392, 0x8348, 0x8387, 0x814B, /* オコソトノホモヨロヲォョ゜ */
    0,
};
u16 var_widgetEntryAlnumKeys[66] = {
    0x824F, 0x8250, 0x8251, 0x8252, 0x8253, 0x8254, 0x8255, 0x8256, 0x8257, 0x8258, 0x8144, 0x8140, 0x8140, /* ０１２３４５６７８９． */
    0x8260, 0x8261, 0x8262, 0x8263, 0x8264, 0x8265, 0x8266, 0x8267, 0x8268, 0x8269, 0x826A, 0x826B, 0x826C, /* ＡＢＣＤＥＦＧＨＩＪＫＬＭ */
    0x826D, 0x826E, 0x826F, 0x8270, 0x8271, 0x8272, 0x8273, 0x8274, 0x8275, 0x8276, 0x8277, 0x8278, 0x8279, /* ＮＯＰＱＲＳＴＵＶＷＸＹＺ */
    0x8281, 0x8282, 0x8283, 0x8284, 0x8285, 0x8286, 0x8287, 0x8288, 0x8289, 0x828A, 0x828B, 0x828C, 0x828D, /* ａｂｃｄｅｆｇｈｉｊｋｌｍ */
    0x828E, 0x828F, 0x8290, 0x8291, 0x8292, 0x8293, 0x8294, 0x8295, 0x8296, 0x8297, 0x8298, 0x8299, 0x829A, /* ｎｏｐｑｒｓｔｕｖｗｘｙｚ */
    0,
};
Ent var_widgetEntryKeyPages[3] = {
    { "ひら", var_widgetEntryHiraganaKeys },
    { "カナ", var_widgetEntryKatakanaKeys },
    { "英数", var_widgetEntryAlnumKeys },
};
}
