#include "types.h"
#include "game/gmglobal.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/gmscene.h"
#include "game/lbaudio.h"
#include "game/gmviconfigure.h"

s32 gmIsProgressiveAsking(void) {
    return gmGetGlobalP()->progressive_state == 0;
}

void Progressive_MinorLoad(void) {
    GmGlobal* g = gmGetGlobalP();
    g->progressive_input_delay = 0x1E;
    g->progressive_cursor = 0;
    g->progressive_state = 0;
    g->progressive_choice = 2;
    g->progressive_timer = 0;
    mnInitProgressive();
    mnCreateProgressive();
    mnInitProgressiveSis();
    fn_mnclearchecker_CreateProgressiveTextWindows();
}

void Progressive_MinorExit(void) {
    mnExitProgressive();
}

static inline void setState(s8 progressive_state) {
    GmGlobal* p = gmGetGlobalP();
    p->progressive_state = progressive_state;
}

void Progressive_MinorThink(void) {
    GmGlobal* g;
    u64 held;
    u64 trig;
    u16 t;

    switch (gmGetGlobalP()->progressive_state) {
    case 0:
        g = gmGetGlobalP();
        if (gmIsBeforeMinorFrame(g->progressive_input_delay) != 1) {
            held = Pad_GetRepeat(0x14);
            trig = Pad_GetDown(0x14);
            if (g->progressive_cursor != 2 && (held & 0xC0003)) {
                g->progressive_timer = 0;
                lbaudio_PlayCursorSFX();
                if (!g->progressive_cursor) {
                    g->progressive_cursor = 1;
                } else {
                    g->progressive_cursor = 0;
                }
            }
            g->progressive_choice = 2;
            if (trig & 0x100) {
                lbaudio_PlayKetteiSFX();
                if (g->progressive_cursor == 1) {
                    g->progressive_choice = 1;
                } else {
                    g->progressive_choice = 0;
                }
            }
        }
        g = gmGetGlobalP();
        if (!g->progressive_state) {
            g->progressive_timer++;
            if (g->progressive_timer == 600) {
                if (g->progressive_cursor == 1) {
                    g->progressive_choice = 1;
                } else {
                    g->progressive_choice = 0;
                }
            }
        }
        {
            s8 b = gmGetGlobalP()->progressive_choice;
            if (!b) {
                setState(1);
            } else if (b == 1) {
                OSSetProgressiveMode(0);
                setState(4);
            }
        }
        break;
    case 1:
        g = gmGetGlobalP();
        gmSetViConfigure(2);
        OSSetProgressiveMode(1);
        g->progressive_timer = 0;
        setState(2);
        break;
    case 2:
        g = gmGetGlobalP();
        if (g->progressive_timer++ == 150) {
            setState(3);
        }
        break;
    case 3:
    case 4:
        if (Pad_GetDown(0x14) & 0x100) {
            lbaudio_PlayKetteiSFX();
            gmExitMinor();
            gmExitMajor();
        }
        break;
    }
    g = gmGetGlobalP();
    mnEnableDraw();
    switch (g->progressive_state) {
    case 0:
        if (!g->progressive_cursor) {
            mnProgressiveSelectYes();
        } else {
            mnProgressiveSelectNo();
        }
        break;
    case 1:
    case 2:
        mnDisableDraw();
        fn_mnclearchecker_DestroyProgressiveTextWindows();
        break;
    case 3:
        mnProgressiveShowTurnedOn();
        break;
    case 4:
        mnProgressiveShowTurnedOff();
        break;
    }
}
