#include "types.h"
#include "game/efglobal.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbfile.h"
#include "game/lbdvd.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/archive.h"
#include "game/efdata.h"
#include "sysdolphin/baselib/particle.h"

typedef struct EfFile {
    s32 id;
    s32 kind;
    char* a;
    char* b;
    char* c;
} EfFile;

/* the per-stage effect archive names, the stage table and the archive / symbol names of the loaders below */
char String__EfMapPlants[] = "EfMapPlants";
char String__EfPtclPlants[] = "EfPtclPlants";
char String__EfMapHeat[] = "EfMapHeat";
char String__EfPtclHeat[] = "EfPtclHeat";
char String__EfMapDesert[] = "EfMapDesert";
char String__EfPtclDesert[] = "EfPtclDesert";
char String__EfMapCheck[] = "EfMapCheck";
char String__EfPtclCheck[] = "EfPtclCheck";
char String__EfMapValley[] = "EfMapValley";
char String__EfPtclValley[] = "EfPtclValley";
char String__EfMapMachine[] = "EfMapMachine";
char String__EfPtclMachine[] = "EfPtclMachine";
char String__EfMapSpace[] = "EfMapSpace";
char String__EfPtclSpace[] = "EfPtclSpace";
char String__EfMapSky[] = "EfMapSky";
char String__EfPtclSky[] = "EfPtclSky";
char String__EfMapIce[] = "EfMapIce";
char String__EfPtclIce[] = "EfPtclIce";
char String__EfMapCity[] = "EfMapCity";
char String__EfPtclCity[] = "EfPtclCity";

EfFile efStageFiles[21] = {
    { 0, 0x1A, String__EfMapPlants, String__EfPtclPlants, NULL },
    { 1, 0x1B, String__EfMapHeat, String__EfPtclHeat, NULL },
    { 2, 0x20, String__EfMapDesert, String__EfPtclDesert, NULL },
    { 3, 0x21, String__EfMapCheck, String__EfPtclCheck, NULL },
    { 4, 0x1C, String__EfMapValley, String__EfPtclValley, NULL },
    { 5, 0x22, String__EfMapMachine, String__EfPtclMachine, NULL },
    { 6, 0x23, String__EfMapSpace, String__EfPtclSpace, NULL },
    { 7, 0x1E, String__EfMapSky, String__EfPtclSky, NULL },
    { 8, 0x1F, String__EfMapIce, String__EfPtclIce, NULL },
    { 9, 0x24, String__EfMapCity, String__EfPtclCity, NULL },
    { 10, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclCheck },
    { 11, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclCheck },
    { 12, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclCheck },
    { 13, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclCheck },
    { 14, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclPlants },
    { 15, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclValley },
    { 16, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclHeat },
    { 18, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclSky },
    { 19, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclSky },
    { 20, 0x24, String__EfMapCity, "EfPtclStadium", String__EfPtclSky },
    { 21, 0x24, String__EfMapCity, "EfPtclStadium", NULL },
};

static char String__HSD_ArchiveParse_err_file_s[32] = "HSD_ArchiveParse err(file=%s)\n";
static char String__efdata_c[] = "efdata.c";

static inline s32 efCheckVer(u16* d) {
    if ((s32)d[0] < 0x43) {
        OSReport("Warning: old particle data version = %d, requied = %d\n", d[0], 0x43);
        return 0;
    }
    return 1;
}

s32 efInitBankGroup(s32 kind, void* cmdBank, s32* texBank, void* ref, s32* formBank) {
    u16* d = cmdBank;
    if (kind < 0 || kind >= 0x18) {
        return 0;
    }
    if (!efCheckVer(d)) {
        return 0;
    }
    psInitDataBankLoad(d[1], cmdBank, texBank, ref, formBank);
    return 1;
}

s32 efInstallModelData(s32 i, void* v) {
    if (i < 0x18 || i >= 0x25) {
        return 0;
    }
    efGlobal.kind_tbl[i - 0x18] = v;
    return 1;
}

EfModel* efGetModelData(s32 id) {
    s32 k = id / 10000;
    EfModel** t;
    if (k < 0x18 || k >= 0x25) {
        return 0;
    }
    t = efGlobal.kind_tbl[k - 0x18];
    if (t != NULL) {
        return t[(id % 10000) * 2];
    }
    return 0;
}

static inline s32 efParse(HSD_Archive* ar, char* name) {
    s32 r;
    if (lbDvd_GetPreloadLoadState(name) == 0) {
        if (HSD_ArchiveParse(ar, lbDvd_GetPreloadedDataByName(name), lbfile_GetSizeByPath(name)) == -1) {
            OSReport(String__HSD_ArchiveParse_err_file_s, name);
            __assert(String__efdata_c, 0x5D, "0");
        }
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

s32 efLoadPtclMenu(void) {
    HSD_Archive* ar;
    s32 ret = 1;
    char* name = "EfPtclMenu";
    s32 need = lbArchive_LoadGameFile(&ar, name);
    if (ar != NULL) {
        if (need && efParse(ar, name) == 0) {
            if (!efInstallBankGroup(ar, 7, "menu_ptcl", "menu_texg", "menu_ref", "menu_form")) {
                ret = 0;
            }
        } else {
            if (!efInstallBankGroupReloc(ar, 7, "menu_ptcl", "menu_texg", "menu_ref", "menu_form")) {
                ret = 0;
            }
            if (need) {
                lbDvd_SetPreloadLoadState(name, 2);
            }
        }
    } else {
        ret = 0;
    }
    return ret;
}

void efPreloadPtclVehicle(void)
{
    lbDvd_CreatePreloadEntry(3, "EfPtclVehicle", 3, 3, 0, 0, 6, 4, 0);
}

s32 efLoadPtclVehicle(void) {
    HSD_Archive* ar;
    s32 ret = 1;
    char* name = "EfPtclVehicle";
    s32 need = lbArchive_LoadGameFile(&ar, name);
    if (ar != NULL) {
        if (need && efParse(ar, name) == 0) {
            if (!efInstallBankGroup(ar, 0, "vehicle_ptcl", "vehicle_texg", "vehicle_ref", "vehicle_form")) {
                ret = 0;
            }
        } else {
            if (!efInstallBankGroupReloc(ar, 0, "vehicle_ptcl", "vehicle_texg", "vehicle_ref", "vehicle_form")) {
                ret = 0;
            }
            if (need) {
                lbDvd_SetPreloadLoadState(name, 2);
            }
        }
    } else {
        ret = 0;
    }
    return ret;
}

void efPreloadCommon(void)
{
    lbDvd_CreatePreloadEntry(3, "EfCommon", 3, 3, 0, 0, 1, 4, 0);
}

s32 efLoadCommon(void) {
    HSD_Archive* ar;
    s32 ret = 1;
    char* name = "EfCommon";
    s32 need = lbArchive_LoadGameFile(&ar, name);
    if (ar != NULL) {
        if (need && efParse(ar, name) == 0) {
            if (!efInstallBankGroup(ar, 1, "common1_ptcl", "common1_texg", "common1_ref", "common1_form")) {
                ret = 0;
            }
            if (!efInstallBankGroup(ar, 2, "common2_ptcl", "common2_texg", "common2_ref", "common2_form")) {
                ret = 0;
            }
            if (!efInstallBankGroup(ar, 5, "yakumono_ptcl", "yakumono_texg", "yakumono_ref", "yakumono_form")) {
                ret = 0;
            }
        } else {
            if (!efInstallBankGroupReloc(ar, 1, "common1_ptcl", "common1_texg", "common1_ref", "common1_form")) {
                ret = 0;
            }
            if (!efInstallBankGroupReloc(ar, 2, "common2_ptcl", "common2_texg", "common2_ref", "common2_form")) {
                ret = 0;
            }
            if (!efInstallBankGroupReloc(ar, 5, "yakumono_ptcl", "yakumono_texg", "yakumono_ref", "yakumono_form")) {
                ret = 0;
            }
            if (need) {
                lbDvd_SetPreloadLoadState(name, 2);
            }
        }
        if (!efResolveModelData(ar, 0x18)) {
            ret = 0;
        }
    } else {
        ret = 0;
    }
    return ret;
}

void efPreloadEnemy(void)
{
    lbDvd_CreatePreloadEntry(3, "EfEnemy", 4, 4, 0, 0, 6, 4, 0);
}

s32 efLoadEnemy(void) {
    HSD_Archive* ar;
    s32 ret = 1;
    char* name = "EfEnemy";
    s32 need = lbArchive_LoadGameFile(&ar, name);
    if (ar != NULL) {
        if (need && efParse(ar, name) == 0) {
            if (!efInstallBankGroup(ar, 3, "enemy_ptcl", "enemy_texg", "enemy_ref", "enemy_form")) {
                ret = 0;
            }
        } else {
            if (!efInstallBankGroupReloc(ar, 3, "enemy_ptcl", "enemy_texg", "enemy_ref", "enemy_form")) {
                ret = 0;
            }
            if (need) {
                lbDvd_SetPreloadLoadState(name, 2);
            }
        }
        if (!efResolveModelData(ar, 0x19)) {
            ret = 0;
        }
    } else {
        ret = 0;
    }
    return ret;
}

static inline s32 efLookup(s32 id, char** a, char** b, char** c) {
    s32 i;
    for (i = 0; i < 21; i++) {
        if (id == efStageFiles[i].id) {
            *a = efStageFiles[i].a;
            *b = efStageFiles[i].b;
            *c = efStageFiles[i].c;
            return 1;
        }
    }
    return 0;
}

void efPreloadStage(s32 id) {
    char* a;
    char* b;
    char* c;
    if (efLookup(id, &a, &b, &c)) {
        if (a != NULL && lbfile_PathExists(a)) {
            lbDvd_CreatePreloadEntry(3, a, 4, 4, 0, 0, 6, 4, 0);
        }
        if (b != NULL && lbfile_PathExists(b)) {
            lbDvd_CreatePreloadEntry(3, b, 4, 4, 0, 0, 6, 4, 0);
        }
        if (c != NULL && lbfile_PathExists(c)) {
            lbDvd_CreatePreloadEntry(3, c, 4, 4, 0, 0, 6, 4, 0);
        }
    }
}

static inline s32 efLookupKind(s32 id, s32* kind, char** a, char** b, char** c) {
    s32 i;
    for (i = 0; i < 21; i++) {
        if (id == efStageFiles[i].id) {
            *kind = efStageFiles[i].kind;
            *a = efStageFiles[i].a;
            *b = efStageFiles[i].b;
            *c = efStageFiles[i].c;
            return 1;
        }
    }
    return 0;
}

void efLoadStage(s32 id) {
    char* a;
    s32 kind;
    char* b;
    char* c;
    HSD_Archive* ar;
    s32 need;

    if (efLookupKind(id, &kind, &a, &b, &c)) {
        if (a != NULL && lbfile_PathExists(a)) {
            need = lbArchive_LoadGameFile(&ar, a);
            if (ar != NULL) {
                if (need && efParse(ar, a) != 0) {
                    lbDvd_SetPreloadLoadState(a, 2);
                }
                efResolveModelData(ar, kind);
            }
        }
        if (b != NULL && lbfile_PathExists(b)) {
            need = lbArchive_LoadGameFile(&ar, b);
            if (ar != NULL) {
                if (need && efParse(ar, b) == 0) {
                    efInstallBankGroup(ar, 4, "map_ptcl", "map_texg", "map_ref", "map_form");
                } else {
                    efInstallBankGroupReloc(ar, 4, "map_ptcl", "map_texg", "map_ref", "map_form");
                    if (need) {
                        lbDvd_SetPreloadLoadState(b, 2);
                    }
                }
            }
        }
        if (c != NULL && lbfile_PathExists(c)) {
            need = lbArchive_LoadGameFile(&ar, c);
            if (ar != NULL) {
                if (need && efParse(ar, c) == 0) {
                    efInstallBankGroup(ar, 4, "map_ptcl", "map_texg", "map_ref", "map_form");
                } else {
                    efInstallBankGroupReloc(ar, 4, "map_ptcl", "map_texg", "map_ref", "map_form");
                    if (need) {
                        lbDvd_SetPreloadLoadState(c, 2);
                    }
                }
            }
        }
    }
}

s32 efLoadEnding(void) {
    HSD_Archive* ar;
    s32 ret = 1;
    char* name = "EfEnding";
    s32 need = lbArchive_LoadGameFile(&ar, name);
    if (ar != NULL) {
        if (need && efParse(ar, name) == 0) {
            if (!efInstallBankGroup(ar, 21, "ending1_ptcl", "ending1_texg", "ending1_ref", "ending1_form")) {
                ret = 0;
            }
            if (!efInstallBankGroup(ar, 22, "ending2_ptcl", "ending2_texg", "ending2_ref", "ending2_form")) {
                ret = 0;
            }
        } else {
            if (!efInstallBankGroupReloc(ar, 21, "ending1_ptcl", "ending1_texg", "ending1_ref", "ending1_form")) {
                ret = 0;
            }
            if (!efInstallBankGroupReloc(ar, 22, "ending2_ptcl", "ending2_texg", "ending2_ref", "ending2_form")) {
                ret = 0;
            }
            if (need) {
                lbDvd_SetPreloadLoadState(name, 2);
            }
        }
    } else {
        ret = 0;
    }
    return ret;
}

s32 efLoadEnding2d(void) {
    HSD_Archive* ar;
    s32 ret = 1;
    char* name = "EfEnding2d";
    s32 need = lbArchive_LoadGameFile(&ar, name);
    if (ar != NULL) {
        if (need && efParse(ar, name) == 0) {
            if (!efInstallBankGroup(ar, 23, "ending3_ptcl", "ending3_texg", "ending3_ref", "ending3_form")) {
                ret = 0;
            }
        } else {
            if (!efInstallBankGroupReloc(ar, 23, "ending3_ptcl", "ending3_texg", "ending3_ref", "ending3_form")) {
                ret = 0;
            }
            if (need) {
                lbDvd_SetPreloadLoadState(name, 2);
            }
        }
    } else {
        ret = 0;
    }
    return ret;
}
