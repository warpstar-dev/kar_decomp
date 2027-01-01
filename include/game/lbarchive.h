#ifndef _GAME_LBARCHIVE_H_
#define _GAME_LBARCHIVE_H_

/* lb archive loading (src/game/lbarchive.c). lbArchive_LoadSections(archive, &dst0, "symbol0", &dst1, "symbol1", ...,
 * 0) stores each public symbol's address into its destination; the destinations are of any pointer type, hence void*. */

#include "types.h"

struct HSD_Archive;

/* placeholder name: a row of the tables naming an archive file and the public symbol to load from it, var_rdKindFiles
 * (.data 0x804ADBC0, one per rider kind; game/rdwork.h) and enemy_dat_resource_table (.data 0x804B2204; game/emwork.h) */
typedef struct T_804ADBC0 {
    char* file;
    char* sym;
} T_804ADBC0;

#ifdef __cplusplus
extern "C" {
#endif

void lbArchive_InitializeDAT(struct HSD_Archive* archive, void* data, u32 length);
void lbArchive_LoadSections(struct HSD_Archive* archive, ...);
void lbArchive_Free(s32 heap, struct HSD_Archive* archive);
struct HSD_Archive* lbArchive_LoadArchive(char* filename);
s32 lbLoadArchive(struct HSD_Archive** dst, char* filename, ...);
s32 lbArchive_LoadGameFile(struct HSD_Archive** dst, char* filename);


void lbArchive_FreeArchive(struct HSD_Archive* archive);

#ifdef __cplusplus
}
#endif

#endif
