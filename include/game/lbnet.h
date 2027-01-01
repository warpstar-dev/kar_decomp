#ifndef GAME_LBNET_H
#define GAME_LBNET_H

/*
 * lbnet.c (asserts in lbNetExit..lbNetCirculate: "TotalMemorySize == 0", "net_recv->len ==
 * sizeof(LbNetCirculationData)"): the LAN link state, .bss lbNetState (0x1FC bytes).
 * layout = the majority type per offset over the 21 units that viewed it locally; names only where the code says what a field is, the rest keep their offset.
 */

#include "types.h"
#include "sysdolphin/baselib/controllertypes.h"

struct HSD_JObj;
struct LbShadow;

#define LbNetError_None 0

/* 0x19: one linked console: its disc version, then its copy of the unlock bits (GmUnlockBits, 0x18 bytes). */
typedef struct LbNetEntry {
    u8 version;                         /* 0x0: the console's disc version: DVDGetCurrentDiskID()->gameVersion locally
                                         * (lbNetInitLink), the received entry's for the others (lbNetCirculate);
                                         * LbNetState.min_version is their minimum */
    u8 unlock_bits[0x18];               /* 0x1: the console's GmUnlockBits: the LAN menu starts the link with
                                         * lbNetStartNetwork(gmGetUnlockBits(), 0x18), lbNetInitLink copies the 0x18
                                         * bytes into the local entry, lbnet.c circulates them, and the session merge
                                         * ORs every entry's six words into GmGlobal.unlock */
} LbNetEntry;

/* the pad frame each console circulates (lbNetCirculate; lbnet.c's assert "net_recv == NULL || net_recv->len ==
 * sizeof(LbNetCirculationData)", the size is 0x154). */
typedef struct LbNetCirculationEntry {
    /* 0x00 */ HSD_PadData pad;
    /* 0x34 */ u8 a;
    /* 0x35 */ u8 b;
    /* 0x36 */ u8 c;
    /* 0x37 */ u8 d;
    /* 0x38 */ LbNetEntry ent;  /* copied to / from LbNetState.entries */
} LbNetCirculationEntry;
typedef struct LbNetCirculationData {
    /* 0x000 */ s32 hdr;
    /* 0x004 */ LbNetCirculationEntry e[4];
} LbNetCirculationData;
/* a received / sent frame: lap (lbnet.c's "DebugLap == net_recv->lap"), len, then the LbNetCirculationData at +6
 * (unaligned, so it is a byte array here). lbNetEmulateCirculation is one (0x15C). */
typedef struct LbNetPacket {
    /* 0x0 */ u32 lap;
    /* 0x4 */ u16 len;
    /* 0x6 */ u8 data[sizeof(LbNetCirculationData)];
} LbNetPacket;
extern LbNetPacket lbNetEmulateCirculation;
extern u32 DebugLap; /* the lap the next received frame must carry */

/* 0x1FC */
typedef struct LbNetState {
    u8 mutex[0x18];  /* an OSMutex: OSLockMutex(&lbNetState) */
    s32 initialized; /* lbNetInit sets it, lbNetExit / lbNetClearState clear it, lbNetIsInitialized returns it != 0 */
    s32 link_mode;                      /* 0x1C: lbNetInitLink: 2 for gc_count 2, else 1; 0 unlinked (lbNetUnlink,
                                         * lbNetQuitLink, lbNetClearState); the seed sync calls run only while set
                                         * (lbNetRequestSeedSync / lbNetApplySeedSync); getter lbNetGetLinkMode */
    s32 error;                          /* 0x20: lbNetGetError returns it before the LAN library's error (gmlanmenu.c
                                         * asserts "p->error != LbNetError_None" on that result); lbNetSetError sets it
                                         * (11: a disk error), lbNetClearError / lbNetExit / lbNetClearState clear it
                                         * */
    u8 emulate;                         /* 0x24: the "< Lan Emulate >" debug menu's link (lbNetStartEmulate sets it,
                                         * lbNetStartNetwork's LAN link clears it): the pad frame circulates to itself,
                                         * and lbNetGetGcCount / lbNetGetGcIndex return gc_count / local_index instead
                                         * of the LAN library's */
    u8 gc_count;                        /* 0x25: the linked console count: the Lan Emulate menu's "GC Count :" row, or
                                         * the LAN library's member count (lbNetStartNetwork), stored by lbNetInitLink;
                                         * lbNetCirculate loops over it */
    u8 local_index;                     /* 0x26: the Lan Emulate menu's "GC Index :" row, this console's entries[] /
                                         * packet slot: lbNetInitLink stores its version and unlock bits there,
                                         * HSD_PadState.local_gc_index = it; console 0 owns the seeds (lbNetInitLink,
                                         * lbNetRequestSeedSync, lbNetCirculate) */
    u32 frame;    /* unsigned (lbNetCirculate tests it with cmplwi); a frame counter (++ each lbNetCirculate) */
    s32 seed_sync;                      /* 0x2C: the seed resync: 1 requested (lbNetRequestSeedSync), 2 received (lbNetCirculate), 0 once lbNetApplySeedSync applied sync_seed */
    s32 sync_seed;                      /* 0x30: the resync seed: console 0 stores HSD_RandSeed (lbNetRequestSeedSync)
                                         * and sends it as the packet hdr, the others take h.hdr (lbNetCirculate);
                                         * lbNetApplySeedSync writes it back to HSD_RandSeed */
    s32 var_link_ended;
    s32 var_info_sync;                      /* 0x38: as seed_sync for the consoles' version and unlock_bits: 1 waiting, 2 received */
    u8 min_version;                     /* 0x3C: the smallest entries[i].version over the linked consoles (lbNetCirculate; the local version at lbNetInitLink) */
    s32 rand_seed;                      /* 0x40: console 0's *HSD_RandSeedPtr at the link start (lbNetInitLink), sent as
                                         * the hdr; the others take h.hdr (lbNetCirculate); lbNetRestoreRandSeed
                                         * writes it back to HSD_RandSeed */
    LbNetEntry entries[4];
    LbNetCirculationData data;  /* 0xA8 (lbNetCirculate) */
} LbNetState;

extern LbNetState lbNetState;

#ifdef __cplusplus
extern "C" {
#endif
/* the state getters 0x8007B624..0x8007B820 (the definitions' types; the callers spell BOOL as s32). */
BOOL lbNetIsInitialized(void);  /* initialized != 0 */
s32 lbNetGetLinkMode(void);          /* link_mode */
BOOL lbNetIsLinked(void);  /* link_mode != 0 */
void lbNetStartDisconnect(void);
/* definer form (lbnet.c) */
void lbNetStartConnect(u8 expectedCount, u8 waitSeconds);
/* more functions of this file */
void lbNetExit(void);

void* lbNetAlloc(u32 name, s32 size); /* an SOAllocFunc (lbNetInit hands it to LANInitWithConfig) */
void lbNetFree(u32 name, void* p, s32 size); /* an SOFreeFunc */
void lbNetSetError(s32 error);
s32 lbNetGetError(void);
s32 lbNetIsDisconnectFinished(void);

void lbNetClearError(void);
void lbNetInit(void);
s32 fn_lbNetIsReady(void);
s32 lbNetIsDisconnectStarted(void);
s32 lbNetIsConnectFinished(void);
void lbNetJoinConnect(void);
s32 lbNetGetConnectSecondsLeft(void);

void fn_lbNetInitLan(void);

void lbNetUnlink(void);
void lbNetClearState(void);
void lbNetEmulateCirculate(void);
void lbNetInitLink(s32 gc_count, s32 gc_index, u8* unlock_bits, s32 size);

void lbNetRequestSeedSync(void);
void lbNetApplySeedSync(void);
void lbNetRestoreRandSeed(void);
void lbNetQuitLink(void);
s32 lbNetIsNetworkFinished(void);
void lbNetJoinNetwork(void);

struct HSD_GObj;
struct Vec3;
s32 fn_lbNetHasAdapter(void);
void lbNetStartEmulate(s32 gc_count, s32 gc_index, void* unlock_bits, s32 size);
void* lbNetGetUnlockBits(u8 i);
struct OSContext;
u8 lbNetGetGcIndex(void);
u8 lbNetGetGcCount(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
void lbNetStartNetwork(void* unlock_bits, s32 size);
#ifdef __cplusplus
}
#endif

#endif
