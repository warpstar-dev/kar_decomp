#ifndef SYSDOLPHIN_BASELIB_HSD_393C_H
#define SYSDOLPHIN_BASELIB_HSD_393C_H

/* lib/hsd_393C.c (Melee sysdolphin baselib hsd_393C.c): the report console's text ring buffer, as used by the debug
   console (debugconsole_main) */

#include "types.h"

s32 ReportConsole_SetEnabled(s32 enable);                  /* returns the previous state */
void ReportConsole_GetPos(s32* col_out, s32* row_out); /* text cursor */
void ReportConsole_SetPos(u32 col, u32 row);
u8 ReportConsole_ReadChar(void);                         /* next character at the cursor */
u8 ReportConsole_ReadCharAt(s32 col, s32 row);             /* character at a cell */
void ReportConsole_Init(u8* buf, u32 size);

#endif
