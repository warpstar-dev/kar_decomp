#ifndef _KAR_HSD_ARCHIVE_H_
#define _KAR_HSD_ARCHIVE_H_

/*
 * HSD archive (.dat) container, sysdolphin archive.c.  Layout and names: refs/melee src/sysdolphin/baselib/archive.h
 * (game/lbarchive.c's assert names HSD_ARCHIVE_DONT_FREE).  The KAR functions carry the Melee names
 * (HSD_ArchiveParse, HSD_ArchiveGetPublicAddress, HSD_ArchiveGetExtern, HSD_ArchiveLocateExtern);
 * HSD_ArchiveFree frees an archive (no Melee counterpart, proposal HSD_ArchiveFree).  Prototypes stay in the units:
 * their parameter types still differ between units.
 */

#include "types.h"

#define HSD_ARCHIVE_DONT_FREE 1

typedef struct HSD_ArchiveHeader {
    /* 0x00 */ u32 file_size;
    /* 0x04 */ u32 data_size;
    /* 0x08 */ u32 nb_reloc;
    /* 0x0C */ u32 nb_public;
    /* 0x10 */ u32 nb_extern;
    /* 0x14 */ u8 version[4];
    /* 0x18 */ u32 pad[2];
} HSD_ArchiveHeader; /* size 0x20 */

typedef struct HSD_ArchiveRelocationInfo {
    u32 offset;
} HSD_ArchiveRelocationInfo;

typedef struct HSD_ArchivePublicInfo {
    /* 0x00 */ u32 offset;
    /* 0x04 */ u32 symbol;
} HSD_ArchivePublicInfo;

typedef struct HSD_ArchiveExternInfo {
    /* 0x00 */ u32 offset;
    /* 0x04 */ u32 symbol;
} HSD_ArchiveExternInfo;

typedef struct HSD_Archive {
    /* 0x00 */ HSD_ArchiveHeader header;
    /* 0x20 */ u8* data;
    /* 0x24 */ HSD_ArchiveRelocationInfo* reloc_info;
    /* 0x28 */ HSD_ArchivePublicInfo* public_info;
    /* 0x2C */ HSD_ArchiveExternInfo* extern_info;
    /* 0x30 */ char* symbols;
    /* 0x34 */ struct HSD_Archive* next;
    /* 0x38 */ char* name;
    /* 0x3C */ u32 flags;
    /* 0x40 */ void* top_ptr;
} HSD_Archive; /* size 0x44 */

#ifdef __cplusplus
extern "C" {
#endif
void HSD_ArchiveLocateExtern(HSD_Archive* archive, const char* symbols, void* addr);

void* HSD_ArchiveGetPublicAddress(HSD_Archive* archive, const char* symbols);
char* HSD_ArchiveGetExtern(HSD_Archive* archive, int index);

struct HSD_Archive;
s32 HSD_ArchiveParse(struct HSD_Archive* archive, u8* src, u32 file_size);
void HSD_ArchiveFree(struct HSD_Archive* archive);
#ifdef __cplusplus
}
#endif

#endif
