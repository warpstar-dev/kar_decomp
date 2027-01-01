#ifndef _GAME_GMDIALOGUESTATUS_H_
#define _GAME_GMDIALOGUESTATUS_H_

/*
 * gmdialoguestatus (0x80048F68-0x80049070; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

/* each state's setup stores the SisDialogue.dat message of text box 0 in dialogue.msg0, which names the
 * CardPrompt_Menu<Word>Enter / Think pairs: 0 DataExists (8 / 9), 1 ReqDeleteCorrupt (10), 2 DeleteCorrupt (11), 3
 * DeleteCorruptFail (12), 4 ReqSave (13), 5 CreateSave (14), 6 CreateSaveDone (15), 7 CreateSaveFail (16), 10 ReqFormat
 * (19), 11 Format (20), 12 FormatDone (21), 13 FormatFail (22), 14 ReadFail (23), 15 Unusable (24), 16 Damaged (25), 17
 * NoCard (26), 19 ContinueNoSave (28), 20 StartNoSave (29), 21 WrongDevice (30), 23 Corrected (32). 18 / 22
 * (enter and think assert) stand where the ids run on to 27 / 31, the unused Slot B texts of 26 / 30: NoCardSlotB,
 * WrongDeviceSlotB. Unnamed: 8 / 9 (17 / 18 are the same "There is not enough free space on the Memory Card in Slot A"
 * text), 24..28 (no message). Boxes 1 / 2 (msg1 / msg2): 3 / 4 "Yes" / "No", 2 /
 * 5 "OK" / "Retry", 7 empty. */

void fn_CardPrompt_MenuNoCardSlotBEnter(void);
void CardPrompt_MenuContinueNoSaveEnter(void);
void CardPrompt_MenuStartNoSaveEnter(void);
void CardPrompt_MenuWrongDeviceEnter(void);
void fn_CardPrompt_MenuWrongDeviceSlotBEnter(void);

struct HSD_GObj;
void CardPrompt_MenuReqDeleteCorruptEnter(void);
void CardPrompt_MenuDeleteCorruptEnter(void);
void CardPrompt_MenuDeleteCorruptFailEnter(void);
void CardPrompt_MenuReqCreateEnter(void);
void CardPrompt_MenuCreateSaveEnter(void);
void CardPrompt_MenuCreateSaveDoneEnter(void);
void CardPrompt_MenuCreateSaveFailEnter(void);
void CardPrompt_MenuNotEnoughBlocksEnter(void);
void CardPrompt_MenuNoFreeFileEnter(void);
void CardPrompt_MenuReqFormatEnter(void);
void CardPrompt_MenuFormatEnter(void);
void CardPrompt_MenuFormatDoneEnter(void);
void CardPrompt_MenuFormatFailEnter(void);
void CardPrompt_MenuReadFailEnter(void);
void CardPrompt_MenuUnusableEnter(void);
void CardPrompt_MenuDamagedEnter(void);
void CardPrompt_MenuNoCardEnter(void);
void CardPrompt_MenuCorrectedEnter(void);
void fn_CardPrompt_MenuResultEnter(void);
void fn_CardPrompt_MenuLoadCheckEnter(void);
void fn_CardPrompt_MenuReqCheckEnter(void);
void fn_CardPrompt_MenuNoSaveEnter(void);
void fn_CardPrompt_MenuExitEnter(void);
void SpecialMovie_GX(struct HSD_GObj* gobj, u32 pass);

void fn_CardPrompt_MenuNoCardSlotBThink(void);
void CardPrompt_MenuContinueNoSaveThink(void);
void CardPrompt_MenuStartNoSaveThink(void);
void CardPrompt_MenuWrongDeviceThink(void);
void fn_CardPrompt_MenuWrongDeviceSlotBThink(void);
void CardPrompt_MenuCorrectedThink(void);
void CardPrompt_MenuResultThink(void);
void CardPrompt_MenuLoadCheckThink(void);
void CardPrompt_MenuReqCheckThink(void);
void CardPrompt_MenuNoSaveThink(void);
void CardPrompt_MenuExitThink(void);
void CardPrompt_MenuDataExistsEnter(void);
void gmSetSpecialMovie(u8 movie);

void CardPrompt_MenuDeleteCorruptThink(void);
void CardPrompt_MenuDeleteCorruptFailThink(void);
void CardPrompt_MenuReqCreateThink(void);
void CardPrompt_MenuCreateSaveThink(void);
void CardPrompt_MenuCreateSaveDoneThink(void);
void CardPrompt_MenuCreateSaveFailThink(void);
void CardPrompt_MenuNotEnoughBlocksThink(void);
void CardPrompt_MenuNoFreeFileThink(void);
void CardPrompt_MenuReqFormatThink(void);
void CardPrompt_MenuFormatThink(void);
void CardPrompt_MenuFormatDoneThink(void);
void CardPrompt_MenuFormatFailThink(void);
void CardPrompt_MenuReadFailThink(void);
void CardPrompt_MenuUnusableThink(void);
void CardPrompt_MenuDamagedThink(void);
void CardPrompt_MenuNoCardThink(void);

void CardPrompt_MenuDataExistsThink(void);
void CardPrompt_MenuReqDeleteCorruptThink(void);

#endif
