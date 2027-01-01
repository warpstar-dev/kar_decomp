/* DVDData archive loading */
#include "types.h"
#include "game/heap.h"
#include "game/kar_vector.h"
#include "dolphin/os/OSError.h"
#include "dolphin/dvd.h"
#include "game/fl_dvd.h"
#include "msl/string.h"
#include "game/lbdvd.h"

extern "C" { u8 SkipAddress_57; }

DVDData::DVDData(char* path, void* buf) : userBuf(buf != 0), loaded(0), file(path)
{
    u32 had;
    s32 size;

    size = (file.GetLength() + 0x1F) & ~0x1F;
    data = lbDvd_GetPreloadedArchive(DVDConvertPathToEntrynum(path));
    had = (data != 0);
    file.SetUserData(this, data);
    if (data == 0) {
        HeapGuard forward(0);
        HeapAlignGuard align;
        data = (userBuf == 0) ? operator new(size) : buf;
    } else {
        if (buf != 0) {
            OSReport("[FL_DVDData] Preload Warning ! %s 's memory was already alloc!\n", path);
        }
        userBuf = 1;
    }
    if (had) {
        loaded = 1;
    } else {
        file.Read(data, size, 0, FL_DVDData_OnLoaded);
    }
    if (SkipAddress_57) {
        OSReport("--- %s ---\n", path);
        while (!loaded) {
        }
        FL_ArchivePrintNames(data);
        OSReport("\n");
    }
}

DVDData::~DVDData()
{
    file.Close();
    if (userBuf == 0) {
        operator delete(data);
    }
}

static inline void* getData(ArcHdr* t, u32 i) { return (u8*)t + (t->e[i].data + 4); }

extern "C" {
void* FL_ArchiveFindData(ArcHdr* arc, const char* name) {
    u32 i;
    for (i = 0; i < arc->count; i++) {
        if (strcmp((char*)arc + arc->e[i].name, name) == 0) {
            return getData(arc, i);
        }
    }
    return NULL;
}

/* entry i's data: 4 bytes past its data offset */
u8* FL_ArchiveGetData(void* arc, s32 i)
{
    ArcHdr* t = (ArcHdr*)arc;
    return &((u8*)t)[t->e[i].data + 4];
}

void FL_ArchivePrintNames(void* arc)
{
    u32 i;
    ArcHdr* t = (ArcHdr*)arc;
    for (i = 0; i < t->count; i++) {
        OSReport("%s\n", (u8*)t + t->e[i].name);
    }
}
}
