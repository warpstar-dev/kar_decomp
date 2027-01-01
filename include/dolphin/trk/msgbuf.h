#ifndef _DOLPHIN_TRK_MSGBUF_H_
#define _DOLPHIN_TRK_MSGBUF_H_

/* MetroTRK message buffers (msgbuf.h: TRKGetBuffer, TRKInitializeMessageBuffers). */

#include "types.h"

/* the 0x40-byte MetroTRK message: the host's commands (msghndlr.c), the replies of the TRKDo* units and what the target
 * itself sends to the host (file requests in support.c, stop notifications in targimpl.c); the part after the command
 * depends on it. */
typedef struct TRKReply {
    /* 0x00 */ u32 fLength;
    /* 0x04 */ u8 fCommand;
    /* 0x05 */ u8 pad5[3];
    union {
        /* 0x08 */ u8 fError; /* a reply */
        struct {
            /* 0x08 */ u8 fMode;
            /* 0x09 */ u8 pad9[3];
            /* 0x0C */ u16 fNameLength; /* with the final 0; the name follows the message */
        } open; /* 0xD2 */
        struct {
            /* 0x08 */ u32 fHandle;
            /* 0x0C */ u16 fCount;
        } access; /* 0xD0 write, 0xD1 read */
        struct {
            /* 0x08 */ u32 fHandle;
            /* 0x0C */ u32 fPosition;
            /* 0x10 */ u8 fMode;
        } file; /* 0xD3 close (the handle only), 0xD4 position */
        struct {
            /* 0x08 */ u32 fPC;
            /* 0x0C */ u32 fInstruction;
            /* 0x10 */ u32 fExceptionID;
        } stop; /* 0x90 stopped, 0x91 exception */
        struct {
            /* 0x08 */ u8 fOptions;
            /* 0x09 */ u8 pad9[3];
            /* 0x0C */ u16 fLength;
            /* 0x0E */ u8 padE[2];
            /* 0x10 */ u32 fStart;
        } memory; /* 0x10 read, 0x11 write */
        struct {
            /* 0x08 */ u8 fOptions;
            /* 0x09 */ u8 pad9[3];
            /* 0x0C */ u16 fFirst;
            /* 0x0E */ u8 padE[2];
            /* 0x10 */ u16 fLast;
        } registers; /* 0x12 read, 0x13 write */
        struct {
            /* 0x08 */ u8 fMode;
            /* 0x09 */ u8 pad9[3];
            /* 0x0C */ u8 fCount;
            /* 0x0D */ u8 padD[3];
            /* 0x10 */ u32 fStart;
            /* 0x14 */ u32 fEnd;
        } step; /* 0x19 */
        struct {
            /* 0x08 */ u8 fKind; /* 1: serial IO */
            /* 0x09 */ u8 pad9[3];
            /* 0x0C */ u8 fEnable;
        } option; /* 0x17 */
        struct {
            /* 0x08 */ u32 fHandle; /* of the opened file */
            /* 0x0C */ u8 padC[4];
            /* 0x10 */ u32 fIOResult;
            /* 0x14 */ u16 fLength; /* the bytes read or written */
            /* 0x16 */ u8 pad16[2];
            /* 0x18 */ u32 fPosition;
        } result; /* the host's reply to a file request */
        /* 0x08 */ u8 fData[0x38];
    } u;
} TRKReply;

typedef struct MessageBuffer {
    u32 fMutex;
    BOOL fInUse;
    u32 fLength;
    u32 fPosition;
    union {
        u8 fData[0x880];
        TRKReply fMsg; /* the message the data starts with */
    };
} MessageBuffer;

#endif
