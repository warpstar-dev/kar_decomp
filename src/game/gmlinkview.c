#include "types.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"

void gmAssignLinkViews(void) {
    GmGlobalEntryBB8* e = gmGetGlobalP()->views;
    s32 mode = lbNetGetLinkMode();
    s32 sel;
    s32 i;
    s32 n;

    lbNetGetGcCount();
    sel = lbNetGetGcIndex();
    n = 0;
    for (i = 0; i < 4; i++) {
        if (e[i].flag != 0) {
            n++;
        }
    }
    switch (mode) {
    case 0:
        break;
    case 1:
        for (i = 0; i < 4; i++) {
            if (i != sel) {
                e[i].flag = 0;
            } else if (e[i].flag == 0) {
                e[i].flag = 2;
            }
        }
        break;
    case 2: {
        s32 j;
        s32 c;
        for (i = 0; i < 2; i++) {
            if (i != sel) {
                for (j = i * 2; j < (i + 1) * 2; j++) {
                    e[j].flag = 0;
                }
            } else {
                c = 0;
                for (j = i * 2; j < (i + 1) * 2; j++) {
                    if (e[j].flag == 1) {
                        c++;
                    }
                }
                switch (c) {
                case 0:
                    e[i * 2].flag = 2;
                    break;
                case 1:
                    if (n == 3) {
                        for (j = i * 2; j < (i + 1) * 2; j++) {
                            if (e[j].flag == 0) {
                                e[j].flag = 2;
                            }
                        }
                    }
                    break;
                }
            }
        }
        break;
    }
    }
}
