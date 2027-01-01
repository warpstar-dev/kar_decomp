/* the debug screenshot: its state, its pad poll and the take after the frame is drawn */
#include "types.h"
#include "game/dbscreenshot.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/video.h"

DbScreenshot dbScreenshot;

void db_InitScreenshot(void)
{
    dbScreenshot.state = 0;
    dbScreenshot.x0 = 0;
}

void db_CheckScreenshot(void)
{
    DbScreenshot* s = &dbScreenshot;
    s32 i;
    for (i = 0; i < 4; i++) {
        switch (s->state) {
        case 0: {
            HSD_PadStatus* p = &HSD_PadMasterStatus[(u8)i];
            if ((p->button & 0x800) && (p->trigger & 8)) {
                s->state = 1;
            }
            break;
        }
        case 3: {
            u32 b = HSD_PadMasterStatus[(u8)i].button;
            if (b & 0x100) {
                s->state = 2;
            } else if (b & 0x200) {
                s->state = 0;
                s->x8 = 0;
            }
            break;
        }
        }
    }
}

void db_TakeScreenshotIfPending(void)
{
    DbScreenshot* s = &dbScreenshot;
    if (s->state == 1) {
        HSD_VIWaitXFBFlush();
        if (HSD_VIGetXFBLastDrawDone() == -1) {
            OSReport("cant find xfb!\n");
            __assert("dbscreenshot.c", 0x7B, "0");
        }
        s->state = 0;
    } else if (s->state == 2) {
        s->state = 0;
    }
}
