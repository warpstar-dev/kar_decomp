#ifndef _GAME_A2D_FONT_H_
#define _GAME_A2D_FONT_H_

/*
 * The a2d font handles, named from their CW RTTI descriptors:
 *   FontHandle                                    804BC430
 *   RomFont::Handle : FontHandle                  804F5078
 *   WinFontHandle : FontHandle, RomFont::Handle   804F5970  (0x10; a label widget's font, WidgetLabel +0x30)
 * Layout and ctors from the inlined ctor chains of the label / number widgets (WidgetLabel, WidgetNumber,
 * WidgetConstantCurveEdit, WidgetRumble, ...): RomFont::Handle starts white at scale 1.0, WinFontHandle then
 * turns it black. `scale` is the glyph scale (WidgetNumber's size slot: width = digits * 14 * scale; the curve
 * editors set 0.75 / 0.5).
 *
 * FontHandle and RomFont are also C views (the vtable word); everything else is C++. RomFont's ctor is
 * __ct__7RomFontFv.
 */

#include "types.h"
#include "dolphin/gxcolor.h"

#include "game/singleton.h"

class FontHandle {
public:
    virtual ~FontHandle() {}
    virtual u32 GetCharWidth(u16 code) const = 0;
    virtual u32 GetCharHeight(u16 code) const = 0;
    virtual void SetupTev() const = 0;
    virtual void End() const = 0;                               /* after a printed run */
    virtual void DrawChar(s32 x, s32 y, u16 code) const = 0;
    virtual char* ParseCommand(char* s) { return s; }           /* a '$' sequence: where the text goes on */
};

extern "C" struct OSFontHeader* RomFont_fontData;

struct RomFont : Singleton<RomFont> {
    class Handle;
    RomFont();
    ~RomFont() { ::operator delete(RomFont_fontData); }
};

inline void SetColor(GXColor* c, u8 r, u8 g, u8 b, u8 a)
{
    c->r = r;
    c->g = g;
    c->b = b;
    c->a = a;
}

class RomFont::Handle : public FontHandle {
public:
    void setColor(u8 r, u8 g, u8 b, u8 a) { SetColor(&color, r, g, b, a); }
    Handle()
    {
        setColor(0xff, 0xff, 0xff, 0xff);
        scale = 1.0f;
    }
    ~Handle() {}
    virtual u32 GetCharWidth(u16 code) const;
    virtual u32 GetCharHeight(u16 code) const;
    virtual void SetupTev() const;
    virtual void End() const {}
    virtual void DrawChar(s32 x, s32 y, u16 code) const;
    virtual void DrawGlyph(u32* unused, s32 x, s32 y, s32 s, s32 t) const;  /* the glyph's quad */

    GXColor color;  /* 0x04 */
    f32 scale;      /* 0x08 */
};

/* the black font of the labels and numbers */
struct WinFontHandle : RomFont::Handle {
    void setScale(f32 v) { scale = v; }
    void set(f32 sc);                   /* game/a2d_widgetgraph.h */
    void setStyle(s32 s) { style = s; }
    WinFontHandle()
    {
        setStyle(0);
        setColor(0, 0, 0, 0xff);
    }
    ~WinFontHandle() {}
    virtual char* ParseCommand(char* s);
    virtual void DrawGlyph(u32* unused, s32 x, s32 y, s32 u, s32 v) const;

    s32 style;      /* 0x0C glyph style bits: 1 drawn twice, the copy offset by scale; 2 skewed */
};

/* a box in font units: what a printed text takes, or where a layout may put it */
struct FontLayoutRect {
    s16 left, top, right, bottom;
    FontLayoutRect() {}
    FontLayoutRect(s32 l, s32 t, s32 r, s32 b)
    {
        left = l;
        top = t;
        right = r;
        bottom = b;
    }
};

/* where a text run goes: the print function asks for the place of every glyph and advances */
struct FontLayout {
    FontLayout();                           /* cursor 0, box 0, 0, 640, 480 */
    FontLayout(const FontLayoutRect& r);    /* cursor 0, box r */
    void setPos(s32 x_, s32 y_)
    {
        x = x_;
        y = y_;
    }
    virtual ~FontLayout() {}
    virtual void slot1() {}
    virtual void slot2() {}
    virtual void Place(s32 w, u32 h, s32* px, s32* py)
    {
        *px = x;
        *py = y;
    }
    virtual void Advance(s32 w, u32 h) { x += w; }
    virtual void Newline() { x = 0; }

    s32 x, y;                               /* 0x04 cursor */
    s16 left, top, right, bottom;           /* 0x0C box */
};

/* the text of a window: a new line starts below the tallest glyph of the last one */
struct WinFontLayout : FontLayout {
    WinFontLayout() : lineHeight(0) {}
    WinFontLayout(const FontLayoutRect& r) : FontLayout(r), lineHeight(0) {}
    ~WinFontLayout() {}
    static const u32& maxHeight(const u32& a, const u32& b) { return (a < b) ? b : a; }
    virtual void Advance(s32 w, u32 h)
    {
        x += w;
        lineHeight = maxHeight(h, lineHeight);
    }
    virtual void Newline()
    {
        x = 0;
        y += lineHeight;
        lineHeight = 0;
    }

    u32 lineHeight;                         /* 0x14 */
};

extern "C" {
/* the box the printed text takes */
void FontLayout_Measure(FontLayoutRect* out, FontLayout* self, FontHandle* font, char* s);
void FontLayout_Print(FontLayout* self, FontHandle* font, char* s);
/* the character at str to *out (two bytes of a Shift-JIS string); returns the next one */
char* FontLayout_GetChar(FontLayout* self, char* str, u16* out);
}

#endif
