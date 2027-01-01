#include "types.h"
#include "sysdolphin/baselib/archive.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "msl/stdarg.h"
#include "game/lbdvd.h"
#include "game/lbheap.h"
#include "game/lbfile.h"
#include "sysdolphin/baselib/memory.h"
#include "game/lbarchive.h"

void lbArchive_InitializeDAT(HSD_Archive* archive, void* data, u32 length)
{
    char* symbol;
    s32 i = 0;

    if (HSD_ArchiveParse(archive, data, length) == -1) {
        OSReport("HSD_ArchiveParse error!\n");
        __assert("lbarchive.c", 0x5E, "0");
    }
    while (1) {
        symbol = HSD_ArchiveGetExtern(archive, i++);
        if (symbol != NULL) {
            HSD_ArchiveLocateExtern(archive, symbol, NULL);
        }
        if (symbol == NULL) {
            return;
        }
    }
}

void lbArchive_LoadSections(HSD_Archive* archive, ...)
{
    va_list symbols;
    char* symbol_name;
    void** symbol;

    va_start(symbols, archive);
    for (symbol = va_arg(symbols, void**); symbol != NULL; symbol = va_arg(symbols, void**)) {
        symbol_name = va_arg(symbols, char*);
        *symbol = NULL;
        *symbol = HSD_ArchiveGetPublicAddress(archive, symbol_name);
        if (*symbol == NULL) {
            OSReport("Cannot find symbol %s.\n", symbol_name);
        }
    }
    va_end(symbols);
}

void lbArchive_Free(s32 heap, HSD_Archive* archive)
{
    if (archive == NULL) {
        __assert("lbarchive.c", 0x111, "archive");
    }
    if (!(archive->flags & HSD_ARCHIVE_DONT_FREE)) {
        __assert("lbarchive.c", 0x112, "archive->flags & HSD_ARCHIVE_DONT_FREE");
    }
    lbheap_Free(heap, archive->data - 0x20);
    lbheap_Free(heap, archive);
}

static inline void readArchive(char* filename, void* data, HSD_Archive* archive)
{
    u32 length;

    lbfile_LoadSync(filename, data, &length);
    lbArchive_InitializeDAT(archive, data, length);
}

static inline HSD_Archive* loadArchive(char* filename)
{
    HSD_Archive* archive;
    void* data;

    data = lbheap_Alloc(LbHeapKind_Hsd, (lbfile_GetSizeByPath(filename) + 0x1F) & ~0x1F);
    archive = lbheap_Alloc(LbHeapKind_Hsd, 0x44);
    readArchive(filename, data, archive);
    return archive;
}

HSD_Archive* lbArchive_LoadArchive(char* filename)
{
    return loadArchive(filename);
}

void lbArchive_FreeArchive(HSD_Archive* archive)
{
    if (archive == NULL) {
        __assert("lbarchive.c", 0x111, "archive");
    }
    if (!(archive->flags & HSD_ARCHIVE_DONT_FREE)) {
        __assert("lbarchive.c", 0x112, "archive->flags & HSD_ARCHIVE_DONT_FREE");
    }
    lbheap_Free(LbHeapKind_Hsd, archive->data - 0x20);
    lbheap_Free(LbHeapKind_Hsd, archive);
}

static inline void* fetch(void* p, u32 size)
{
    void* data;

    if ((u32)p < 0x80000000) {
        size = (size + 0x1F) & ~0x1F;
        data = HSD_Alloc(size);
        lbfile_CopyARAMToDRAM(p, data, size, 1);
    } else {
        data = p;
    }
    return data;
}

static inline HSD_Archive* preload(u32 r, char* filename)
{
    char* path = lbfile_BuildLocalizedFilename(filename);
    void* data;

    if (r < 0x80000000) {
        data = fetch((void*)r, lbfile_GetSizeByPath(path));
        if (data != NULL) {
            r = (u32)HSD_Alloc(0x44);
            lbArchive_InitializeDAT((HSD_Archive*)r, data, lbfile_GetSizeByPath(path));
        }
    }
    return (HSD_Archive*)r;
}

s32 lbArchive_LoadGameFile(HSD_Archive** dst, char* filename)
{
    HSD_Archive* archive;
    HSD_Archive* a;
    s32 preloaded;

    archive = lbDvd_GetPreloadedFile(filename);
    if (archive != NULL) {
        preloaded = TRUE;
        a = preload((u32)archive, filename);
        if (a != archive) {
            archive = a;
            preloaded = FALSE;
        }
    } else {
        archive = loadArchive(filename);
        preloaded = FALSE;
    }
    if (dst != NULL) {
        *dst = archive;
    }
    return preloaded;
}

static inline void vLoadSectionsFatal(HSD_Archive* archive, void** symbol, va_list symbols)
{
    char* symbol_name;

    for (; symbol != NULL; symbol = va_arg(symbols, void**)) {
        symbol_name = va_arg(symbols, char*);
        *symbol = NULL;
        *symbol = HSD_ArchiveGetPublicAddress(archive, symbol_name);
        if (*symbol == NULL) {
            OSReport("Cannot find symbol %s.\n", symbol_name);
            __assert("lbarchive.c", 0x85, "0");
        }
    }
}

s32 lbLoadArchive(HSD_Archive** dst, char* filename, ...)
{
    va_list args;
    HSD_Archive* archive;
    HSD_Archive* a;
    s32 preloaded;

    va_start(args, filename);
    archive = lbDvd_GetPreloadedFile(filename);
    if (archive != NULL) {
        preloaded = TRUE;
        a = preload((u32)archive, filename);
        if (a != archive) {
            archive = a;
            preloaded = FALSE;
        }
    } else {
        archive = loadArchive(filename);
        preloaded = FALSE;
    }
    vLoadSectionsFatal(archive, va_arg(args, void**), args);
    va_end(args);
    if (dst != NULL) {
        *dst = archive;
    }
    return preloaded;
}

char String__lbArchiveRelocate_byte_order_mismatch_Please_check_data_format_x_x[] = "lbArchiveRelocate: byte-order mismatch! Please check data format %x %x\n";
