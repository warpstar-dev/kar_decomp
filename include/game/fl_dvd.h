#ifndef _GAME_FL_DVD_H_
#define _GAME_FL_DVD_H_

/*
 * the FL DVD file / archive loader (0x8038B9C0-0x8038BEF4).
 *
 *   FL_DVDFileInfo  (class name from its read's "[FL_DVDFileInfo] Preload Warning ..." report):
 *                   a DVDFileInfo plus its entrynum and the archive lbDvd preloaded for it (0 if none);
 *                   Read copies from the preloaded copy when there is one.  The ctor sets entrynum and preloaded and
 *                   opens the file (DVDFastOpen), the dtor closes it; GetLength is the preloaded archive's size, else
 *                   the file length.
 *   DVDData         (__vt__7DVDData; __ct__7DVDDataFPcPv / __dt__7DVDDataFv): one whole file read into `data`
 *                   (a heap buffer, forward off / 32-byte align on, or the caller's buffer: userBuf) through
 *                   its FL_DVDFileInfo; the async read's callback FL_DVDData_OnLoaded sets `loaded` (the file's
 *                   cb.userData is the DVDData).
 */

#include "types.h"
#include "dolphin/dvd.h"

class FL_DVDFileInfo {
public:
    FL_DVDFileInfo(const char* path);
    ~FL_DVDFileInfo();
    s32 Open(s32 entry);
    void Close();
    s32 Read(void* dst, s32 len, s32 off, DVDCallback cb);
    s32 GetLength();
    /* DVDData's ctor passes a second word (its data pointer) that the 8-byte setter ignores */
    void SetUserData(void* user, void* unused);

    DVDFileInfo info;
    s32 entrynum;       /* 0x3C */
    u8* preloaded;      /* 0x40 lbDvd_GetPreloadedArchive(entrynum) */
};  /* 0x44 */

/* The directory at the head of a DVDData archive (FL_ArchivePrintNames prints each entry's name, FL_ArchiveFindData finds an entry by
 * name, FL_ArchiveGetData returns its data): a count, then one {name offset, data offset} pair per entry; offsets from the
 * head. */
typedef struct ArcEnt {
    s32 name;           /* 0x0 */
    s32 data;           /* 0x4 */
} ArcEnt;

typedef struct ArcHdr {
    s32 x0;
    u32 count;          /* 0x4 */
    ArcEnt e[1];        /* 0x8 */
} ArcHdr;

class DVDData {
public:
    DVDData(char* path, void* buf);
    virtual ~DVDData();

    void* data;             /* 0x04 */
    bool userBuf;           /* 0x08 data is the caller's (not freed) */
    volatile bool loaded;   /* 0x09 */
    FL_DVDFileInfo file;    /* 0x0C */
};  /* 0x50 */

extern "C" {
void FL_DVDData_OnLoaded(s32 result, DVDFileInfo* file);
u8* FL_ArchiveFindTexture(ArcHdr** parc, char* name, s32* width, s32* height, s32* fmt, s32* ciFmt, s32* tlutFmt);
void* FL_ArchiveFindData(ArcHdr* arc, const char* name);
u8* FL_ArchiveGetData(void* arc, s32 i);              /* entry i's data: 4 bytes past its data offset */
void FL_ArchivePrintNames(void* arc);
}

#endif
