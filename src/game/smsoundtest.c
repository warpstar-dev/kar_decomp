#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/synth.h"
#include "game/sndtest.h"
#include "game/lbaudio.h"
#include "game/dbmenu.h"
#include "game/lbarchive.h"
#include "game/axdriver.h"

static char* dbSoundTestBgmNameTable[68];

static SndTest sndTest;

void dbSoundTestInit(void) {
    sndTest.kind = 1;
    sndTest.entries = NULL;
}

s32 dbSoundTestMenuCallback(s32 ev) {
    if (ev == 0) {
        lbaudio_StopAllFGM();
        lbaudio_StopBGM();
        lbaudio_PlayCancelSFX();
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    return 0;
}

/* The sound test. The option lists, menu labels, dbSoundTestMenuItems and the short strings are written out here. */

/* "FGM Group" options: dbSoundTestFgmGroup fills in the current kind's bank names. */
char* dbSoundTestFgmGroupNames[40] = { "dymmy", "---------+---------+---------+-----" };
/* "FGM" options until a group is chosen. */
char* dbSoundTestFgmNames[4] = { "dymmy", "---------+---------+---------+-----" };
/* "Lang" options. */
char* dbSoundTestLangNames[3] = { "none", "jp", "us" };
/* "Sound Mode" options. */
char* dbSoundTestSoundModeNames[5] = { "Mono", "Stereo", "Surround", "Dpl2", "hal Dpl2" };

static inline s32 findIndex(void) {
    SndTest* s = &sndTest;
    SndTestEntry* e;
    s32 i = 0;
    s32 n = s->index;
    for (e = s->entries; e->group != -1; e++, i++) {
        if (s->kind == e->kind && --n < 0) {
            break;
        }
    }
    return i;
}

static s32 getId(void) {
    s32 i = findIndex();
    if (sndTest.entries[i].group != -1) {
        return sndTest.entries[i].group;
    }
    __assert("smsoundtest.c", 0xB1, "0");
    return 0;
}

void dbSoundTestLoadNameTable(void) {
    SndTestEntry** p = &sndTest.entries;
    struct HSD_Archive* a;
    if (*p == NULL && (a = lbArchive_LoadArchive("audio/adfgmnametable.dat")) != NULL) {
        lbArchive_LoadSections(a, p, "smSoundTestFGMGroupTable", 0);
    }
}

s32 dbSoundTestLang(s32 ev) {
    s32 r = 0;
    if (ev == 4) {
        lbaudio_SetFGMOn(1);
        lbaudio_SetBGMOn(1);
        lbaudio_SetStreamVolume(0xFF);
        lbaudio_AdjustFGMVolume(0xFF);
        lbaudio_AdjustBGMVolume(0xFF);
        r = 1;
    } else if (ev == 2 || ev == 3) {
        r = 1;
    }
    if (r != 0 && sndTest.kind != lbaudio_GetLanguage()) {
        lbaudio_StopAllFGM();
        lbaudio_StopBGM();
        lbaudio_SetLanguage(sndTest.kind);
    }
    return 0;
}

/*
 * Sound-test item callback: event 4 (menu opens) lists the names of the current sound set's entries into
 * dbSoundTestFgmGroupNames (item 3's option list); events 2/3 (value down/up) and 4 then reload the selected entry's
 * file slot and refresh item 4's range.  The find loops' end test is `(i < e->group) != -1`, always true (the
 * compiled code tests the 0/1 compare result against -1), so they only stop at the selected entry.
 */

/* Index of the sndTest.index-th entry of the current kind. */
static inline s32 findSelected(SndTest* s) {
    SndTestEntry* e;
    s32 i = 0;
    s32 n = sndTest.index;
    for (e = s->entries; (i < e->group) != -1; e++, i++) {
        if (s->kind == e->kind && --n < 0) {
            break;
        }
    }
    return i;
}

/* Same search, returning that entry's file slot. */
static inline s32 selectedFileSlot(SndTest* s) {
    s32 n;
    s32 i;
    SndTestEntry* list;
    s32 kind;
    SndTestEntry* e;
    i = 0;
    list = s->entries;
    n = sndTest.index;
    kind = s->kind;
    for (e = list; (i < e->group) != -1; e++, i++) {
        if (kind == e->kind && --n < 0) {
            break;
        }
    }
    return list[i].file_slot;
}

/* Lists the names of the current kind's entries; returns their count. */
static inline s32 listKindNames(void) {
    s32 i;
    char** p;
    s32 n;
    s32 kind;
    kind = sndTest.kind;
    sndTest.index = 0;
    n = 0;
    p = dbSoundTestFgmGroupNames;
    for (i = 0; sndTest.entries[i].group != -1; i++) {
        if (kind == sndTest.entries[i].kind) {
            n++;
            *p++ = sndTest.entries[i].name;
        }
    }
    return n;
}

s32 dbSoundTestFgmGroup(s32 ev) {
    s32 r = 0;
    s32 slot;
    s32 i;

    if (ev == 4) {
        s32 n = listKindNames();
        dbSoundTestMenuItems[3].max = n;
        r = 1;
    } else if (ev == 2 || ev == 3) {
        r = 1;
    }
    if (r) {
        SndTest* s = &sndTest;
        SndTestEntry* list;
        slot = selectedFileSlot(s);
        lbaudio_StopTrackAnyOwner(2);
        list = s->entries;
        sndTest.fgm = 0;
        i = findSelected(s);
        if (list[i].group != -1) {
            dbSoundTestMenuItems[4].max = list[i].count;
            dbSoundTestMenuItems[4].options = list[i].labels;
        } else {
            __assert("smsoundtest.c", 0xCC, "0");
        }
        if (lbaudio_IsFileInSlot(slot) == 0) {
            s32 t = lbaudio_GetLargestSSMIndex();
            lbaudio_UnloadBank(t);
            lbaudio_LoadFileSlotSync(slot, t, s->kind);
        }
    }
    return 0;
}

s32 dbSoundTestFgm(s32 ev) {
    s32 id;
    if (ev == 4) {
        sndTest.fgm = 0;
        sndTest.handle = -1;
    } else if (ev == 1) {
        id = getId();
        sndTest.pitch = 0;
        sndTest.pan = 0x7F;
        sndTest.surroundPan = 0;
        sndTest.anglePan = 0;
        sndTest.handle = HSD_AudioSFXStart((id << 16) + sndTest.fgm, 0xFF, 0x7F, 2, 3);
    }
    return 0;
}

MenuItem dbSoundTestMenuItems[] = {
    { 0, NULL, "< Sound Test >" },
    { 2, dbSoundTestSoundMode, "Sound Mode    :", dbSoundTestSoundModeNames, &dbMenuValues[2], 0.0f, 5.0f },
    { 2, dbSoundTestLang, "Lang          :", dbSoundTestLangNames, &sndTest.kind, 1.0f, 3.0f },
    { 2, dbSoundTestFgmGroup, "FGM Group     :", dbSoundTestFgmGroupNames, &sndTest.index, 0.0f, 4.0f },
    { 2, dbSoundTestFgm, "FGM           :", dbSoundTestFgmNames, &sndTest.fgm, 0.0f, 4.0f },
    { 1, dbSoundTestFgmStop, "FGM Stop      " },
    { 4, dbSoundTestFgmPitch, "FGM Pitch     :", NULL, &sndTest.pitch, -10800.0f, 2400.0f, 1.0f },
    { 4, dbSoundTestFgmPan, "FGM Pan       :", NULL, &sndTest.pan, 0.0f, 254.0f, 1.0f },
    { 4, dbSoundTestFgmSPan, "FGM SPan      :", NULL, &sndTest.surroundPan, 0.0f, 254.0f, 1.0f },
    { 4, dbSoundTestFgmRound, "FGM Round     :", NULL, &sndTest.anglePan, -1.0f, 361.0f, 1.0f },
    { 3, dbSoundTestFgmVoiceMax, "FGM Voice Max :", NULL, &sndTest.voiceLimit, 1.0f, 99.0f, 1.0f },
    { 2, dbSoundTestBgm, "BGM           :", dbSoundTestBgmNameTable, &sndTest.bgm, 0.0f, 68.0f },
    { 1, dbSoundTestBgmPitch, "BGM Pitch >>  " },
    { 1, dbSoundTestBgmStop, "BGM Stop      " },
    { 1, (s32 (*)(s32))dbSoundTestBankClean, "bank clean    " },
    { 10 },
};

s32 dbSoundTestFgmPitch(s32 ev) {
    s32 r = 0;
    if (ev == 4) {
        r = 1;
        sndTest.pitch = 0;
    } else if (ev == 2 || ev == 3) {
        r = 1;
    }
    if (r != 0 && sndTest.handle != -1) {
        lbaudio_SetVoicePitch(sndTest.handle, sndTest.pitch);
    }
    return 0;
}

s32 dbSoundTestFgmPan(s32 ev) {
    s32 r = 0;
    if (ev == 4) {
        r = 1;
        sndTest.pan = 0x7F;
    } else if (ev == 2 || ev == 3) {
        r = 1;
    }
    if (r != 0 && sndTest.handle != -1) {
        HSD_AudioSFXSetPan(sndTest.handle, sndTest.pan);
    }
    return 0;
}

s32 dbSoundTestFgmSPan(s32 ev) {
    s32 r = 0;
    if (ev == 4) {
        r = 1;
        sndTest.surroundPan = 0;
    } else if (ev == 2 || ev == 3) {
        r = 1;
    }
    if (r != 0 && sndTest.handle != -1) {
        axdriver_SetVoiceSurroundPan(sndTest.handle, sndTest.surroundPan);
    }
    return 0;
}

s32 dbSoundTestFgmRound(s32 ev) {
    s32 r = 0;
    if (ev == 4) {
        r = 1;
        sndTest.anglePan = 0;
    } else if (ev == 2 || ev == 3) {
        r = 1;
    }
    if (r != 0) {
        if (sndTest.anglePan < 0) {
            sndTest.anglePan += 360;
        } else if (sndTest.anglePan > 360) {
            sndTest.anglePan -= 360;
        }
        if (sndTest.handle != -1) {
            axdriver_SetVoiceAnglePan(sndTest.handle, sndTest.anglePan);
        }
    }
    return 0;
}

s32 dbSoundTestFgmVoiceMax(s32 ev) {
    s32 r = 0;
    if (ev == 4) {
        r = 1;
        sndTest.voiceLimit = 1;
    } else if (ev == 2 || ev == 3) {
        r = 1;
    }
    if (r != 0) {
        axdriver_SetTrackVoiceLimit(2, sndTest.voiceLimit);
    }
    return 0;
}

s32 dbSoundTestFgmStop(s32 ev) {
    if (ev == 1) {
        lbaudio_StopTrackAnyOwner(2);
    }
    return 0;
}

s32 dbSoundTestBgm(s32 ev) {
    if (ev == 4) {
        sndTest.bgm = 0;
        lbaudio_BuildHpsBasenameTable(dbSoundTestBgmNameTable);
    } else if (ev == 1) {
        lbaudio_StopBGM();
        lbaudio_PlayPrimaryBGM(sndTest.bgm);
        lbaudio_AdjustBGMVolume(0xFF);
        sndTest.bgmPitch = 0;
        axdriver_SetAllSlotPitch(0);
    }
    return 0;
}

s32 dbSoundTestBgmPitch(s32 ev) {
    if (ev == 4) {
        sndTest.bgmPitch = 0;
    } else if (ev == 1) {
        if (sndTest.bgmPitch == 0) {
            sndTest.bgmPitch = 1200;
        } else {
            sndTest.bgmPitch = 0;
        }
        axdriver_SetAllSlotPitch(sndTest.bgmPitch);
    }
    return 0;
}

s32 dbSoundTestBgmStop(s32 ev) {
    if (ev == 1) {
        lbaudio_StopBGM();
    }
    return 0;
}

s32 dbSoundTestBankClean(void) {
    return 0;
}

s32 dbSoundTestSoundMode(s32 ev) {
    s32 x;
    if (ev == 4) {
        dbMenuValues[2] = HSD_SynthGetSoundMode();
    }
    x = dbMenuValues[2];
    if (!(x != 1 && x != 0 && x != 2 && x != 3 && x != 4)) {
        HSD_SynthSetSoundMode(x);
    }
    return 0;
}
