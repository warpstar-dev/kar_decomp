#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os/OSInterrupt.h"
#include "msl/stdarg.h"
#include "msl/stdio.h"
#include "msl/string.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gcpmemcard.h"
#include "game/hvqm4playerdx.h"

/*
 * The memory card library's debug log ring and byte helpers. Cut off gcpmemcard.c where .sbss and .sdata restart at an 8-byte boundary
 * (0x805DE578 after a 4-byte object, 0x805DD1C0 after a 1-byte string).
 */

static char gcpMemCardLogBuffer[0x2800];
static OSMutex gcpMemCardLogMutex;
static char* gcpMemCardLogWrite;
static char* gcpMemCardLogRead;

void gcpmemcard_AppendLogf(const char* fmt, ...)
{
    va_list ap;
    char buf[0x800];
    char* end;
    s32 len;
    s32 n;

    va_start(ap, fmt);
    vsnprintf(buf, -1, fmt, ap);
    if (gcpMemCardLogRead == NULL) {
        gcpmemcard_FillBytes(gcpMemCardLogBuffer, 0, 0x2800);
        gcpMemCardLogRead = gcpMemCardLogBuffer;
        gcpMemCardLogWrite = gcpMemCardLogBuffer;
        OSInitMutex(&gcpMemCardLogMutex);
    }
    OSLockMutex(&gcpMemCardLogMutex);
    end = gcpMemCardLogBuffer + 0x27FF;
    len = gcpmemcard_StringLength(buf);
    if (gcpMemCardLogWrite != gcpMemCardLogBuffer && gcpMemCardLogWrite != gcpMemCardLogRead) {
        gcpMemCardLogWrite--;
    }
    if (gcpMemCardLogWrite + len + 1 < end) {
        gcpmemcard_CopyString(gcpMemCardLogWrite, buf);
        gcpMemCardLogWrite += len + 1;
    } else {
        n = end - gcpMemCardLogWrite;
        gcpmemcard_CopyBytes(gcpMemCardLogWrite, buf, n);
        gcpMemCardLogWrite = gcpMemCardLogBuffer;
        strcpy(gcpMemCardLogWrite, buf + n);
        gcpMemCardLogWrite += len + 1 - n;
    }
    OSUnlockMutex(&gcpMemCardLogMutex);
}

void gcpmemcard_FlushLogBuffer(void) {
    if (gcpMemCardLogRead != 0) {
        OSLockMutex(&gcpMemCardLogMutex);
        {
            s32 n = gcpmemcard_StringLength(gcpMemCardLogRead);
            if (n != 0) {
                OSReport("%s", gcpMemCardLogRead);
                {
                    s32 off = n + 1;
                    char* p = gcpMemCardLogRead + off;
                    gcpMemCardLogRead = p;
                    if (p > gcpMemCardLogWrite) OSReport("%s", gcpMemCardLogBuffer);
                }
                {
                    char* e = gcpMemCardLogWrite;
                    gcpMemCardLogRead = e;
                    *e = 0;
                }
            }
        }
        OSUnlockMutex(&gcpMemCardLogMutex);
    }
}

s32 CeilDiv(s32 a, s32 b)
{
    return (a + b - 1) / b;
}

s32 gcpmemcard_CountPayloadSectorsCeil(s32 a, s32 b)
{
    return (a + b - 0x21) / (b - 0x20);
}

s32 gcpmemcard_CompareSerial(s32 a, s32 b) {
    if (a < 0) {
        return -1;
    }
    if (b < 0) {
        return 1;
    }
    if (a == 0 && b == 0xff) {
        return 1;
    }
    if (a == 0xff && b == 0) {
        return -1;
    }
    {
        s32 d = a - b;
        if (d > 0x80) {
            return -1;
        }
        if (d < -0x80) {
            return 1;
        }
        return d;
    }
}

void gcpmemcard_FillBytes(void* dst, u8 v, s32 n) {
    u8* p = (u8*)dst;
    while (n > 0) {
        *p++ = v;
        n--;
    }
}

void gcpmemcard_CopyBytes(void* dst, void* src, s32 n) {
    u8* d = (u8*)dst;
    u8* s = (u8*)src;
    while (n > 0) {
        *d++ = *s++;
        n--;
    }
}

s32 gcpmemcard_CompareBytes(const u8* s1, const u8* s2, s32 n)
{
    if (n == 0) {
        return 0;
    }
    while (*s1 == *s2) {
        if (--n == 0) {
            return 0;
        }
        s1++;
        s2++;
    }
    return *s1 - *s2;
}

void gcpmemcard_CopyString(char* dst, const char* src)
{
    while (*src != 0) {
        *dst = *src;
        dst++;
        src++;
    }
    *dst = 0;
}

s32 gcpmemcard_StringLength(const char* s)
{
    if (s != NULL) {
        s32 n = 0;

        while (*s++ != 0) {
            n++;
        }
        return n;
    }
    return 0;
}
