#ifndef _GAME_FL_CARD_H_
#define _GAME_FL_CARD_H_

/*
 * the FL memory card session (0x803773C8-0x80377920; class names from the RTTI).
 *
 *   FL_Card         (__vt__7FL_Card 804F1318, no bases; dtor __dt__7FL_CardFv): opened on the stack around
 *                   a card job (TuningDB's load TuningDB_Load and save TuningDB_Save, Activate__Q216WidgetFileFolder8FileMenuFP6Windowll, Activate__Q316WidgetFileFolder14RemoveFileMenu14RemoveFileNameFP6Windowll). Its inline
 *                   ctor runs CARDInit, clears both slots' busy flags (SkipAddress_58[chan]: the card callbacks
 *                   FL_Card_OnMounted / FL_Card_OnDetached / FL_Card_OnDone clear them, the jobs spin on them) and publishes the
 *                   session in current__7FL_Card; the dtor clears that word. The vtable store sits on
 *                   its own level (FL_CardVt), as the ctor's `this` copy chain needs.
 *   FL_Card::File   (__vt__Q27FL_Card4File 804F130C, no bases; dtor __dt__Q27FL_Card4FileFv): one open
 *                   card file, CARDFileInfo plus the slot (-1 = not open; the dtor closes it otherwise).
 *
 * C++ only (game/a2d_base.h keeps a C view of FL_Card).
 */

#include "types.h"
#include "dolphin/card.h"

extern "C" {
extern volatile u8 SkipAddress_58[2];   /* per slot: a card call is pending */
/* the card callbacks (CARDCallback: channel, result) */
void FL_Card_OnDone(s32 chan, s32 result);
void FL_Card_OnMounted(s32 chan, s32 result);
void FL_Card_OnDetached(s32 chan, s32 result);
}

/* private and empty: gives the ctor the copy of `this` the game has (as SingletonBase, game/singleton.h). The name is ours. */
class FL_CardBase {
public:
    FL_CardBase() {}
    ~FL_CardBase() {}
};

class FL_Card : private FL_CardBase {
public:
    FL_Card()
    {
        CARDInit();
        SkipAddress_58[1] = 0;
        current = this;
        SkipAddress_58[0] = 0;
    }
    virtual ~FL_Card() { current = 0; }

    class File {
    public:
        File() : chan(-1) {}
        virtual ~File()
        {
            if (chan != -1) {
                CARDClose(&info);
            }
        }

        CARDFileInfo info;      /* 0x04 */
        s32 chan;               /* 0x18 -1 = not open */
    };

    static FL_Card* volatile current;   /* the open one */
};

#endif
