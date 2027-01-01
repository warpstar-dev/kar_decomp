#include "types.h"
#include "game/lbarchive.h"
#include "game/emwork.h"

EmKindDesc* emKindDescTable[0x4F] = {
    &emBroom_KindDesc,
    &emBroom_KindDesc,
    &emBront_KindDesc,
    &emBront_KindDesc,
    &emScarfy_KindDesc,
    &emSword_KindDesc,
    &emCappy_KindDesc,
    &emCappyHat_KindDesc,
    &emWheelie_KindDesc,
    &emElephant_KindDesc,
    &emNoddy_KindDesc,
    &emChilly_KindDesc,
    &emFlappy_KindDesc,
    &emPlasma_KindDesc,
    &emGordo_KindDesc,
    &emBombbone_KindDesc,
    &emPichicri_KindDesc,
    &emPichicri_KindDesc,
    &emDayl_KindDesc,
    &emCodayl_KindDesc,
    &emShaturn_KindDesc,
    &emWalky_KindDesc,
    &emDeeTruck_KindDesc,
    &emDee_KindDesc,
    &emBroomSt_KindDesc,
    &emBroomSt_KindDesc,
    &emBrontSt_KindDesc,
    &emBrontSt_KindDesc,
    &emScarfySt_KindDesc,
    &emSwordSt_KindDesc,
    &emCappySt_KindDesc,
    &emCappyHat_KindDesc,
    &emWheelieSt_KindDesc,
    &emElephantSt_KindDesc,
    &emNoddySt_KindDesc,
    &emChillySt_KindDesc,
    &emFlappySt_KindDesc,
    &emPlasmaSt_KindDesc,
    &emGordoSt_KindDesc,
    &emBombboneSt_KindDesc,
    &emPichicriSt_KindDesc,
    &emPichicriSt_KindDesc,
    &emDaylSt_KindDesc,
    &emCodayl_KindDesc,
    &emShaturnSt_KindDesc,
    &emWalkySt_KindDesc,
    &emDeeTruckSt_KindDesc,
    &emDeeSt_KindDesc,
    &emBroomSt_KindDesc,
    &emBroomSt_KindDesc,
    &emBrontSt_KindDesc,
    &emBrontSt_KindDesc,
    &emScarfySt_KindDesc,
    &emSwordSt_KindDesc,
    &emCappySt_KindDesc,
    &emCappyHat_KindDesc,
    &emWheelieSt_KindDesc,
    &emElephantSt_KindDesc,
    &emNoddySt_KindDesc,
    &emChillySt_KindDesc,
    &emFlappySt_KindDesc,
    &emPlasmaSt_KindDesc,
    &emGordoSt_KindDesc,
    &emBombboneSt_KindDesc,
    &emPichicriSt_KindDesc,
    &emPichicriSt_KindDesc,
    &emDaylSt_KindDesc,
    &emCodayl_KindDesc,
    &emShaturnSt_KindDesc,
    &emWalkySt_KindDesc,
    &emDeeTruckSt_KindDesc,
    &emDeeSt_KindDesc,
    &emVclBroom_KindDesc,
    &emVclSword_KindDesc,
    &emVclDeeTruck_KindDesc,
    &emYakuGordo_KindDesc,
    &emTac_KindDesc,
    &emDyna_KindDesc,
    &emMeteo_KindDesc,
};

T_804ADBC0 enemy_dat_resource_table[22] = {
    { "EmBroomData.dat", "emBroomDataGroup" },
    { "EmBrontData.dat", "emBrontDataGroup" },
    { "EmScarfyData.dat", "emScarfyDataGroup" },
    { "EmSwordData.dat", "emSwordDataGroup" },
    { "EmCappyData.dat", "emCappyDataGroup" },
    { "EmWheelieData.dat", "emWheelieDataGroup" },
    { "EmElephantData.dat", "emElephantDataGroup" },
    { "EmNoddyData.dat", "emNoddyDataGroup" },
    { "EmChillyData.dat", "emChillyDataGroup" },
    { "EmFlappyData.dat", "emFlappyDataGroup" },
    { "EmPlasmaData.dat", "emPlasmaDataGroup" },
    { "EmGordoData.dat", "emGordoDataGroup" },
    { "EmBombboneData.dat", "emBombboneDataGroup" },
    { "EmPichicriData.dat", "emPichicriDataGroup" },
    { "EmDaylData.dat", "emDaylDataGroup" },
    { "EmShaturnData.dat", "emShaturnDataGroup" },
    { "EmWalkyData.dat", "emWalkyDataGroup" },
    { "EmDeeTruckData.dat", "emDeeTruckDataGroup" },
    { "EmDeeData.dat", "emDeeDataGroup" },
    { "EmTacData.dat", "emTacDataGroup" },
    { "EmDynaData.dat", "emDynaDataGroup" },
    { "EmMeteoData.dat", "emMeteoDataGroup" },
};

EmKindArchive emKindArchiveTable[0x4F] = {
    { 0, 0 },
    { 0, 0 },
    { 1, 0 },
    { 1, 0 },
    { 2, 0 },
    { 3, 0 },
    { 4, 0 },
    { 4, 4 },
    { 5, 0 },
    { 6, 0 },
    { 7, 0 },
    { 8, 0 },
    { 9, 0 },
    { 10, 0 },
    { 11, 0 },
    { 12, 0 },
    { 13, 0 },
    { 13, 0 },
    { 14, 0 },
    { 14, 4 },
    { 15, 0 },
    { 16, 0 },
    { 17, 0 },
    { 18, 0 },
    { 0, 1 },
    { 0, 1 },
    { 1, 1 },
    { 1, 1 },
    { 2, 1 },
    { 3, 1 },
    { 4, 1 },
    { 4, 4 },
    { 5, 1 },
    { 6, 1 },
    { 7, 1 },
    { 8, 1 },
    { 9, 1 },
    { 10, 1 },
    { 11, 1 },
    { 12, 1 },
    { 13, 1 },
    { 13, 1 },
    { 14, 1 },
    { 14, 4 },
    { 15, 1 },
    { 16, 1 },
    { 17, 1 },
    { 18, 1 },
    { 0, 1 },
    { 0, 1 },
    { 1, 1 },
    { 1, 1 },
    { 2, 1 },
    { 3, 1 },
    { 4, 1 },
    { 4, 4 },
    { 5, 1 },
    { 6, 1 },
    { 7, 1 },
    { 8, 1 },
    { 9, 1 },
    { 10, 1 },
    { 11, 1 },
    { 12, 1 },
    { 13, 1 },
    { 13, 1 },
    { 14, 1 },
    { 14, 4 },
    { 15, 1 },
    { 16, 1 },
    { 17, 1 },
    { 18, 1 },
    { 0, 2 },
    { 3, 2 },
    { 17, 2 },
    { 11, 3 },
    { 19, 0 },
    { 20, 0 },
    { 21, 0 },
};

EmDataAll* stc_emDataAll;
u8 emArchiveLoaded[22];
EmData** emArchiveData[22];

/* the archive tables: game/emwork.h (emKindArchiveTable[kind].idx: the archive; root[.type]: the kind's EmData) */

/* the first eight motion rows of the archive's slot 0, 1 and 4 kinds take the common emDataAll scripts */
static inline void setCmds(EmData*** pd, s32 i) {
switch (i) { case 0x7fffffff: default: break; case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    if ((*pd)[0] != NULL) {
        (*pd)[0]->anims[i].cmds = stc_emDataAll->cmds[i];
    }
    if ((*pd)[1] != NULL) {
        (*pd)[1]->anims[i].cmds = stc_emDataAll->cmds[i];
    }
    if ((*pd)[4] != NULL) {
        (*pd)[4]->anims[i].cmds = stc_emDataAll->cmds[i];
    }
break; }
}

void emLoadEnemyData(s32 kind) {
    s32 id; EmData*** pd; s32 i;
    id = emKindArchiveTable[kind].idx;
    if (emArchiveLoaded[id] == 0) {
        lbLoadArchive(0, enemy_dat_resource_table[id].file, pd = &emArchiveData[id], enemy_dat_resource_table[id].sym, 0);
        emArchiveLoaded[id] = 1;
        for (i = 0; i < 8; i++) setCmds(pd, i);
    }
}

EmData* emGetKindData(s32 kind) {
    EmData* r = 0;
    if (kind > -1 && kind < 0x4F) {
        s32 idx = emKindArchiveTable[kind].idx;
        if (emArchiveLoaded[idx] == 1) {
            switch (emKindArchiveTable[kind].type) {
            case 0:
                r = emArchiveData[idx][0];
                break;
            case 1:
                r = emArchiveData[idx][1];
                break;
            case 2:
                r = emArchiveData[idx][2];
                break;
            case 3:
                r = emArchiveData[idx][3];
                break;
            case 4:
                r = emArchiveData[idx][4];
                break;
            }
        }
    }
    return r;
}

void emLoadCommon(void) {
    int i;
    lbLoadArchive(0, "Enemy.dat", &stc_emDataAll, "emDataAll", 0);
    emCommonData = stc_emDataAll->common;
    for (i = 0; i < 22; i++) {
        emArchiveData[i] = NULL;
        emArchiveLoaded[i] = 0;
    }
}

char* Enemy_GetFilename(s32 id) {
    char* r = NULL;
    if (id > -1 && id < 0x4F) {
        r = enemy_dat_resource_table[emKindArchiveTable[id].idx].file;
    }
    return r;
}

