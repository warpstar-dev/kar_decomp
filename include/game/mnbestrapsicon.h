#ifndef _GAME_MNBESTRAPSICON_H_
#define _GAME_MNBESTRAPSICON_H_

/*
 * mnbestrapsicon (0x80186928-0x80186B50; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

void mnBestrapSiconSetMachine(u8 i, u8 flags, s8 kind, s8 a, s8 b);

void mnBestrapKiconCreate(void);

/* the record value formatters (mnsisbestrap.c). */
struct HSD_Text;
void mnFormatRecordValueTextIntegerOrTime(struct HSD_Text* t, s8 kind, s32 v);
void mnFormatRecordValueTextFeet(struct HSD_Text* t, s8 kind, f32 f);

/* definitions in mnbestrapkicon.c / mnsisbestrap.c; the sboard record lines (gmsboard.c) call them. */
void mnBestrapKiconSetRider(u8 i, u8 flags, s8 kind, s8 a, s8 b);
void mnCreateRecordValueTextForLineSide(u8 line, u8 side, s8 kind, s32 value, f32 f);

#endif
