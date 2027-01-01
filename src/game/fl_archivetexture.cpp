#include "types.h"
#include "game/fl_jobj.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "game/fl_dvd.h"

/* shell-style match of str against pat ('?' any character, '*' any run) */
bool FL_GlobMatch(const char* pat, const char* str)
{
    while (*pat && *str) {
        if (*pat == *str || *pat == '?') {
            pat++;
            str++;
        } else if (*pat == '*') {
            pat++;
            if (!*pat) {
                return true;
            }
            while (*str) {
                if (FL_GlobMatch(pat, str++)) {
                    return true;
                }
            }
            break;
        } else {
            break;
        }
    }
    while (*pat == '*') {
        pat++;
    }
    return !*pat && !*str;
}

/* Looks up `name` in an archive directory, splits the entry name at its last two dots and matches the
 * extension against the (const, .rodata) extension table. */
typedef struct ExtEnt {
    char* name;
    s32 fmt;        /* the direct GXTexFmt, -1 for the CI formats */
    s32 ciFmt;
    s32 tlutFmt;
} ExtEnt;

extern "C" const ExtEnt var_archiveTexFormats[];

const ExtEnt var_archiveTexFormats[] = {
    { "I4", 0, -1, -1 },
    { "I8", 1, -1, -1 },
    { "IA4", 2, -1, -1 },
    { "IA8", 3, -1, -1 },
    { "RGB565", 4, -1, -1 },
    { "RGB5A3", 5, -1, -1 },
    { "RGBA8", 6, -1, -1 },
    { "CMPR", 14, -1, -1 },
    { "C4IA8", -1, 8, 0 },
    { "C4RGB565", -1, 8, 1 },
    { "C4RGB5A3", -1, 8, 2 },
    { "C8IA8", -1, 9, 0 },
    { "C8RGB565", -1, 9, 1 },
    { "C8RGB5A3", -1, 9, 2 },
    { "", 0, 0, 0 },
};

u8* FL_ArchiveFindTexture(ArcHdr** parc, char* name, s32* width, s32* height, s32* fmt, s32* ciFmt, s32* tlutFmt)
{
    ArcHdr* hdr;
    char* p;
    u32 i;
    char* s; /* entry name, then (as u32) the extension index */
    ArcHdr* h; /* reloaded header, then the walking extension table pointer */

    hdr = *parc;
    for (i = 0; i < hdr->count; i++) {
        s = (char*)hdr + *(s32*)((s32)hdr + (s32)(i * 8) + 8);
        if (strncmp(s, name, strlen(name)) == 0) {
            break;
        }
    }
    h = *parc;
    s = (char*)h + h->e[i].name;
    p = s + (strlen(s) - 1);
    for (; p != s; p--) {
        if (*p == '.') {
            break;
        }
    }
    p--;
    for (; p != s; p--) {
        if (*p == '.') {
            break;
        }
    }
    h = (ArcHdr*)var_archiveTexFormats;
    for (s = 0; (u32)s < (u32)(s8)((const ExtEnt*)h)->name[0]; h = (ArcHdr*)((const ExtEnt*)h + 1), s++) {
        if (strncmp(((const ExtEnt*)h)->name, p + 1, strlen(((const ExtEnt*)h)->name)) == 0) {
            const char* nm = var_archiveTexFormats[(u32)s].name;
            char* q;

            *fmt = var_archiveTexFormats[(u32)s].fmt;
            *ciFmt = var_archiveTexFormats[(u32)s].ciFmt;
            *tlutFmt = var_archiveTexFormats[(u32)s].tlutFmt;
            q = p + strlen(nm);
            sscanf(q + 1, "_%d_%d.tex", width, height);
            return FL_ArchiveGetData(*parc, i);
        }
    }
    return 0;
}
