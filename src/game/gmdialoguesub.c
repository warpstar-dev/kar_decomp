#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbmemcard.h"
#include "game/gmglobal.h"
#include "game/gmdialogue.h"
#include "game/gmdialoguestatus.h"

static s32 gmDialogueGCP2Status(s32 status)
{
    switch (status) {
    case 1:
    case 4:
    case 11:
    case 16:
        OSReport("======================================================\n");
        OSReport("[GmDialogue] Critical Error Please Report to Narita\n");
        OSReport("[GmDialogue] gmDialogueGCP2Status Result: %d\n", status);
        OSReport("======================================================\n");
        return 0x10;
    case 0:
        return 0;
    case 3:
        return 0x17;
    case 2:
    case 5:
        return 1;
    case 6:
        return 4;
    case 7:
        return 8;
    case 8:
        return 9;
    case 9:
    case 10:
        return 0xA;
    case 12:
        return 0xF;
    case 13:
        return 0x10;
    case 14:
        return 0x11;
    case 15:
        return 0x15;
    default:
        OSReport("======================================================\n");
        OSReport("[GmDialogue] Critical Error Please Report to Narita\n");
        OSReport("[GmDialogue] gmDialogueGCP2Status out of switch, Result: %d\n", status);
        OSReport("======================================================\n");
        return 0x10;
    }
}

void CardPrompt_MenuDataExistsThink(void)
{
    GmGlobal* work = CardPrompt_GetGlobal();
    if (work->dialogue.answer == 0) {
        if (lbMemCardIsDataLoaded() != 0) {
            Memcard_SetSaveStatus(0);
            lbMemCardReqSave();
            CardPrompt_MenuStateChange(0x1C);
        } else if (lbMemCardLoadExisting() != 0) {
            CardPrompt_MenuStateChange(0x1C);
        } else {
            gmInitSaveData();
            CardPrompt_MenuStateChange(gmDialogueGCP2Status(lbMemCardGetStatus()));
        }
    } else if (work->dialogue.answer == 1) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuReqDeleteCorruptThink(void) {
    s8 v = CardPrompt_GetGlobal()->dialogue.answer;

    if (!v) {
        lbMemCardReqDelete();
        CardPrompt_MenuStateChange(2);
    } else if (v == 1) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuDeleteCorruptThink(void) {
    CardPrompt_GetGlobal();
    {
        s32 r = lbMemCardGetLastResult();

        if (r != 0xB) {
            if (r == 0) {
                lbMemCardReqCreate();
                CardPrompt_MenuStateChange(5);
            } else {
                CardPrompt_MenuStateChange(3);
            }
        }
    }
}

void CardPrompt_MenuDeleteCorruptFailThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1A);
    }
}

void CardPrompt_MenuReqCreateThink(void) {
    s8 v = CardPrompt_GetGlobal()->dialogue.answer;

    if (!v) {
        lbMemCardReqCreate();
        CardPrompt_MenuStateChange(5);
    } else if (v == 1) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuCreateSaveThink(void) {
    CardPrompt_GetGlobal();
    {
        s32 r = lbMemCardGetLastResult();

        if (r != 0xB) {
            if (r == 0) {
                CardPrompt_MenuStateChange(6);
            } else {
                CardPrompt_MenuStateChange(7);
            }
        }
    }
}

void CardPrompt_MenuCreateSaveDoneThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        Memcard_SetSaveStatus(0);
        CardPrompt_MenuStateChange(0x1C);
    }
}

void CardPrompt_MenuCreateSaveFailThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1A);
    }
}

void CardPrompt_MenuNotEnoughBlocksThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuNoFreeFileThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuReqFormatThink(void) {
    s8 v = CardPrompt_GetGlobal()->dialogue.answer;

    if (!v) {
        lbMemCardReqFormat();
        CardPrompt_MenuStateChange(0xB);
    } else if (v == 1) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuFormatThink(void) {
    {
        s32 r = lbMemCardGetLastResult();

        if (r != 0xB) {
            if (r == 0) {
                CardPrompt_MenuStateChange(0xC);
            } else {
                CardPrompt_MenuStateChange(0xD);
            }
        }
    }
}

void CardPrompt_MenuFormatDoneThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(4);
    }
}

void CardPrompt_MenuFormatFailThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1A);
    }
}

void CardPrompt_MenuReadFailThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuUnusableThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuDamagedThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void CardPrompt_MenuNoCardThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void fn_CardPrompt_MenuNoCardSlotBThink(void) {
    __assert("gmdialoguesub.c", 0x1E2, "0");
}

void CardPrompt_MenuContinueNoSaveThink(void) {
    s8 v = CardPrompt_GetGlobal()->dialogue.answer;

    if (!v) {
        Memcard_SetSaveStatus(4);
        CardPrompt_MenuStateChange(0x1C);
    } else if (v == 1) {
        CardPrompt_MenuStateChange(0x1A);
    }
}

void CardPrompt_MenuStartNoSaveThink(void) {
    s8 v = CardPrompt_GetGlobal()->dialogue.answer;

    if (!v) {
        Memcard_SetSaveStatus(4);
        CardPrompt_MenuStateChange(0x1C);
    } else if (v == 1) {
        CardPrompt_MenuStateChange(0x1A);
    }
}

void CardPrompt_MenuWrongDeviceThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0x1B);
    }
}

void fn_CardPrompt_MenuWrongDeviceSlotBThink(void) {
    __assert("gmdialoguesub.c", 0x224, "0");
}

void CardPrompt_MenuCorrectedThink(void) {
    if (CardPrompt_GetGlobal()->dialogue.answer != 2) {
        CardPrompt_MenuStateChange(0);
    }
}

void CardPrompt_MenuResultThink(void)
{
    s32 st;
    CardPrompt_GetGlobal();
    st = lbMemCardGetLastResult();
    if (st != 11) {
        CardPrompt_MenuStateChange(gmDialogueGCP2Status(st));
    }
}

void CardPrompt_MenuLoadCheckThink(void) {
    s32 r = lbMemCardGetLastResult();
    if (r != 11) {
        if (r == 0 || r == 3) {
            CardPrompt_MenuStateChange(0x1C);
        } else {
            CardPrompt_MenuStateChange(0x1A);
        }
    }
}

void CardPrompt_MenuReqCheckThink(void) {
    lbMemCardReqCheck();
    CardPrompt_MenuStateChange(0x18);
}

void CardPrompt_MenuNoSaveThink(void) {
    if (lbMemCardIsDataLoaded() != 0) {
        CardPrompt_MenuStateChange(0x13);
        return;
    }
    CardPrompt_MenuStateChange(0x14);
}

void CardPrompt_MenuExitThink(void) {
    if (gmGetCurrentMajor() == 0x12) {
        gmExitMinor();
        gmExitMajor();
        return;
    }
    gmExitMinor();
}
