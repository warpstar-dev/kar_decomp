#ifndef _GAME_A2D_ENTRY_H_
#define _GAME_A2D_ENTRY_H_

/* WidgetEntry : WidgetSheet: the name entry: a grid of characters and the text typed with it. WidgetEntryBasic is the one with
 * the game's characters, WidgetEntryBasicFolder the folder that opens it. */

#include "game/a2d_menufolder.h"

/* one tab of the character grid */
struct Ent {
    char* name;                             /* the label of its button */
    u16* chars;                             /* 5 rows of 13 */
};

struct WidgetEntry : WidgetSheet {
    struct Entry;
    struct Table : WidgetSheet {
        Table(Entry* entry, Ent* ents, u32 n);
        ~Table();
        virtual void CalcSize();
        virtual void Update(Window* window, s32 x, s32 y);
        virtual void Draw(WindowMgr* mgr) const;
        virtual void DrawOverlay(WindowMgr* mgr);

        Vector<WidgetButtonLabel*> rows;    /* 0x30 a label per tab, then &cancel, &ok */
        WidgetButtonLabel ok, cancel;       /* 0x3C */
        Ent* ents;                          /* 0xDC */
        SheetTex arrow;                     /* 0xE0 "arrow_u" */
        s16 tab;                            /* 0xE8 the tab whose characters are shown */
        s16 col, row;                       /* 0xEA the cursor; row 5 is the button row */
        f32 arrowX, arrowY;                 /* 0xF0 eased to the cursor */
        Entry* entry;                       /* 0xF8 */
        char text[0x12];                    /* 0xFC the text being entered; `entry` shows it */
        char saved[0x12];                   /* 0x10E the accepted text: "Ok" copies text here, opening the widget copies it back */
    };

    struct Entry : WidgetLabel {
        Entry(char* text);
        ~Entry() {}
        virtual void CalcSize() { setSize(0xC0, 0x18); }
        virtual void Update(Window* window, s32 x, s32 y)
        {
            label.CalcSize();
            blinkFrame++;
        }
        virtual void Draw(WindowMgr* mgr) const
        {
            if ((blinkFrame >> 4) & 1) {
                s32 hh = h;
                s32 ww = label.outerW();
                beam.Draw(label.outerW(), 0, ww, hh);
            }
        }

        char* text;                         /* 0x44 the Table's text */
        WidgetLabel label;                  /* 0x48 shows it */
        SheetTex beam;                      /* 0x8C the text cursor, shown every other 16 frames */
        s32 blinkFrame;                     /* 0x94 */
    };
    WidgetEntry(Ent* tabs, s32 n);
    ~WidgetEntry() {}
    virtual void CalcSize()
    {
        entry.y = table.outerH() + table.y;
        setSize(table.outerW(), table.outerH() + entry.outerH());
    }

    Table table;                            /* 0x030 */
    Entry entry;                            /* 0x150 */
};

struct WidgetEntryBasic : WidgetEntry {
    WidgetEntryBasic();
    ~WidgetEntryBasic() {}
};

struct WidgetEntryBasicFolder : WidgetFolder {
    WidgetEntryBasicFolder(char* name);
    ~WidgetEntryBasicFolder() {}
    virtual void CalcSize();
    virtual void Draw(WindowMgr* mgr) const;
    virtual void Update(Window* window, s32 x, s32 y);

    WidgetLabel value;                      /* 0x118 the entered text beside the title */
    WidgetEntryBasic entry;                 /* 0x15C the tag's content */
};

extern "C" {
void WidgetEntry_Entry_InputChar(WidgetEntry::Entry* e, u16 ch);
void WidgetEntry_Entry_DeleteLast(WidgetEntry::Entry* e);
}

#endif
