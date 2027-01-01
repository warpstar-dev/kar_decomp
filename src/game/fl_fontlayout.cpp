/* FontLayout (game/a2d_font.h): the text cursor in a rectangle: printing, measuring and stepping through a string */
#include "types.h"
#include "game/a2d_font.h"
#include "dolphin/os.h"
#include "game/heap.h"
#include "game/a2d_base.h"

FontLayout::FontLayout() : x(0), y(0), left(0), top(0), right(0x280), bottom(0x1E0) {}

FontLayout::FontLayout(const FontLayoutRect& r)
    : x(0), y(0), left(r.left), top(r.top), right(r.right), bottom(r.bottom) {}

extern "C" void FontLayout_Print(FontLayout* self, FontHandle* font, char* s)
{
    s32 x;
    s32 y;
    u16 ch;
    s32 a;
    u32 b;

    font->SetupTev();
    while (*s != 0) {
        if (*s != '\n') {
            if (*s == '$' && *++s != '$') {
                s = font->ParseCommand(s);
            } else {
                s = FontLayout_GetChar(self, s, &ch);
                a = font->GetCharWidth(ch);
                b = font->GetCharHeight(ch);
                self->Place(a, b, &x, &y);
                font->DrawChar(x, y, ch);
                self->Advance(a, b);
            }
        } else {
            self->Newline();
            s++;
        }
    }
    font->End();
}

static inline const s16& smin(const s16& a, const s16& b) { return b < a ? b : a; }
static inline const s16& smax(const s16& a, const s16& b) { return a < b ? b : a; }

/* the box FontLayout_Print would print `s` in: the same walk through the layout, without drawing. Behind a "$" its test is the other way round: "$$" goes to ParseCommand, a command is measured as text */
extern "C" void FontLayout_Measure(FontLayoutRect* out, FontLayout* self, FontHandle* font, char* s)
{
    s32 x;
    s32 y;
    u16 ch;
    s32 a;
    u32 b;
    FontLayoutRect r;
    FontLayoutRect g;

    r.left = 640;
    r.top = 480;
    r.right = 0;
    r.bottom = 0;
    while (*s != 0) {
        if (*s != '\n') {
            if (*s == '$' && *++s == '$') {
                s = font->ParseCommand(s);
            } else {
                s = FontLayout_GetChar(self, s, &ch);
                a = font->GetCharWidth(ch);
                b = font->GetCharHeight(ch);
                self->Place(a, b, &x, &y);
                g = FontLayoutRect(x, y, x + font->GetCharWidth(ch), y + font->GetCharHeight(ch));
                {
                    s16 nb = smax(r.bottom, g.bottom);
                    s16 nr = smax(r.right, g.right);
                    s16 nt = smin(r.top, g.top);
                    r.left = smin(r.left, g.left);
                    r.top = nt;
                    r.right = nr;
                    r.bottom = nb;
                }
                self->Advance(a, b);
            }
        } else {
            self->Newline();
            s++;
        }
    }
    *out = r;
}

static inline u8 IsSjisLead(char ch)
{
    u8 lead = 0;
    u8 c = ch;
    if ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF)) {
        lead = 1;
    }
    return lead;
}

inline u16 MString::get() { return FL_GetFontCode(*this, 0); }
inline void MString::next() { u8 c = *p; p += IsSjisLead(c) ? 2 : 1; }

extern "C" char* FontLayout_GetChar(FontLayout* self, char* str, u16* out)
{
    if (OSGetFontEncode() == 1) {
        MString it(str);
        *out = it.get();
        it.next();
        str = it.p;
    } else {
        *out = *(u8*)str++;
    }
    return str;
}
