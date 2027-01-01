#ifndef GAME_SNDTEST_H
#define GAME_SNDTEST_H

/*
 * the sound-test menu state (dbSoundTestInit..dbSoundTestBgmPitch).
 * one 0x30 state (.bss 0x80557108); members named after the call each menu item feeds: pitch =
 * lbaudio_SetVoicePitch(handle, pitch), pan = HSD_AudioSFXSetPan, surroundPan / anglePan = axdriver_SetVoiceSurroundPan /
 * SetVoiceAnglePan (dbSoundTestFgmRound wraps it into 0..360), voiceLimit = axdriver_SetTrackVoiceLimit(2, ..), bgm =
 * lbaudio_PlayPrimaryBGM's id, bgmPitch = axdriver_SetAllSlotPitch (every stream's pitch; toggled 0 / 1200), kind = the sound set
 * (lbaudio_SetLanguage) whose entries are listed, handle = the playing sfx (-1 none).  The sfx played is
 * (entries[n].group << 16) + fgm, n being the index-th entry of `kind`.
 * the debug menu's item labels (dbSoundTestMenuItems, .data 0x804A13C4) name the values its items
 * edit: "FGM Group" = index (options: the entries' names), "FGM" = fgm (options: that entry's labels), "FGM Pitch" = pitch,
 * "FGM Pan" = pan, "FGM SPan" = surroundPan, "FGM Round" = anglePan, "FGM Voice Max" = voiceLimit, "BGM" = bgm,
 * "Lang" = kind.
 */

#include "types.h"

/* 0x18: one sound group of the test's table: audio/adfgmnametable.dat, root smSoundTestFGMGroupTable
 * (dbSoundTestLoadNameTable loads it; group -1 ends it). a sound id is group << 16 | index, labels[index] its name
 * (sfxid.h spells them all as SFX_*); name is the .ssm bank the group's sounds are in ("pinfo", "menu", "main",
 * "map_heat", ..). */
typedef struct SndTestEntry {
    s32 group;     /* the high half of the group's sound ids */
    s32 kind;      /* compared with SndTest.kind ("Lang"); 1 in every entry */
    s32 file_slot; /* dbSoundTestFgmGroup: the file slot it loads */
    char* name;    /* the bank name: dbSoundTestFgmGroup lists it as an option of "FGM Group" */
    s32 count;     /* the number of sounds: the "FGM" item's range */
    char** labels; /* the sounds' names ("SFX_cs_mv", ..): the "FGM" item's options */
} SndTestEntry;

typedef struct SndTest {
    s32 index;
    s32 fgm; /* the "FGM" item: the sound of the selected group */
    s32 pitch;
    s32 pan;
    s32 surroundPan;
    s32 anglePan;
    s32 voiceLimit;
    s32 bgm;
    s32 bgmPitch;
    s32 kind;
    s32 handle;
    SndTestEntry* entries;
} SndTest;

s32 dbSoundTestBankClean(void);
s32 dbSoundTestBgm(s32 ev);
s32 dbSoundTestBgmPitch(s32 ev);
s32 dbSoundTestBgmStop(s32 ev);
s32 dbSoundTestFgmPan(s32 ev);
s32 dbSoundTestFgmPitch(s32 ev);
s32 dbSoundTestLang(s32 ev);
s32 dbSoundTestFgmGroup(s32 ev);
s32 dbSoundTestFgm(s32 ev);
s32 dbSoundTestFgmRound(s32 ev);
s32 dbSoundTestFgmSPan(s32 ev);
s32 dbSoundTestFgmStop(s32 ev);
s32 dbSoundTestFgmVoiceMax(s32 ev);
s32 dbSoundTestSoundMode(s32 ev);

#endif
