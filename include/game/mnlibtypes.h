#ifndef GAME_MNLIBTYPES_H
#define GAME_MNLIBTYPES_H

/* mnlib.c's types and the declarations its definer (src/game/mnlib.c) shares with the callers: the definer includes
 * this header but not mnlib.h, whose other prototypes are spelled in the callers' forms. */

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/sctypes.h"

struct HSD_Archive;

/* Menu GObj user data: 0x1F0 bytes from the mnlib allocator (mnlib_userdata_objalloc_data), zeroed by mnAddElementData.
 * 0x0-0xB (MnObjHead) is mnlib's; from 0xC on each menu keeps its own state (mnpanel.h: the per-scene-set
 * tails, and MnObj, the options menu's generic view). */
typedef struct MnObjHead {
    /* 0x00 */ u8 x0[4];
    /* 0x04 */ s32 kind;        /* mnAddElementData's second argument (hoshi MenuElement_AddData(gobj, element_kind), MenuElementData.kind) */
    /* 0x08 */ u8 visible : 1;  /* mnElementGX draws only while set; set by mnAddElementData and mnShowElement, cleared by mnHideElement */
    /* 0x08 */ u8 x8_b : 7;
    /* 0x09 */ u8 pad9[3];
} MnObjHead; /* size 0xC */

void mnElementGX(HSD_GObj* gobj, u32 pass);
void JObj_AddAnimSetFrameAndRate(HSD_JObj* jobj, s32 a, DynamicModelDesc* anim, f32 frame, f32 rate);
void mnFreeUserData(void* obj);
struct HSD_Archive** mnGetClCheckArchive(void);
void mnUnloadClCheckArchive(void);
struct HSD_Archive** mnGetDialogueArchive(void);
void mnUnloadDialogueArchive(void);
void mnUnloadProgreArchive(void);
struct HSD_Archive** mnGetLanArchive(void);
void mnUnloadLanArchive(void);
struct HSD_Archive** mnGetBestrapArchive(void);
void mnUnloadBestrapArchive(void);

#endif
