#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os/OSInterrupt.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gcpmemcard.h"
#include "game/hvqm4playerdx.h"
#include "msl/stdarg.h"
#include "msl/stdio.h"
#include "msl/runtime.h"
#include "msl/string.h"
#include "dolphin/card.h"

/* one queued memory-card request (0x50): the gcpmemcard_Enqueue* functions fill f4.. and the command f10 */
/* the request ring (16 entries, rd / wr) at the start of the memory-card state, lastResult (0x598) = the last request's result code (0xB from its queueing until it is done) */
static s32 gcpMemCardMountCount[2] = { 0, 0 }; /* CARDMount less CARDUnmount calls per slot */
static s32 gcpMemCardOpenCount;


char String__GCP_MemCard_MOUNT_d_d[0x20] = "[GCP_MemCard] MOUNT[%d]: %d\n";
char String__GCP_MemCard_Preload_Region_FormaterString[0x50] = "[GCP_MemCard] preload [OK] : region[%2d], sector2block[%2d] = %2d, serial : %d\n";
char String__GCP_MemCard_Preload_NG_FormaterString[0x50] = "[GCP_MemCard] preload [NG] : region[%2d], sector2block[%2d] = %2d, serial : %d\n";
char String__GCP_MemCard_icon_sector_d_check_NG[0x28] = "[GCP_MemCard] icon sector[%d] check NG\n";
char String__GCP_MemCard_icon_sector_d_check_OK[0x28] = "[GCP_MemCard] icon sector[%d] check OK\n";
char String__GCP_MemCard_icon_check_failed_preload_NG[0x68] = "[GCP_MemCard] but, icon check failed preload [NG] : region[%2d], sector2block[%2d] = %2d, serial : %d\n";
char String__GCP_MemCard_Free_Sector_error_Cannot_mount[0x34] = "[GCP_MemCard] Free Sector error Cannot mount, %d\n";
char String__GCP_MemCard_Free_Sector_error_Cannot_check[0x34] = "[GCP_MemCard] Free Sector error Cannot check, %d\n";
char String__CCP_MemCard_FreeSector_sdkResult_not_READY[0x40] = "[CCP_MemCard] FreeSector: sdkResult != CARD_RESULT_READY --> 0\n";
char String__CCP_MemCard_FreeSector_d_sectorSize_d[0x30] = "[CCP_MemCard] FreeSector: %d, sectorSize = %d\n";
char String__CCP_MemCard_FreeSector_d_sectorSize_d__1[0x34] = "[CCP_MemCard] ?? FreeSector: %d, sectorSize = %d\n";
char String__GCP_MemCard_Del_Sector2Block_FormaterString[0x48] = "[GCP_MemCard] del  sector2block[%2d] = %d (%2d), serial:%d != %d ,, %d\n";
char String__GCP_MemCard_uniq_sector2block_2d_d_2d[0x34] = "[GCP_MemCard] uniq sector2block[%2d] = %d (%2d)\n";
char String__GCP_MemCard_region_check_d_type_d[0x2C] = "# [GCP_MemCard] region check %d type %d\n";
char String__GCP_MemCard_save_icon_saveSector_d[0x2C] = "[GCP_MemCard] save : icon, saveSector[%d]\n";
char String__Region_0_must_be_GCP_MemRegionTypeDirect[0x2C] = "Region 0 must be GCP_MemRegionTypeDirect\n";
char String__gcpmemcard_c[0x10] = "gcpmemcard.c";
char String__delete_d_file_s[0x18] = "delete [%d] file:%s\n";
char String__GCP_MemCard_save_region_saveSector_serial[0x40] = "[GCP_MemCard] save : region[%2d], saveSector[%2d], serial:%d\n";
char String__GCP_MemCard_save_region_saveSector_serial_sectorsize[0x50] = "[GCP_MemCard] save : region[%2d], saveSector[%2d], serial:%d, sectorsize:%d\n";
char String__GCP_MemCard_save_region_2d_saveSector_2d[0x34] = "[GCP_MemCard] save : region[%2d], saveSector[%2d]\n";
char String__GCP_MemCard_CARDSetStatus[0x20] = "[GCP_MemCard] CARDSetStatus!\n";

GcpMemCardWork gcpMemCardWork __attribute__((aligned(32)));

s32 gcpmemcard_GetLastResult(void)
{
    return gcpMemCardWork.lastResult;
}

s32 gcpmemcard_MountCheckOpenFile(s32 chan) { s32 r = gcpmemcard_MountCard(chan); if (r != 0 && r != 0xA) return r; r = gcpmemcard_CheckCard(chan); if (r != 0) return r; r = gcpmemcard_OpenCurrentSaveFile(); if (r != 0) return r; return r; }

s32 gcpmemcard_MountAndCheckCard(s32 chan) {
    s32 result = gcpmemcard_MountCard(chan);
    if (result != 0 && result != 0xA) {
        return result;
    }
    result = gcpmemcard_CheckCard(chan);
    if (result == 0) {
        return result;
    }
    return result;
}

static inline s32 cardResultToMemCardResult(s32 r) {
    switch (r) {
    case -1:
        return 0xB;
    case -3:
        return 0xE;
    case -2:
        return 0xF;
    case -4:
        return 6;
    case 0:
        return 0;
    case -5:
    case -128:
        return 0xD;
    case -13:
        return 9;
    case -6:
        return 0xA;
    case 1:
    case -14:
    default:
        return 0xC;
    }
}
static inline s32 entryFirstSector(McEntry* e) {
    return e->base;
}
static inline BOOL isSectorUnclaimed(s32 sec) {
    McDesc* desc = gcpMemCardWork.desc;
    McEntry* e = desc->entries;
    s32 k;
    if (sec <= desc->icon->regionCount - 1) {
        return FALSE;
    }
    for (k = 0; k < 16; e++, k++) {
        if (e->mode == 3) {
            break;
        }
        if (e->size > 0) {
            s32 lo;
            s32 mirror = e->mode == 1;
            if (e->mode != 2) {
                s32 hi;
                lo = entryFirstSector(e);
                hi = lo + mirror * e->count - 1;
                if (lo <= sec && sec <= hi) {
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}
static inline s32 readSector(GcpMemCardWork* s, s32 len, s32 offset) {
    McIcon* info = gcpMemCardWork.desc->icon;
    s32 r;
    s32 ss;
    s32 blk;
    ss = gcpmemcard_GetSectorSize(s->chan);
    blk = offset / ss;
    r = cardResultToMemCardResult(CARDRead(&s->fileInfo, s->sectorBuf, len, offset));
    if (r != 0) {
        return r;
    }
    if (blk >= info->regionCount) {
        HSD_Decrypt(s->sectorBuf, ss);
    }
    return r;
}
static s32 gcpmemcard_PreloadSector(s32 i) {
    GcpMemCardWork* s = &gcpMemCardWork;
    s32 sz;
    u8* hdr = s->sector.head;
    s32 err;
    s32 ok;
    s32 region;
    s32 block;
    s32 serial;
    s32 h3;
    s32 h4;

    sz = gcpmemcard_GetSectorSize(s->chan);
    err = readSector(s, sz, i * sz);
    if (err != 0) {
        return err;
    }
    gcpmemcard_DecodeSectorHeader(hdr, &region, &block, &serial, &h3, &h4);
    ok = gcpmemcard_VerifySectorChecksum(s->sectorBuf, sz);
    gcpMemCardWork.serial[i] = serial;
    gcpMemCardWork.sector2block[i] = block;
    gcpMemCardWork.valid[i] = ok;
    if (ok != 0) {
        gcpmemcard_AppendLogf(String__GCP_MemCard_Preload_Region_FormaterString, region, i, block, serial);
    } else {
        gcpmemcard_AppendLogf(String__GCP_MemCard_Preload_NG_FormaterString, region, i, block, serial);
        if (isSectorUnclaimed(i)) {
            s->sector2block[i] |= 0x8000;
        }
    }
    return err;
}

#pragma push
static inline s32 vistOk(s32 i) { return gcpMemCardWork.valid[i]; }
static inline void vistSet(s32 i, s32 serial, s32 block, s32 ok) {
    gcpMemCardWork.serial[i] = serial;
    gcpMemCardWork.sector2block[i] = block;
    gcpMemCardWork.valid[i] = ok;
}
static inline void vistSetAt(GcpMemCardWork* w, s32 serial, s32 block, s32 ok) {
    w->serial[0] = serial;
    w->sector2block[0] = block;
    w->valid[0] = ok;
}
/*
 * Verify the icon sector table: checksum every icon sector into cmpA, compare against the stored checksums (cmpB = the
 * 0x30 bytes that follow the descriptor), then check the last preload region. The body is one inline that takes the
 * function's locals by address, and `ss2` / `en2` are plain copies of `ss` / `en`: both, and opt_lifetimes off, only
 * give the original's registers.
 */
#pragma inline_max_size(10000)
#pragma opt_lifetimes off
static inline void vistVerify(GcpMemCardWork* s, McIcon* info, s32 ss, McEntry* entries, s32* remain, u8** sumA, u8* cmpB, s32* ss2, McEntry** en2, u8* chk, s32* region, s32* block, s32* serial, s32* h3, s32* h4, s32* perr, u8** sumB, u8** hdr, s32* rem) {
    u8* p;
    s32 ofs;
    s32 err;
    s32 len;

    ofs = 0;
    p = *sumA;
    *ss2 = ss;
    *en2 = entries;
    while (*remain >= 0) {
        if (*remain > *ss2) {
            *ss2 = ss;
            *en2 = entries;
            err = readSector(s, ss, ofs);
            if (err != 0) {
                *perr = err;
                return;
            }
            HSD_Checksum(s->sectorBuf, ss, p);
            *remain -= ss;
            ofs += ss;
            p += 0x10;
        } else {
            *ss2 = ss;
            *en2 = entries;
            err = readSector(s, ss, ofs);
            if (err != 0) {
                *perr = err;
                return;
            }
            gcpmemcard_CopyBytes(cmpB, &s->sectorBuf[*remain], 0x30);
            HSD_Checksum(s->sectorBuf, *remain, p);
            *remain = -1;
        }
    }
    info->needs_write = ofs = 0;
    p = (u8*)&gcpMemCardWork;
    *sumB = cmpB;
    for (; ofs < info->regionCount; ofs++) {
        if (gcpmemcard_CompareBytes(*sumA, *sumB, 0x10) != 0) {
            gcpmemcard_AppendLogf(String__GCP_MemCard_icon_sector_d_check_NG, ofs);
            info->needs_write = 1;
            vistSetAt((GcpMemCardWork*)p, 0, ofs, 0);
        } else {
            gcpmemcard_AppendLogf(String__GCP_MemCard_icon_sector_d_check_OK, ofs);
            vistSetAt((GcpMemCardWork*)p, 0, ofs, 1);
        }
        *sumB += 0x10;
        *sumA += 0x10;
        p += 4;
    }
    if ((*en2)->size > 0) {
        *rem = gcpmemcard_CalcIconDataSize(info) % ss;
        len = gcpmemcard_GetFirstChunkSize(*en2, info, ss);
        *hdr = &s->sectorBuf[*rem + 0x10];
        gcpmemcard_DecodeSectorHeader(*hdr, region, block, serial, h3, h4);
        HSD_Checksum(*hdr, len + 0x10, chk);
        vistSet(info->regionCount - 1, *serial, *block, gcpmemcard_CompareBytes(&s->sectorBuf[*rem], chk, 0x10) == 0
            ? (gcpmemcard_AppendLogf(String__GCP_MemCard_Preload_Region_FormaterString, *region, info->regionCount - 1, *block, *serial),
               vistOk(info->regionCount - 1) != 0 ? 1 : (gcpmemcard_AppendLogf(String__GCP_MemCard_icon_check_failed_preload_NG, *region, info->regionCount - 1, *block, *serial), 1))
            : (gcpmemcard_AppendLogf(String__GCP_MemCard_Preload_NG_FormaterString, *region, info->regionCount - 1, *block, *serial), 0));
    }
    *perr = 0;
}
static s32 gcpmemcard_VerifyIconSectorTable(void) {
    u8* sumA;
    McEntry* entries;
    McEntry* en2;
    s32 ss;
    s32 ss2;
    s32 remain;
    GcpMemCardWork* s;
    s32 err;
    u8* sumB;
    u8* hdr;
    s32 rem;
    s32 region;
    s32 block;
    s32 serial;
    s32 h3;
    s32 h4;
    McIcon* info;
    u8 chk[0x10];
    u8 cmpA[0x30];
    u8 cmpB[0x30];

    s = &gcpMemCardWork;
    entries = s->desc->entries;
    info = s->desc->icon;
    ss = gcpmemcard_GetSectorSize(s->chan);
    remain = gcpmemcard_CalcIconDataSize(info) - 0x30;
    gcpmemcard_FillBytes(cmpA, 0, 0x30);
    gcpmemcard_FillBytes(cmpB, 0, 0x30);
    sumA = cmpA;
    vistVerify(s, info, ss, entries, &remain, &sumA, cmpB, &ss2, &en2, chk, &region, &block, &serial, &h3, &h4, &err, &sumB, &hdr, &rem);
    return err;
}
#pragma pop

static inline s32 closeAndUnmountCard(s32 chan)
{
    s32 r = gcpmemcard_CloseCurrentSaveFile(chan);

    if (r != 0) {
        return r;
    }
    gcpMemCardMountCount[chan] -= 1;
    gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
    r = cardResultToMemCardResult(CARDUnmount(chan));
    if (r != 0) {
        return r;
    }
    return r;
}
static inline s32 openSaveFileForPreload(s32 chan)
{
    s32 r = gcpmemcard_MountCard(chan);

    if (r != 0 && r != 10) {
        return r;
    }
    r = gcpmemcard_CheckCard(chan);
    if (r != 0) {
        return r;
    }
    r = gcpmemcard_OpenCurrentSaveFile();
    if (r != 0) {
        return r;
    }
    return r;
}
s32 gcpmemcard_PreloadSaveFile(void)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 chan = base->chan;
    McIcon* info = base->desc->icon;
    s32 r;
    u32 sz;
    u32 n;
    s32 i;

    sz = gcpmemcard_GetSectorSize(chan);
    r = openSaveFileForPreload(chan);
    if (r != 0) {
        return r;
    }
    n = base->stat.length / sz;
    r = gcpmemcard_VerifyIconSectorTable();
    if (r != 0) {
        closeAndUnmountCard(chan);
        return r;
    }
    for (i = info->regionCount; i < (s32)n; i++) {
        r = gcpmemcard_PreloadSector(i);
        if (r != 0) {
            closeAndUnmountCard(chan);
            return r;
        }
    }
    return closeAndUnmountCard(chan);
}

s32 gcpmemcard_DecodeSectorHeader(u8* head, s32* region, s32* block, s32* serial, s32* mode, s32* size)
{
    if (block != NULL) {
        *block = (head[0] << 8) | head[1];
    }
    if (serial != NULL) {
        *serial = head[2];
    }
    if (region != NULL) {
        *region = head[3];
    }
    if (mode != NULL) {
        *mode = (head[4] >> 6) & 3;
    }
    if (size != NULL) {
        *size = head[4] & 0x3F;
        *size = (*size << 8) | head[5];
        *size = (*size << 8) | head[6];
    }
    return 1;
}

inline s32 gcpmemcard_GetSectorSize(s32 i)
{
    GcpMemCardWork* b = &gcpMemCardWork;

    if (i < 0 || i > 1) {
        i = 0;
    }
    return b->slot[i].sectorSize;
}

s32 gcpmemcard_GetSlotResult(s32 i)
{
    GcpMemCardWork* b = &gcpMemCardWork;

    if (i < 0 || i > 1) {
        i = 0;
    }
    return b->slot[i].result;
}

s32 gcpmemcard_GetSlotProbeResult(s32 i)
{
    GcpMemCardWork* b = &gcpMemCardWork;

    if (i < 0 || i > 1) {
        i = 0;
    }
    return b->slot[i].probeResult;
}

s32 gcpmemcard_GetState(void)
{
    OSMutex* m = &gcpMemCardWork.mutex[0];
    s32 r;

    OSLockMutex(m);
    r = gcpMemCardWork.state;
    OSUnlockMutex(m);
    return r;
}

inline s32 gcpmemcard_GetFirstChunkSize(McEntry* e, McIcon* icon, s32 ss)
{
    s32 x = e->size;
    s32 y = gcpmemcard_GetFirstSectorRoom(icon, ss);

    if (x >= y) {
        x = y;
    }
    return x;
}

inline s32 gcpmemcard_GetFirstSectorRoom(McIcon* icon, s32 ss)
{
    return ss - (gcpmemcard_CalcIconDataSize(icon) % ss + 0x20);
}

void gcpmemcard_RefreshLinearRegionState(s32 region)
{
    GcpMemCardWork* mc = &gcpMemCardWork;
    s32 last = 0;
    McEntry* regions = mc->desc->entries;
    McIcon* desc = mc->desc->icon;
    s32 chan = mc->chan;
    s32 i;
    s32 idx;

    if (region == 0) {
        i = desc->regionCount;
        idx = i - 1;
        if (mc->valid[idx] == 0) {
            regions[region].state[chan] = 2;
            regions[region].serial[chan] = 0;
            return;
        }
        last = mc->serial[i - 1];
    }
    for (i = 0; i < regions[region].count; i++) {
        idx = i + regions[region].base;
        if ((i > 0 || region == 0) && last != mc->serial[idx]) {
            regions[region].state[chan] = 2;
            regions[region].serial[chan] = 0;
            return;
        }
        last = mc->serial[idx];
        if (gcpMemCardWork.valid[idx] == 0) {
            regions[region].state[chan] = 2;
            regions[region].serial[chan] = 0;
            return;
        }
    }
    regions[region].state[chan] = 0;
    regions[region].serial[chan] = last;
}

static inline s32 rmVal(s32 sec) { s32 v = gcpMemCardWork.valid[sec]; return v; }
static inline McEntry* getEntries(GcpMemCardWork* s) { return s->desc->entries; }
static s32 gcpmemcard_ResolveMirrorRegionSide(s32 idx) {
    GcpMemCardWork* s = &gcpMemCardWork;
    McEntry* ents = getEntries(s);
    s32 seq[2] = { -1, -1 };
    s32 ok[2] = { 1, 1 };
    McEntry* e = &ents[idx];
    s32 k;
    s32 j;

    for (k = 0; k < 2; k++) {
        for (j = 0; j < e->count; j++) {
            s32 sec = (e->base + k * e->count) + j;
            if (rmVal(sec) == 0) {
                ok[k] = 0;
                seq[k] = -1;
                break;
            }
            if (j > 0 && s->serial[sec] != seq[k]) {
                ok[k] = 0;
                seq[k] = -1;
                break;
            }
            seq[k] = s->serial[sec];
        }
    }
    if (ok[0] != 0 && ok[1] != 0) {
        if (seq[0] == seq[1]) {
            return 0;
        }
        return gcpmemcard_CompareSerial(seq[0], seq[1]) > 0 ? 1 : 2;
    }
    if (ok[0] != 0 && ok[1] == 0) {
        return 1;
    }
    if (ok[0] == 0 && ok[1] != 0) {
        return 2;
    }
    return -1;
}

void gcpmemcard_RefreshRemappedRegionState(s32 chan)
{
    GcpMemCardWork* mc;
    McEntry* ents;
    s32 i;
    s32 j;
    s32 best[2];
    s32 a;
    s32 lo;
    s32 hi;
    s32 cnt[256];
    s32 k;
    s32 m;
    s32 found;
    s32 b;

    mc = &gcpMemCardWork;
    found = 0;
    k = mc->chan;
    ents = mc->desc->entries;
    if (chan == 0) {
        lo = ents[chan].base - 1;
        hi = ents[chan].base - 1 + ents[chan].count;
    } else {
        lo = ents[chan].base;
        hi = ents[chan].base + ents[chan].count - 1;
    }
    best[0] = -1;
    best[1] = -1;
    for (i = 0; i < 256; i++) {
        cnt[i] = 0;
    }
    ents[chan].state[k] = 0;
    for (j = 0; j < 0x7FB; j++) {
        if (mc->valid[j] != 0) {
            if (lo <= mc->sector2block[j] && mc->sector2block[j] <= hi) {
                cnt[mc->serial[j % 256]]++;
            }
        } else {
            s32 v = mc->sector2block[j] & ~0x8000;
            if (lo <= v && v <= hi) {
                found = 1;
            }
        }
    }
    for (j = 0; j < 256; j++) {
        if (cnt[j] < ents[chan].count) {
            continue;
        }
        if (i == 0 && cnt[j] == ents[chan].count) {
            continue;
        }
        if (best[0] < 0) {
            best[0] = j;
        } else if (best[1] < 0) {
            if (gcpmemcard_CompareSerial(best[0], j) <= 0) {
                best[1] = best[0];
                best[0] = j;
            } else {
                best[1] = j;
            }
        } else {
            if (gcpmemcard_CompareSerial(best[0], best[1]) <= 0) {
                a = best[1];
                b = best[0];
            } else {
                a = best[0];
                b = best[1];
            }
            if (gcpmemcard_CompareSerial(a, j) <= 0) {
                b = a;
                a = j;
            } else if (gcpmemcard_CompareSerial(b, j) <= 0) {
                b = j;
            }
            best[0] = a;
            best[1] = b;
        }
    }
    if (best[0] < 0) {
        ents[chan].serial[k] = 0;
        ents[chan].state[k] = 2;
        return;
    }
    if (found || cnt[(best[0] + 1) % 256] != 0) {
        ents[chan].state[k] = 3;
    }
    for (j = 0; j < 0x7FB; j++) {
        if (lo <= mc->sector2block[j] && mc->sector2block[j] <= hi && mc->serial[j] != best[0]) {
            mc->sector2block[j] |= 0x8000;
            gcpmemcard_AppendLogf(String__GCP_MemCard_Del_Sector2Block_FormaterString,
                        j, mc->sector2block[j], mc->sector2block[j] & 0x7FFF, mc->serial[j], best[0], best[1]);
        }
    }
    if (cnt[best[0]] > ents[chan].count) {
        for (i = 0; i < 0x7FB; i++) {
            if (lo <= mc->sector2block[i] && mc->sector2block[i] <= hi) {
                for (m = i + 1; m < 0x7FB; m++) {
                    if (mc->sector2block[i] == mc->sector2block[m]) {
                        mc->sector2block[m] |= 0x8000;
                        gcpmemcard_AppendLogf(String__GCP_MemCard_uniq_sector2block_2d_d_2d,
                                    m, mc->sector2block[m], mc->sector2block[m] & 0x7FFF);
                    }
                }
            }
        }
    }
    ents[chan].serial[k] = best[0];
}

s32 gcpmemcard_MountCard(s32 chan)
{
    s32 var;
    s32 r;

    gcpMemCardMountCount[chan] += 1;
    gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
    r = CARDMount(chan, gcpMemCardWork.workArea, 0);
    var = cardResultToMemCardResult(r);
    if (r != 0 && r != -6) {
        gcpMemCardMountCount[chan] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
        CARDUnmount(chan);
        return var;
    }
    return var;
}

s32 gcpmemcard_CheckCard(s32 chan)
{
    s32 r = CARDCheck(chan);
    s32 var;

    switch (r) {
    case -1:
        var = 0xB;
        break;
    case -3:
        var = 0xE;
        break;
    case -2:
        var = 0xF;
        break;
    case -4:
        var = 6;
        break;
    case 0:
        var = 0;
        break;
    case -5:
    case -128:
        var = 0xD;
        break;
    case -13:
        var = 9;
        break;
    case -6:
        var = 0xA;
        break;
    case 1:
    case -14:
    default:
        var = 0xC;
        break;
    }

    if (var != 0) {
        gcpMemCardMountCount[chan] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
        CARDUnmount(chan);
        return var;
    }
    return var;
}

s32 gcpmemcard_OpenCurrentSaveFile(void)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 t31 = base->chan;
    s32 var;
    s32 r;
    s32 old;

    r = CARDOpen(t31, base->desc->fileName, &base->fileInfo);

    switch (r) {
    case -1: var = 0xB; break;
    case -3: var = 0xE; break;
    case -2: var = 0xF; break;
    case -4: var = 6; break;
    case 0: var = 0; break;
    case -5:
    case -128: var = 0xD; break;
    case -13: var = 9; break;
    case -6: var = 0xA; break;
    case 1:
    case -14:
    default: var = 0xC; break;
    }

    if (var != 0) {
        gcpMemCardMountCount[t31] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, t31, gcpMemCardMountCount[t31]);
        CARDUnmount(t31);
        return var;
    }

    old = gcpMemCardOpenCount;
    gcpMemCardOpenCount = old + 1;
    CARDGetStatus(t31, base->fileInfo.fileNo, &base->stat);

    if ((u32)(base->stat.commentAddr + 0x10000) == 0xFFFF ||
        (u32)(base->stat.iconAddr + 0x10000) == 0xFFFF) {
        if (gcpmemcard_CloseCurrentSaveFile(t31) == 0) {
            gcpMemCardMountCount[t31] -= 1;
            gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, t31, gcpMemCardMountCount[t31]);
            CARDUnmount(t31);
        }
        return 5;
    }
    return var;
}

s32 gcpmemcard_FormatCard(void)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 chan_raw = base->chan;
    s32 chan_clamped = chan_raw;
    s32 status;
    s32 code;

    if ((chan_clamped < 0) || (chan_clamped > 1)) {
        chan_clamped = 0;
    }
    status = base->slot[chan_clamped].result;

    if (status == 0xE) {
        gcpMemCardMountCount[chan_raw] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan_raw, gcpMemCardMountCount[chan_raw]);
        CARDUnmount(chan_raw);
        return status;
    }

    gcpMemCardMountCount[chan_raw] += 1;
    gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan_raw, gcpMemCardMountCount[chan_raw]);

    code = CARDMount(chan_raw, base->workArea, 0);
    switch (code) {
    case -1: code = 0xB; break;
    case -3: code = 0xE; break;
    case -2: code = 0xF; break;
    case -4: code = 0x6; break;
    case 0: code = 0x0; break;
    case -5:
    case -128: code = 0xD; break;
    case -13: code = 0x9; break;
    case -6: code = 0xA; break;
    case -14:
    case 1:
    default: code = 0xC; break;
    }
    if (code == 9) {
        code = 0xA;
    }

    if ((code != 0) && (code != 0xA)) {
        gcpMemCardMountCount[chan_raw] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan_raw, gcpMemCardMountCount[chan_raw]);
        CARDUnmount(chan_raw);
        return code;
    }

    code = CARDFormat(chan_raw);
    switch (code) {
    case -1: code = 0xB; break;
    case -3: code = 0xE; break;
    case -2: code = 0xF; break;
    case -4: code = 0x6; break;
    case 0: code = 0x0; break;
    case -5:
    case -128: code = 0xD; break;
    case -13: code = 0x9; break;
    case -6: code = 0xA; break;
    case -14:
    case 1:
    default: code = 0xC; break;
    }

    if (code != 0) {
        gcpMemCardMountCount[chan_raw] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan_raw, gcpMemCardMountCount[chan_raw]);
        CARDUnmount(chan_raw);
        return code;
    }
    gcpMemCardMountCount[chan_raw] -= 1;
    gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan_raw, gcpMemCardMountCount[chan_raw]);
    CARDUnmount(chan_raw);
    return code;
}

#define __bi1 __bi1_435C

static inline s32 clampN(s32 n, s32 ss, McIcon* info) { s32 lim = ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20); if (n >= lim) { n = lim; } return n; }
static inline void mkHdr(u8* hdr, s32 h, s32 l, s32 val, u32 size) {
    gcpmemcard_FillBytes(hdr, 0, 0x10);
    hdr[0] = h;
    hdr[1] = l;
    hdr[2] = val;
    hdr[3] = 0;
    hdr[4] = (size & 0x3F0000) >> 16;
    hdr[5] = size >> 8;
    hdr[6] = size;
}
static inline void encChk(GcpMemCardWork* base, s32 off) {
    McIcon* inf = gcpMemCardWork.desc->icon;
    s32 ss = gcpmemcard_GetSectorSize(base->chan);
    s32 blk = off / ss;
    if (blk >= inf->regionCount) {
        HSD_Encrypt(base->sectorBuf, ss);
    }
}
static inline s32 getEntrySerial(s32 i, s32 chan) {
    McEntry* ents = gcpMemCardWork.desc->entries;
    if (ents[i].state[chan] == 0 || ents[i].state[chan] == 3) {
        return ents[i].serial[chan];
    }
    return 0;
}
static inline s32 writeSectorPlain(GcpMemCardWork* base, s32 secSize, s32 off) {
    s32 r;
    r = cardResultToMemCardResult(CARDWrite(&base->fileInfo, base->sectorBuf, secSize, off));
    if (r != 0) {
        return r;
    }
    return r;
}

static inline s32 __bi1(GcpMemCardWork* base, s32 chan) {
    s32 secSize;
    s32 c;
    c = chan;
    if (c < 0 || c > 1) {
        c = 0;
    }
    secSize = base->slot[c].sectorSize;
    return secSize;
}
static s32 gcpmemcard_WriteIconSectorTable(void)
{
    GcpMemCardWork* base;
    s32 chan;
    s32 secSize;
    s32 last;
    s32 blk;
    McIcon* info2;
    s32 hi;
    s32 lo;
    s32 nBlocks;
    u8* sum;
    McEntry* stat;
    McIcon* info;
    s32 i;
    s32 remain;
    u8* src;
    s32 ret;
    s32 room;
    u8* dst;
    s32 n;
    u8* tag;
    s32 ss2;
    s32 code;
    u8 hdr[0x30];
    u8 buf[0x2000] __attribute__((aligned(32)));
    base = &gcpMemCardWork;
    chan = base->chan;
    stat = base->desc->entries;
    info = base->desc->icon;

    secSize = __bi1(base, chan);
    remain = info->iconSize;
    nBlocks = info->regionCount;
    src = info->icon;
    gcpmemcard_FillBytes(hdr, 0, 0x30);
    last = nBlocks - 1;
    hi = (last >> 8) & 0xFF;
    lo = last & 0xFF;
    for (i = 0; i < nBlocks; i++) {
        room = secSize;
        dst = base->sectorBuf;
        if (i == 0) {
            gcpmemcard_CopyBytes(dst, base->desc, 0x40);
            dst += 0x40;
            room = secSize - 0x40;
            gcpmemcard_CopyBytes(dst, info->banner, info->bannerSize);
            dst += info->bannerSize;
            room -= info->bannerSize;
        }
        if (remain != 0) {
            if (remain <= room) {
                gcpmemcard_CopyBytes(dst, src, remain);
                room -= remain;
                dst += remain;
                src += remain;
                remain = 0;
                HSD_Checksum(base->sectorBuf, secSize - room, hdr + i * 0x10);
            } else {
                gcpmemcard_CopyBytes(dst, src, room);
                dst += room;
                src += room;
                remain -= room;
                HSD_Checksum(base->sectorBuf, secSize, hdr + i * 0x10);
            }
        }
        if (remain == 0) {
            gcpmemcard_CopyBytes(dst, hdr, 0x30);
            if (stat->size > 0) {
                n = clampN(stat->size, secSize, info);
                sum = dst + 0x30;
                tag = dst + 0x40;
                info2 = gcpMemCardWork.desc->icon;
                ss2 = gcpmemcard_GetSectorSize(base->chan);
                blk = (last * secSize) / ss2;
                code = cardResultToMemCardResult(CARDRead(&base->fileInfo, buf, secSize, (last * secSize)));
                switch (code) {
                case 0:
                    if (blk >= info2->regionCount) {
                        HSD_Decrypt(buf, ss2);
                    }
                    break;
                }
                if (code != 0) {
                    return code;
                }
                gcpmemcard_CopyBytes(dst + 0x50, buf + gcpmemcard_CalcIconDataSize(info) % secSize + 0x20, n);
                mkHdr(tag, hi, lo, getEntrySerial(0, chan), stat->size);
                HSD_Checksum(tag, n + 0x10, sum);
            }
        }
        gcpmemcard_AppendLogf(String__GCP_MemCard_save_icon_saveSector_d, i);
        encChk(base, i * secSize);
        ret = writeSectorPlain(base, secSize, i * secSize);
        if (ret != 0) {
            return ret;
        }
        if (i == last) {
            gcpMemCardWork.serial[i] = getEntrySerial(0, chan);
            gcpMemCardWork.sector2block[i] = i;
            gcpMemCardWork.valid[i] = 1;
        } else {
            gcpMemCardWork.serial[i] = 0;
            gcpMemCardWork.sector2block[i] = i;
            gcpMemCardWork.valid[i] = 1;
        }
    }
    return ret;
}

static inline s32 findBlockSector(s32 seq) {
    GcpMemCardWork* g = &gcpMemCardWork;
    s32 k;
    for (k = 0; k < GCP_MEMCARD_SECTORS; k++) {
        if (g->sector2block[k] == seq) {
            return k;
        }
    }
    return -1;
}
static inline s32 cardReadSector(GcpMemCardWork* s, s32 chan, s32 len, s32 offset) {
    McIcon* info;
    s32 r;
    s32 ss;
    s32 blk;
    info = gcpMemCardWork.desc->icon;
    ss = gcpmemcard_GetSectorSize(chan);
    blk = offset / ss;
    r = cardResultToMemCardResult(CARDRead(&s->fileInfo, s->sectorBuf, len, offset));
    if (r != 0) {
        return r;
    }
    if (blk >= info->regionCount) {
        HSD_Decrypt(s->sectorBuf, ss);
    }
    return r;
}
static s32 gcpmemcard_ReadValidateRegionPayload(s32 i) {
    s32 ret;
    s32 avail;
    u8* dst;
    s32 remain;
    s32 n;
    GcpMemCardWork* s;
    s32 ss;
    McIcon* info;
    McEntry* ents;
    s32 err;
    s32 j;
    s32 sec;
    s32 side;
    GcpMemCardSector* rec;
    u8* q;
    GcpMemCardSector* buf;
    u8 cksum[16];
    u8 hdr[32];

    ret = 0;
    s = &gcpMemCardWork;
    ents = s->desc->entries;
    info = s->desc->icon;
    ss = gcpmemcard_GetSectorSize(s->chan);
    dst = ents[i].data;
    avail = ss - 0x20;
    remain = ents[i].size;
    if (i == 0) {
        n = gcpmemcard_GetFirstChunkSize(ents, info, ss);
        rec = (GcpMemCardSector*)&s->sectorBuf[gcpmemcard_CalcIconDataSize(info) % ss];
        q = rec->head;
        err = cardReadSector(s, s->chan, ss, (info->regionCount - 1) * ss);
        if (err != 0) {
            return err;
        }
        HSD_Checksum(q, n + 0x10, cksum);
        if (gcpmemcard_CompareBytes(rec->checksum, cksum, 0x10) != 0) {
            return 2;
        }
        gcpmemcard_CopyBytes(dst, rec->data, n);
        dst += n;
        remain -= n;
    }
    for (j = 0; j < ents[i].count; j++) {
        buf = &s->sector;
        if (ents[i].mode == 1) {
            side = gcpmemcard_ResolveMirrorRegionSide(i);
            if (side > 0) {
                ret = 3;
                side--;
            }
            if (side < 0) {
                return 2;
            }
            sec = ents[i].base + side * ents[i].count + j;
        } else if (ents[i].mode == 0) {
            sec = j + ents[i].base;
        } else {
            sec = findBlockSector(j + ents[i].base);
            if (sec < 0) {
                return 2;
            }
        }
        err = cardReadSector(s, s->chan, ss, sec * ss);
        if (err != 0) {
            return err;
        }
        gcpmemcard_CopyBytes(hdr, buf, 0x20);
        if (gcpmemcard_VerifySectorChecksum(s->sectorBuf, ss) == 0) {
            return 2;
        }
        if (remain <= avail) {
            gcpmemcard_CopyBytes(dst, buf->data, remain);
            dst += remain;
            remain = 0;
        } else {
            gcpmemcard_CopyBytes(dst, buf->data, avail);
            dst += avail;
            remain -= avail;
        }
    }
    return ret;
}

static inline s32 firstRegionOffset(McIcon* info, s32 ss) { return gcpmemcard_CalcIconDataSize(info) % ss + 0x20; }
static inline s32 getCurChan(GcpMemCardWork* s) {
    return s->chan;
}
/* returns its argument; it only affects the register use of the caller */
static inline s32 sizeOf_80454E8C(s32 size) { return size; }
static s32 gcpmemcard_CompareRegionPayload(s32 i, s32* result) {
    GcpMemCardWork* s;
    McEntry* ents;
    McIcon* info;
    s32 chan;
    u8* src;
    s32 avail;
    s32 remain;
    s32 ss;
    s32 err;
    s32 j;
    s32 sec;
    s32 side;
    s32 n;

    s = &gcpMemCardWork;
    ents = s->desc->entries;
    info = s->desc->icon;
    chan = getCurChan(s);
    src = ents[i].data;
    ss = gcpmemcard_GetSectorSize(chan);
    remain = sizeOf_80454E8C(ents[i].size);
    avail = ss - 0x20;
    if (ents[i].state[chan] == 2) {
        *result = 2;
        return 0;
    }
    if (i == 0) {
        err = cardReadSector(s, chan, ss, (info->regionCount - 1) * ss);
        if (err != 0) {
            *result = err;
            return 2;
        }
        n = firstRegionOffset(info, ss);
        if (gcpmemcard_CompareBytes(src, s->sectorBuf + n, ss - firstRegionOffset(info, ss)) != 0) {
            *result = err;
            return 0;
        }
        src += ss - firstRegionOffset(info, ss);
        remain -= ss - firstRegionOffset(info, ss);
    }
    for (j = 0; j < ents[i].count; j++) {
        if (ents[i].mode == 1) {
            side = gcpmemcard_ResolveMirrorRegionSide(i);
            if (side > 0) {
                *result = 3;
                return 0;
            }
            if (side < 0) {
                *result = 2;
                return 0;
            }
            sec = ents[i].base + side * ents[i].count + j;
        } else if (ents[i].mode == 0) {
            sec = j + ents[i].base;
        } else {
            sec = findBlockSector(j + ents[i].base);
            if (sec < 0) {
                *result = 2;
                return 0;
            }
        }
        err = cardReadSector(s, s->chan, ss, sec * ss);
        if (err != 0) {
            *result = err;
            return 2;
        }
        if (remain <= avail) {
            n = remain;
        } else {
            n = avail;
            remain -= avail;
        }
        if (gcpmemcard_CompareBytes(s->sectorBuf + 0x20, src, n) != 0) {
            *result = err;
            return 0;
        }
        src += n;
    }
    *result = err;
    return 1;
}

static inline s32 cardWriteSector(GcpMemCardWork* s, s32 len, s32 offset) {
    s32 r;
    s32 ss;
    s32 blk;
    McIcon* info = gcpMemCardWork.desc->icon;
    ss = gcpmemcard_GetSectorSize(s->chan);
    blk = offset / ss;
    if (blk >= info->regionCount) {
        HSD_Encrypt((u8*)s->sectorBuf, ss);
    }
    r = cardResultToMemCardResult(CARDWrite(&s->fileInfo, s->sectorBuf, len, offset));
    if (r != 0) {
        return r;
    }
    return r;
}
static inline void cardMakeHeader(u8* hdr, u16 seq, u8 val, u8 idx, s32 mode, s32 size) {
    gcpmemcard_FillBytes(hdr, 0, 0x10);
    hdr[0] = seq >> 8;
    hdr[4] = ((mode << 6) & 0xC0) | ((size >> 16) & 0x3F);
    hdr[1] = seq;
    hdr[2] = val;
    hdr[3] = idx;
    hdr[5] = (size >> 8) & 0xFF;
    hdr[6] = size & 0xFF;
}
static inline s32 cardNextSerial(s32 i, s32 chan) {
    McEntry* ents = gcpMemCardWork.desc->entries;
    if (ents[i].state[chan] == 0 || ents[i].state[chan] == 3) {
        ents[i].serial[chan] = (ents[i].serial[chan] + 1) % 256;
        return ents[i].serial[chan];
    }
    return 0;
}
static s32 gcpmemcard_WriteMirrorRegionPayload(s32 i) {
    GcpMemCardWork* s;
    McEntry* ents;
    s32 chan;
    s32 ss;
    u8 v8;
    u8* buf;
    u8 i8;
    McEntry* e;
    s32 serial;
    s32 side;
    s32 alt;
    s32 j;
    s32 k;
    u8* src;
    s32 seq;
    s32 avail;
    s32 size;
    u8* hdr;
    u8* data;
    s32 r;

    s = &gcpMemCardWork;
    ents = s->desc->entries;
    chan = s->chan;
    ss = gcpmemcard_GetSectorSize(chan);
    buf = s->sectorBuf;
    hdr = s->sector.head;
    avail = ss - 0x20;
    serial = cardNextSerial(i, chan);
    side = gcpmemcard_ResolveMirrorRegionSide(i);
    if (side > 0) {
        side--;
    }
    if (side < 0) {
        alt = 0;
    } else {
        alt = side == 0;
    }
    e = &ents[i];
    v8 = serial;
    i8 = i;
    for (k = 0; k < 2; k++) {
        src = e->data;
        for (j = 0; j < e->count; j++) {
            seq = e->base + alt * e->count + j;
            size = e->size;
            if (size > 0) {
                data = s->sectorBuf;
                gcpmemcard_FillBytes(data, 0, 0x20);
                data += 0x20;
                if (size <= avail) {
                    gcpmemcard_CopyBytes(data, src, size);
                    data += size;
                    src += size;
                    gcpmemcard_FillBytes(data, 0, avail - size);
                } else {
                    gcpmemcard_CopyBytes(data, src, avail);
                    src += avail;
                }
                cardMakeHeader(hdr, seq, v8, i8, e->mode, e->size);
                HSD_Checksum(hdr, avail + 0x10, buf);
                gcpmemcard_AppendLogf(String__GCP_MemCard_save_region_saveSector_serial, i, seq, serial);
                r = cardWriteSector(s, ss, seq * ss);
                if (r != 0) {
                    return r;
                }
                gcpMemCardWork.serial[seq] = serial;
                gcpMemCardWork.sector2block[seq] = seq;
                gcpMemCardWork.valid[seq] = 1;
            }
        }
        alt = alt == 0;
    }
    return 0;
}

static inline void cardMakeHeader_804557AC(u8* hdr, u16 seq, s32 val, s32 idx, s32 mode, s32 size) {
    gcpmemcard_FillBytes(hdr, 0, 0x10);
    hdr[0] = seq >> 8;
    hdr[2] = val & 0xFF;
    hdr[4] = ((mode << 6) & 0xC0) | ((size >> 16) & 0x3F);
    hdr[1] = seq;
    hdr[3] = idx & 0xFF;
    hdr[5] = (size >> 8) & 0xFF;
    hdr[6] = size & 0xFF;
}
static inline s32 cardFindFreeSector(McEntry* e) {
    GcpMemCardWork* g = &gcpMemCardWork;
    s32 first = e->base;
    s32 last = first + e->count - 1;
    s32 sec;
    for (sec = 0; sec < GCP_MEMCARD_SECTORS; sec++) {
        if (isSectorUnclaimed(sec) && (g->sector2block[sec] & 0x8000)) {
            s32 b = g->sector2block[sec] & ~0x8000;
            if (first <= b && b <= last) {
                return sec;
            }
        }
    }
    for (sec = 0; sec < GCP_MEMCARD_SECTORS; sec++) {
        if (isSectorUnclaimed(sec) && (g->sector2block[sec] & 0x8000)) {
            return sec;
        }
    }
    return -1;
}
static s32 gcpmemcard_WriteRemappedRegionPayload(s32 i) {
    s32* up;
    s32* p;
    u8* src;
    s32 remain;
    s32 avail;
    u8* hdr;
    s32 j;
    s32 sec;
    s32 seq;
    GcpMemCardWork* s;
    s32 used[GCP_MEMCARD_SECTORS];
    McEntry* ents;
    s32 chan;
    s32 ss;
    s32 moved;
    u8* buf;
    s32 serial;
    s32 r;

    s = &gcpMemCardWork;
    ents = s->desc->entries;
    src = ents[i].data;
    remain = ents[i].size;
    chan = s->chan;
    ss = gcpmemcard_GetSectorSize(chan);
    moved = 0;
    buf = s->sectorBuf;
    hdr = s->sector.head;
    avail = ss - 0x20;
    serial = cardNextSerial(i, chan);
    p = used;
    up = p;
    for (j = 0; j < ents[i].count; up++, j++) {
        seq = j + ents[i].base;
        sec = cardFindFreeSector(&ents[i]);
        if (sec < 0) {
            moved = 1;
            sec = findBlockSector(seq);
            if (sec < 0) {
                return 5;
            }
        }
        *up = findBlockSector(seq);
        if (*up < 0) {
            *up = sec;
            moved = 1;
        }
        if (remain > 0) {
            u8* data;
            data = s->sectorBuf;
            gcpmemcard_FillBytes(data, 0, 0x20);
            data += 0x20;
            if (remain <= avail) {
                gcpmemcard_CopyBytes(data, src, remain);
                data += remain;
                src += remain;
                gcpmemcard_FillBytes(data, 0, avail - remain);
                remain = 0;
            } else {
                gcpmemcard_CopyBytes(data, src, avail);
                src += avail;
                remain -= avail;
            }
            cardMakeHeader_804557AC(hdr, seq, serial, i, ents[i].mode, ents[i].size);
            HSD_Checksum(hdr, avail + 0x10, buf);
            gcpmemcard_AppendLogf(String__GCP_MemCard_save_region_saveSector_serial_sectorsize, i, sec, serial, ss);
            r = cardWriteSector(s, ss, sec * ss);
            if (r != 0) {
                return r;
            }
            gcpMemCardWork.serial[sec] = serial;
            gcpMemCardWork.sector2block[sec] = seq;
            gcpMemCardWork.valid[sec] = 1;
        }
    }
    if (!moved) {
        j = 0;
        while (j < ents[i].count) {
            s32 k = *p++;
            j++;
            s->sector2block[k] |= 0x8000;
        }
    } else {
        gcpmemcard_RefreshRemappedRegionState(i);
    }
    return 0;
}

s32 gcpmemcard_WriteLinearRegionPayload(s32 i) {
    McEntry* ents;
    u8 v8;
    s32 chan;
    u8 i8;
    McEntry* e;
    McIcon* info;
    u8* src;
    s32 ss;
    s32 avail;
    u8* buf;
    u8* hdr;
    GcpMemCardWork* s;
    s32 j;
    s32 val;
    s32 remain;
    s32 ret;
    s32 seq;
    u8* data;

    s = &gcpMemCardWork;
    ents = getEntries(s);
    info = s->desc->icon;
    chan = s->chan;
    src = ents[i].data;
    ss = gcpmemcard_GetSectorSize(chan);
    buf = s->sectorBuf;
    hdr = s->sector.head;
    avail = ss - 0x20;
    if (i != 0 && (ents[i].state[chan] == 0 || ents[i].state[chan] == 3)) {
        ents[i].serial[chan] = (ents[i].serial[chan] + 1) % 256;
    }
    val = getEntrySerial(i, chan);
    e = &ents[i];
    v8 = val;
    i8 = i;
    for (j = 0; j < e->count; j++) {
        seq = j + e->base;
        remain = e->size;
        if (i == 0) {
            src += ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20);
            remain -= ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20);
        }
        if (remain > 0) {
            data = s->sectorBuf;
            gcpmemcard_FillBytes(data, 0, 0x20);
            data += 0x20;
            if (remain <= avail) {
                gcpmemcard_CopyBytes(data, src, remain);
                data += remain;
                src += remain;
                gcpmemcard_FillBytes(data, 0, avail - remain);
            } else {
                gcpmemcard_CopyBytes(data, src, avail);
                src += avail;
            }
            cardMakeHeader(hdr, seq, v8, i8, e->mode, e->size);
            HSD_Checksum(hdr, avail + 0x10, buf);
            gcpmemcard_AppendLogf(String__GCP_MemCard_save_region_saveSector_serial, i, seq, val);
            ret = cardWriteSector(s, ss, seq * ss);
            if (ret != 0) {
                return ret;
            }
            gcpMemCardWork.serial[seq] = val;
            gcpMemCardWork.sector2block[seq] = seq;
            gcpMemCardWork.valid[seq] = 1;
        }
    }
    return 0;
}

/* sector header: sequence number, region 0's write counter and the region size */
static inline void cardMakeFirstRegionHeader(u8* hdr, u32 seq, s32 val, u32 size) {
    gcpmemcard_FillBytes(hdr, 0, 0x10);
    hdr[0] = seq >> 8;
    hdr[1] = seq;
    hdr[2] = val;
    hdr[3] = 0;
    hdr[4] = (size >> 16) & 0x3F;
    hdr[5] = size >> 8;
    hdr[6] = size;
}
static inline McIcon* getIconDesc(GcpMemCardWork* s) {
    return s->desc->icon;
}

/* the part of region 0 that fits behind the save descriptor in its sector */
static inline s32 clampToFirstSector(s32 n, McIcon* info, s32 ss) {
    s32 avail = ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20);
    if (n >= avail) {
        n = avail;
    }
    return n;
}

/* writes the head of region 0 (with its write counter) into the save descriptor's sector, then the rest of the region */
static s32 gcpmemcard_WriteFirstRegionPayload(void) {
    GcpMemCardWork* s = &gcpMemCardWork;
    s32 len;
    McIcon* info = getIconDesc(s);
    s32 size;
    McEntry* cb = s->desc->entries;
    s32 cnt;
    GcpMemCardSector* rec;
    s32 chan = s->chan;
    u8* src;
    s32 r;
    u32 blk;
    u8* hdr;

    gcpmemcard_CalcIconDataSize(info);
    size = gcpmemcard_GetSectorSize(chan);
    blk = info->regionCount - 1;
    r = readSector(s, size, blk * size);
    if (r != 0) {
        return r;
    }
    if (cb->size > 0) {
        s32 mode;
        len = clampToFirstSector(cb->size, info, size);
        rec = (GcpMemCardSector*)&s->sectorBuf[gcpmemcard_CalcIconDataSize(info) % size];
        src = cb->data;
        hdr = rec->head;
        mode = gcpMemCardWork.desc->entries->state[chan];
        if (mode == 0 || mode == 3) {
            McEntry* b = gcpMemCardWork.desc->entries;
            b->serial[chan] = (b->serial[chan] + 1) % 256;
            cnt = b->serial[chan];
        } else {
            cnt = 0;
        }
        gcpmemcard_CopyBytes(rec->data, src, len);
        cardMakeFirstRegionHeader(hdr, blk, cnt, cb->size);
        HSD_Checksum(hdr, len + 0x10, rec->checksum);
        gcpmemcard_AppendLogf(String__GCP_MemCard_save_region_saveSector_serial, 0, blk, cnt);
        r = cardWriteSector(s, size, blk * size);
        if (r != 0) {
            return r;
        }
        gcpMemCardWork.serial[blk] = cnt;
        gcpMemCardWork.sector2block[blk] = blk;
        gcpMemCardWork.valid[blk] = 1;
        gcpmemcard_WriteLinearRegionPayload(0);
    }
    return 0;
}

s32 gcpmemcard_WriteSingleRegionPayload(s32 x)
{
    if (x == 0) {
        return gcpmemcard_WriteFirstRegionPayload();
    }
    return gcpmemcard_WriteLinearRegionPayload(x);
}

s32 gcpmemcard_WriteRegionByMode(s32 i)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    McEntry* p = base->desc->entries;
    s32 v;

    p += i;
    v = p->mode;

    if (v == 1) {
        return gcpmemcard_WriteMirrorRegionPayload(i);
    }
    if (v == 2) {
        return gcpmemcard_WriteRemappedRegionPayload(i);
    }
    if (v == 0) {
        return gcpmemcard_WriteSingleRegionPayload(i);
    }
    return 0;
}

/* gcpmemcard_WriteRegionByMode wrote a mirrored region (mode 1): the state and serial of its copy on this card */
static inline void markMirrorWritten(s32 i)
{
    s32 side;
    GcpMemCardWork* mc = &gcpMemCardWork;
    McEntry* entry = mc->desc->entries;
    s32 chan = mc->chan;
    s32 flag = 0;

    side = gcpmemcard_ResolveMirrorRegionSide(i);
    if (side > 0) {
        flag = 1;
        side -= 1;
    }
    if (side < 0) {
        entry[i].state[chan] = 2;
        entry[i].serial[chan] = 0;
    } else {
        s32 idx = entry[i].base + side * entry[i].count;
        if (flag) {
            entry[i].state[chan] = 3;
        } else {
            entry[i].state[chan] = 0;
        }
        entry[i].serial[chan] = mc->serial[idx];
    }
}
static inline void setState(s32 st)
{
    OSLockMutex(&gcpMemCardWork.mutex[0]);
    gcpMemCardWork.state = st;
    OSUnlockMutex(&gcpMemCardWork.mutex[0]);
}
s32 gcpmemcard_WriteChangedRegions(void)
{
    s32 result;
    McEntry* entries;
    s32 i;
    McIcon* icon;
    s32 code;

    entries = gcpMemCardWork.desc->entries;
    icon = gcpMemCardWork.desc->icon;

    if (entries == NULL) {
        return 4;
    }
    if (icon->needs_write != 0) {
        setState(6);
        code = gcpmemcard_WriteIconSectorTable();
        if (code != 0) {
            return code;
        }
        code = gcpmemcard_WriteRegionByMode(0);
        if (code != 0) {
            return code;
        }
        gcpmemcard_UpdateCardStatus();
        gcpmemcard_RefreshLinearRegionState(0);
        icon->needs_write = 0;
    }
    for (i = 0; i < 16; i++) {
        if (entries[i].mode == 3) {
            break;
        }
        if (entries[i].size <= 0) {
            continue;
        }
        result = gcpmemcard_CompareRegionPayload(i, &code);
        if (result == 0) {
            setState(6);
            code = gcpmemcard_WriteRegionByMode(i);
            if (code != 0) {
                return code;
            }
            switch (entries[i].mode) {
            case 0:
                gcpmemcard_RefreshLinearRegionState(i);
                break;
            case 2:
                gcpmemcard_RefreshRemappedRegionState(i);
                break;
            case 1:
                markMirrorWritten(i);
                break;
            }
        } else if (result != 1) {
            return code;
        }
    }
    return 0;
}

#pragma push
/* offsetInSector's quotient stays a value of its own; the dead-assignment pass would remove it */
#pragma opt_dead_assignments off
static inline void cardMakeInitialHeader(u8* hdr, u16 seq, s32 idx, s32 mode, s32 size) {
    gcpmemcard_FillBytes(hdr, 0, 0x10);
    hdr[0] = seq >> 8;
    hdr[1] = seq;
    hdr[2] = 0;
    hdr[3] = idx & 0xFF;
    hdr[4] = ((mode << 6) & 0xC0) | ((size >> 16) & 0x3F);
    hdr[5] = (size >> 8) & 0xFF;
    hdr[6] = size & 0xFF;
}
/* the save descriptor's offset inside its sector */
static inline s32 offsetInSector(s32 x, s32 ss) {
    s32 q = x / ss;
    return x - q * ss;
}
/* writes the head of region 0 into the sector that also holds the save descriptor */
static s32 gcpmemcard_WriteFirstRegionHead(void) {
    GcpMemCardWork* s;
    McEntry* ents;
    McIcon* info;
    s32 chan;
    s32 ss;
    s32 sec;
    s32 ret;
    s32 n;
    GcpMemCardSector* rec;
    u8* hdr;

    s = &gcpMemCardWork;
    chan = s->chan;
    info = s->desc->icon;
    ents = s->desc->entries;
    gcpmemcard_CalcIconDataSize(info);
    ss = gcpmemcard_GetSectorSize(chan);
    sec = info->regionCount - 1;
    ret = readSector(s, ss, sec * ss);
    if (ret != 0) {
        return ret;
    }
    if (ents->size > 0) {
        n = clampToFirstSector(ents->size, info, ss);
        rec = (GcpMemCardSector*)&s->sectorBuf[offsetInSector(gcpmemcard_CalcIconDataSize(info), ss)];
        hdr = rec->head;
        gcpmemcard_CopyBytes(rec->data, ents->data, n);
        cardMakeInitialHeader(hdr, sec, 0, 0, ents->size);
        HSD_Checksum(hdr, n + 0x10, rec->checksum);
        gcpmemcard_AppendLogf(String__GCP_MemCard_save_region_saveSector_serial, 0, sec, 0);
        ret = cardWriteSector(s, ss, sec * ss);
        if (ret != 0) {
            return ret;
        }
        gcpMemCardWork.serial[sec] = 0;
        gcpMemCardWork.sector2block[sec] = sec;
        gcpMemCardWork.valid[sec] = 1;
    }
    return ret;
}
#pragma pop

static inline void refreshMirrorRegion(GcpMemCardWork* s, s32 i) {
    GcpMemCardWork* g = &gcpMemCardWork;
    s32 chan = s->chan;
    McEntry* ents = g->desc->entries;
    s32 dup = 0;
    s32 k = gcpmemcard_ResolveMirrorRegionSide(i);
    if (k > 0) {
        dup = 1;
        k--;
    }
    if (k < 0) {
        ents[i].state[chan] = 2;
        ents[i].serial[chan] = 0;
    } else {
        McEntry* e = &ents[i];
        s32 idx = e->base + k * e->count;
        if (dup) {
            e->state[chan] = 3;
        } else {
            e->state[chan] = 0;
        }
        e->serial[chan] = g->serial[idx];
    }
}
static inline s32 maxRemappedSectors(McEntry* tbl, s32 ss) {
    s32 i;
    McEntry* e;
    s32 n;
    s32 maxN = 0;
    for (i = 1; i < 16; ++i) {
        e = &tbl[i];
        if (e->mode == 3) {
            break;
        }
        n = gcpmemcard_CountPayloadSectorsCeil(e->size, ss);
        if (e->mode == 2 && maxN < n) {
            maxN = n;
        }
    }
    return maxN;
}
static inline void refreshAllRegions(McEntry * e, GcpMemCardWork * s, McEntry * tbl) {
    s32 i;
    for (i = 0; i < 16; i++) {
        e = &tbl[i];
        if (e->mode == 3) {
            break;
        }
        if (e->size > 0) {
            switch (e->mode) {
            case 0:
                gcpmemcard_RefreshLinearRegionState(i);
                break;
            case 1:
                refreshMirrorRegion(s, i);
                break;
            case 2:
                gcpmemcard_RefreshRemappedRegionState(i);
                break;
            }
            gcpmemcard_AppendLogf(String__GCP_MemCard_region_check_d_type_d, i, e->mode);
        }
    }
}
s32 fn_gcpmemcard_RewriteAllRegions(void) {
    McEntry* tbl;
    s32 ss;
    s32 chan;
    McEntry* e;
    s32 i;
    s32 avail;
    s32 sec;
    McIcon* info;
    s32 n;
    s32 maxN;
    u8* data;
    s32 ret;
    u8* hdr;
    s32 toggle;
    s32 k;
    GcpMemCardWork* s;
    u8* buf;
    u8* src;
    s32 remain;
    s32 seq;

    s = &gcpMemCardWork;
    tbl = s->desc->entries;
    info = s->desc->icon;
    chan = s->chan;
    ss = gcpmemcard_GetSectorSize(chan);
    sec = info->regionCount;
    toggle = 0;
    avail = ss - 0x20;
    buf = s->sectorBuf;
    hdr = s->sector.head;
    if (tbl == NULL) {
        return 4;
    }
    i = 0;
    while ( 16 > i )  {
        e = &tbl[i];
        src = e->data;
        remain = e->size;
        seq = e->base;
        gcpMemCardWork.desc->entries[i].serial[chan] = 0;
        if (e->mode == 3) {
            break;
        }
        if (remain <= 0) {
            i++;
            continue;
        }
        if (i == 0) {
            gcpmemcard_WriteFirstRegionHead();
            src += ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20);
            remain -= ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20);
        }
        if (toggle != 0) {
            __typeof__(e) cxp_c3178 = e;
            seq += cxp_c3178->count;
        }
        while (remain > 0) {
            data = s->sectorBuf;
            gcpmemcard_FillBytes(data, 0, 0x20);
            data += 0x20;
            if (remain <= avail) {
                gcpmemcard_CopyBytes(data, src, remain);
                data += remain;
                src += remain;
                gcpmemcard_FillBytes(data, 0, avail - remain);
                remain = 0;
            } else {
                gcpmemcard_CopyBytes(data, src, avail);
                src += avail;
                remain -= avail;
            }
            cardMakeInitialHeader(hdr, seq, i, e->mode, e->size);
            HSD_Checksum ( hdr , 0x10 + avail , buf ) ;
            gcpmemcard_AppendLogf(String__GCP_MemCard_save_region_2d_saveSector_2d, i, sec);
            ret = cardWriteSector(s, ss, sec * ss);
            if (ret != 0) {
                return ret;
            }
            gcpMemCardWork.serial[sec] = 0;
            gcpMemCardWork.sector2block[sec] = seq;
            gcpMemCardWork.valid[sec] = 1;
            sec++;
            seq++;
        }
        if (e->mode != 1) {
            i++;
        } else if (toggle == 0) {
            toggle = 1;
        } else {
            toggle = 0;
            i++;
        }
    }
    maxN = maxRemappedSectors(tbl, ss);
    for (k = 0; k < maxN; k++) {
        gcpmemcard_FillBytes(s->sectorBuf, 0, ss);
        cardMakeInitialHeader(hdr, 0xFFFF, 0, 2, 0);
        HSD_Checksum(hdr, avail + 0x10, buf);
        gcpmemcard_AppendLogf(String__GCP_MemCard_save_region_2d_saveSector_2d, 0xFFFF, sec);
        ret = cardWriteSector(s, ss, sec * ss);
        if (ret != 0) {
            return ret;
        }
        gcpMemCardWork.serial[sec] = 0;
        gcpMemCardWork.sector2block[sec] = 0xFFFF;
        gcpMemCardWork.valid[sec] = 1;
        sec += 1;
    }
    refreshAllRegions(e, s, tbl);
    return ret;
}

inline s32 gcpmemcard_CloseCurrentSaveFile(s32 chan)
{
    s32 var;
    s32 r;

    gcpMemCardOpenCount -= 1;
    r = CARDClose(&gcpMemCardWork.fileInfo);

    var = cardResultToMemCardResult(r);
    if (r != 0) {
        gcpMemCardMountCount[chan] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
        CARDUnmount(chan);
        return var;
    }
    return var;
}

#define CARD_STAT_ICON_MASK 3
#define CARD_STAT_SPEED_MASK 3
#define CARDSetBannerFormat(stat, f) ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~3) | (f)))
#define CARDSetIconAnim(stat, f) ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~4) | (f)))
#define CARDSetIconFormat(stat, n, f) ((stat)->iconFormat = (u16)(((stat)->iconFormat & ~(CARD_STAT_ICON_MASK << (2 * (n)))) | ((f) << (2 * (n)))))
#define CARDSetIconSpeed(stat, n, f) ((stat)->iconSpeed = (u16)(((stat)->iconSpeed & ~(CARD_STAT_SPEED_MASK << (2 * (n)))) | ((f) << (2 * (n)))))
void gcpmemcard_UpdateCardStatus(void)
{
    GcpMemCardWork* mc;
    McIcon* desc;
    s32 chan;
    s32 i;

    mc = &gcpMemCardWork;
    chan = mc->chan;
    desc = mc->desc->icon;

    CARDGetStatus(chan, mc->fileInfo.fileNo, &mc->stat);
    gcpMemCardWork.stat.commentAddr = 0;
    gcpMemCardWork.stat.iconAddr = 0x40;
    CARDSetBannerFormat(&gcpMemCardWork.stat, desc->bannerFormat);
    CARDSetIconAnim(&gcpMemCardWork.stat, desc->iconAnim);
    for (i = 0; i < 8; i++) {
        CARDSetIconFormat(&mc->stat, i, desc->iconFormat[i]);
        CARDSetIconSpeed(&mc->stat, i, desc->iconSpeed[i]);
        if (desc->iconSpeed[i] == 0) {
            break;
        }
    }
    gcpmemcard_AppendLogf(String__GCP_MemCard_CARDSetStatus);
    CARDSetStatus(chan, mc->fileInfo.fileNo, &mc->stat);
}

static inline s32 cardGetProbeResult(GcpMemCardWork* s, s32 chan) {
    if (chan < 0 || chan > 1) {
        chan = 0;
    }
    return s->slot[chan].probeResult;
}
static inline void cardUnmount(s32 chan) {
    gcpMemCardMountCount[chan]--;
    gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
    CARDUnmount(chan);
}
static inline s32 checkRegionStates(GcpMemCardWork* s) {
    McEntry* b = gcpMemCardWork.desc->entries;
    s32 c = s->chan;
    s32 r = 0;
    s32 i;
    for (i = 0; i < 16; i++) {
        s32 st;
        if (b[i].mode == 3) break;
        if (b[i].size > 0) {
            st = b[i].state[c];
            if (st != 0) {
                if (st == 2) { return 2; }
                r = st;
            }
        }
    }
    return r;
}
s32 fn_gcpmemcard_PhaseCheckSaveSpace(void) {
    GcpMemCardWork* s = &gcpMemCardWork;
    s32 chan = s->chan;
    s32 r;

    r = cardResultToMemCardResult(cardGetProbeResult(s, chan));
    if (r == 0xE || r == 0xF) {
        return r;
    }
    r = gcpmemcard_MountAndCheckCard(chan);
    if (r != 0) {
        if (r == 9) {
            r = 0xA;
        }
        return r;
    }
    r = gcpmemcard_OpenCurrentSaveFile();
    if (r == 5) {
        return r;
    }
    if (r == 0) {
        s32 res;
        s32 t;
        gcpMemCardOpenCount--;
        res = CARDClose(&gcpMemCardWork.fileInfo);
        t = cardResultToMemCardResult(res);
        if (res != 0) {
            cardUnmount(chan);
        }
        if (t == 0) {
            cardUnmount(chan);
        }
        r = checkRegionStates(s);
        if (r != 0) {
            return r;
        }
        return 0;
    } else {
        s32 n;
        s32 files;
        s32 bytes;
        s32 a = gcpmemcard_GetFreeSectorCount();
        if (gcpmemcard_GetRequiredSectorCount() > a) {
            return 7;
        }
        r = CARDMount(chan, gcpMemCardWork.workArea, 0);
        if (r != 0 && r != -6) {
            gcpmemcard_AppendLogf(String__GCP_MemCard_Free_Sector_error_Cannot_mount, r);
            CARDUnmount(chan);
            n = 0;
        } else {
            r = CARDCheck(chan);
            if (r != 0) {
                gcpmemcard_AppendLogf(String__GCP_MemCard_Free_Sector_error_Cannot_check, r);
                CARDUnmount(chan);
                n = 0;
            } else if (CARDFreeBlocks(chan, &bytes, &files) != 0) {
                CARDUnmount(chan);
                n = 0;
            } else {
                CARDUnmount(chan);
                n = files;
            }
        }
        r = 6;
        if (n <= 0) {
            r = 8;
        }
        return r;
    }
}

s32 gcpmemcard_PhaseFormat(void)
{
    GcpMemCardWork* s = &gcpMemCardWork;

    if (s->slot[s->chan].result != 0xA) {
        if (s->slot[s->chan].result == 0) {
            return 0x10;
        }
        return s->slot[s->chan].result;
    }
    return gcpmemcard_FormatCard();
}
#undef gcpmemcard_FormatCard

static inline s32 cardGetResult(s32 chan) {
    GcpMemCardWork* s = &gcpMemCardWork;
    if (chan < 0 || chan > 1) {
        chan = 0;
    }
    return s->slot[chan].result;
}
static inline s32 unmountCard(s32 chan) {
    gcpMemCardMountCount[chan]--;
    gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
    return cardResultToMemCardResult(CARDUnmount(chan));
}

static inline s32 calcSaveSectorCount(McEntry* e, McIcon* info, s32 ss) {
    s32 mx;
    s32 k;
    s32 total;
    s32 n;
    s32 rest;

    mx = 0;
    n = CeilDiv(gcpmemcard_CalcIconDataSize(info), ss);
    rest = ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20);
    total = n + gcpmemcard_CountPayloadSectorsCeil(e[0].size <= rest ? 0 : e[0].size - rest, ss);
    for (k = 1; k < 16; k++) {
        if (e[k].mode == 3) {
            break;
        }
        n = gcpmemcard_CountPayloadSectorsCeil(e[k].size, ss);
        switch (e[k].mode) {
        case 0:
            total += n;
            break;
        case 1:
            total += n * 2;
            break;
        case 2:
            total += n;
            if (mx < n) {
                mx = n;
            }
            break;
        default:
            total += n;
            break;
        }
    }
    total += mx;
    return total;
}
static inline s32 createSaveFile(GcpMemCardWork* so) {
    GcpMemCardWork* s;
    s32 chan;
    s32 total;
    McIcon* info;
    s32 ss;
    McEntry* e;
    s32 k;
    s32 n;
    s32 r;
    s32 rest;

    chan = so->chan;
    s = &gcpMemCardWork;
    e = s->desc->entries;
    info = s->desc->icon;
    if (e == NULL) {
        return 4;
    }
    if (e[0].mode != 0) {
        OSReport(String__Region_0_must_be_GCP_MemRegionTypeDirect);
        OSPanic(String__gcpmemcard_c, 0xA2C, "");
    }
    ss = gcpmemcard_GetSectorSize(chan);
    total = calcSaveSectorCount(e, info, ss);
    r = cardResultToMemCardResult(CARDCreate(chan, s->desc->fileName, total * ss, &s->fileInfo));
    if (r != 0) {
        return r;
    }
    gcpMemCardOpenCount++;
    return r;
}
static inline void setIcons(GcpMemCardWork* s2, McIcon* info) {
    s32 i;
    for (i = 0; i < 8; i++) {
        s2->stat.iconFormat = (u16)((s2->stat.iconFormat & ~(3 << (i * 2))) | (info->iconFormat[i] << (i * 2)));
        s2->stat.iconSpeed = (u16)((s2->stat.iconSpeed & ~(3 << (i * 2))) | (info->iconSpeed[i] << (i * 2)));
        if (info->iconSpeed[i] == 0) {
            break;
        }
    }
}
static inline void setSaveFileStatus(GcpMemCardWork* so) {
    McIcon* info;
    s32 chan2;
    GcpMemCardWork* s2;

    s2 = &gcpMemCardWork;
    chan2 = so->chan;
    info = s2->desc->icon;

    CARDGetStatus(chan2, s2->fileInfo.fileNo, &s2->stat);
    gcpMemCardWork.stat.commentAddr = 0;
    gcpMemCardWork.stat.iconAddr = 0x40;
    gcpMemCardWork.stat.bannerFormat = (u8)((gcpMemCardWork.stat.bannerFormat & ~3) | info->bannerFormat);
    gcpMemCardWork.stat.bannerFormat = (u8)((gcpMemCardWork.stat.bannerFormat & ~4) | info->iconAnim);
    setIcons(s2, info);
    gcpmemcard_AppendLogf(String__GCP_MemCard_CARDSetStatus);
    CARDSetStatus(chan2, s2->fileInfo.fileNo, &s2->stat);
}
s32 gcpmemcard_PhaseCreateSaveFile(void) {
    s32 v;
    s32* st;
    McDesc* o;
    s32 r;
    s32 chan;
    s32 e;
    GcpMemCardWork* s;

    s = &gcpMemCardWork;
    chan = s->chan;

    r = gcpMemCardWork.slot[chan].result;
    if (r != 0) {
        return r;
    }
    o = s->desc;
    if (o != NULL) {
        v = gcpMemCardWork.slot[chan].state;
        st = &gcpMemCardWork.slot[chan].state;
        if (v == 8 || v == 7) {
            return *st;
        }
    }
    if (o != NULL) {
        v = s->slot[(u32)chan].state;
        if (v != 6 && v == 0) {
            return 0x10;
        }
    }
    r = cardGetResult(chan);
    if (r == 0xE) {
        return r;
    }
    r = gcpmemcard_MountAndCheckCard(chan);
    if (r != 0) {
        return r;
    }
    r = createSaveFile(s);
    if (r != 0) {
        gcpMemCardMountCount[chan] -= 1;
        gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
        CARDUnmount(chan);
        return r;
    }
    e = gcpmemcard_WriteIconSectorTable();
    if (e != 0) {
        if (gcpmemcard_CloseCurrentSaveFile(chan) == 0) {
            gcpMemCardMountCount[chan] -= 1;
            gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
            CARDUnmount(chan);
        }
        return e;
    }
    e = fn_gcpmemcard_RewriteAllRegions();
    if (e != 0) {
        if (gcpmemcard_CloseCurrentSaveFile(chan) == 0) {
            gcpMemCardMountCount[chan] -= 1;
            gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
            CARDUnmount(chan);
        }
        return e;
    }
    setSaveFileStatus(s);
    r = closeAndUnmountCard(chan);
    if (r != 0) {
        return r;
    }
    return r;
}

static inline s32 cardGetSlotResult(GcpMemCardWork* s, s32 chan) {
    if (chan < 0 || chan > 1) {
        chan = 0;
    }
    return s->slot[chan].result;
}
static inline s32 deleteSaveFile(s32 chan) {
    gcpmemcard_AppendLogf(String__delete_d_file_s, chan, gcpMemCardWork.req[gcpMemCardWork.rd].fileName);
    return cardResultToMemCardResult(CARDDelete(chan, gcpMemCardWork.req[gcpMemCardWork.rd].fileName));
}
s32 gcpmemcard_PhaseDeleteSaveFile(void) {
    GcpMemCardWork* s = &gcpMemCardWork;
    s32 chan = s->chan;
    s32 r;

    r = s->slot[chan].result;
    if (r != 0) {
        return r;
    }
    r = cardGetSlotResult(s, chan);
    if (r == 0xE) {
        return r;
    }
    r = gcpmemcard_MountAndCheckCard(chan);
    if (r != 0) {
        return r;
    }
    r = deleteSaveFile(s->chan);
    if (r != 0) {
        unmountCard(chan);
        return r;
    }
    r = unmountCard(s->chan);
    if (r != 0) {
        return r;
    }
    return r;
}

s32 gcpmemcard_PhaseRenameSaveFile(void) {
    GcpMemCardWork* s = &gcpMemCardWork;
    s32 chan = s->chan;
    s32 r;

    r = s->slot[chan].result;
    if (r != 0) {
        return r;
    }
    r = cardGetSlotResult(s, chan);
    if (r == 0xE) {
        return r;
    }
    r = gcpmemcard_MountAndCheckCard(chan);
    if (r != 0) {
        return r;
    }
    r = cardResultToMemCardResult(CARDRename(s->chan, gcpMemCardWork.req[gcpMemCardWork.rd].fileName,
                                          gcpMemCardWork.req[gcpMemCardWork.rd].newName));
    if (r != 0) {
        unmountCard(chan);
        return r;
    }
    r = unmountCard(s->chan);
    if (r != 0) {
        return r;
    }
    return r;
}

s32 gcpmemcard_PhaseSave(void) {
    s32 chan2;
    McIcon* info;
    GcpMemCardWork* s2;
    s32* st;
    s32 r;
    s32 chan;
    s32 i;
    s32 e;

    chan = gcpMemCardWork.chan;

    r = gcpMemCardWork.slot[chan].result;
    if (r != 0) {
        return r;
    }
    if (gcpMemCardWork.desc != NULL) {
        s32 v = gcpMemCardWork.slot[chan].state;
        st = &gcpMemCardWork.slot[chan].state;
        if (v == 6 || v == 8 || v == 7) {
            return *st;
        }
    }
    r = cardGetResult(chan);
    if (r == 0xE) {
        return r;
    }
    r = gcpmemcard_MountCheckOpenFile(chan);
    if (r != 0) {
        return r;
    }
    e = gcpmemcard_WriteChangedRegions();
    if (e != 0) {
        if (gcpmemcard_CloseCurrentSaveFile(chan) == 0) {
            gcpMemCardMountCount[chan] -= 1;
            gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
            CARDUnmount(chan);
        }
        return e;
    }
    {
        s2 = &gcpMemCardWork;
        chan2 = gcpMemCardWork.chan;
        info = s2->desc->icon;

        CARDGetStatus(chan2, s2->fileInfo.fileNo, &s2->stat);
        gcpMemCardWork.stat.commentAddr = 0;
        gcpMemCardWork.stat.iconAddr = 0x40;
        gcpMemCardWork.stat.bannerFormat = (u8)((gcpMemCardWork.stat.bannerFormat & ~3) | info->bannerFormat);
        gcpMemCardWork.stat.bannerFormat = (u8)((gcpMemCardWork.stat.bannerFormat & ~4) | info->iconAnim);
        setIcons(s2, info);
        gcpmemcard_AppendLogf(String__GCP_MemCard_CARDSetStatus);
        CARDSetStatus(chan2, s2->fileInfo.fileNo, &s2->stat);
    }
    r = closeAndUnmountCard(chan);
    if (r != 0) {
        return r;
    }
    return r;
}

static inline s32 readValidateRegions(void) {
    s32 c = gcpMemCardWork.chan;
    McEntry* ents = gcpMemCardWork.desc->entries;
    s32 i;
    s32 bad;
    s32 ret;

    bad = 0;
    if (ents == NULL) {
        return 4;
    }
    for (i = 0; i < 16; i++) {
        if (ents[i].mode == 3) {
            break;
        }
        if (ents[i].size > 0) {
            if (ents[i].state[c] != 2) {
                ret = gcpmemcard_ReadValidateRegionPayload(i);
                if (ret == 2) {
                    bad = 1;
                } else if (ret == 0) {
                } else {
                    return ret;
                }
            } else {
                bad = 1;
            }
        }
    }
    if (bad) {
        ret = 2;
    }
    return ret;
}
static s32 gcpmemcard_PhaseLoad(void) {
    s32* st;
    s32 ret;
    s32 r;
    s32 chan;

    chan = gcpMemCardWork.chan;

    r = gcpMemCardWork.slot[chan].result;
    if (r != 0) {
        return r;
    }
    if (gcpMemCardWork.desc != NULL) {
        s32 v = gcpMemCardWork.slot[chan].state;
        st = &gcpMemCardWork.slot[chan].state;
        if (v == 6 || v == 8 || v == 7) {
            return *st;
        }
    }
    r = cardGetResult(chan);
    if (r == 0xE) {
        return r;
    }
    r = gcpmemcard_MountCheckOpenFile(chan);
    if (r != 0) {
        return r;
    }
    ret = readValidateRegions();
    if (ret != 0) {
        if (gcpmemcard_CloseCurrentSaveFile(chan) == 0) {
            gcpMemCardMountCount[chan] -= 1;
            gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
            CARDUnmount(chan);
        }
        return ret;
    }
    r = closeAndUnmountCard(chan);
    if (r != 0) {
        return r;
    }
    return r;
}

#define G gcpMemCardWork
static inline s32 doClose_80459688(s32 chan) {
    s32 r;
    s32 res;
    s32 v;
    gcpMemCardOpenCount--;
    r = CARDClose(&G.fileInfo);
    v = cardResultToMemCardResult(r);
    if (r != 0) {
        unmountCard(chan);
    }
    return v;
}
static inline void setBannerStat(CARDStat* stat, McIcon* hdr) {
    stat->commentAddr = 0;
    stat->iconAddr = 0x40;
    stat->bannerFormat = (u8)((stat->bannerFormat & ~3) | hdr->bannerFormat);
    stat->bannerFormat = (u8)((stat->bannerFormat & ~4) | hdr->iconAnim);
}
static inline void setIconStat(GcpMemCardWork * g, McIcon * hdr, s32 i) {
    for (i = 0; i < 8; i++) {
        g->stat.iconFormat = (u16)((g->stat.iconFormat & ~(3 << (2 * i))) | (hdr->iconFormat[i] << (2 * i)));
        g->stat.iconSpeed = (u16)((g->stat.iconSpeed & ~(3 << (2 * i))) | (hdr->iconSpeed[i] << (2 * i)));
        if (hdr->iconSpeed[i] == 0) {
            break;
        }
    }
}
s32 gcpmemcard_PhaseSaveIcon(void) {
    s32 r;
    s32 i;
    s32 c;
    McIcon* hdr;
    s32 res;
    s32 chan;
    GcpMemCardWork* g;

    chan = G.chan;
    r = G.slot[chan].result;
    if (r != 0) {
        return r;
    }
    if (G.desc != NULL) {
        s32 v = G.slot[chan].state;
        const s32* st = &G.slot[chan].state;
        if (v == 6 || v == 8 || v == 7) {
            return *st;
        }
    }
    r = cardGetResult(chan);
    if (r == 0xE) {
        return r;
    }
    r = gcpmemcard_MountCheckOpenFile(chan);
    if (r != 0) {
        return r;
    }
    res = gcpmemcard_WriteIconSectorTable();
    if ( 0 != res )  {
        if (doClose_80459688(chan) == 0) {
            unmountCard(chan);
        }
        return res;
    }
    c = G.chan;
    g = &G;
    hdr = g->desc->icon;
    CARDGetStatus(c, g->fileInfo.fileNo, &g->stat);
    setBannerStat(&G.stat, hdr);
    setIconStat(g, hdr, i);
    gcpmemcard_AppendLogf(String__GCP_MemCard_CARDSetStatus);
    CARDSetStatus(c, g->fileInfo.fileNo, &g->stat);
    r = closeAndUnmountCard(chan);
    if (r != 0) {
        return r;
    }
    return r;
}
#undef G

s32 gcpmemcard_GetRequestResult(s32 i)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    OSMutex* m = &gcpMemCardWork.mutex[1];
    s32 r;

    OSLockMutex(m);
    r = base->req[i].result;
    OSUnlockMutex(m);
    return r;
}

s32 gcpmemcard_EnqueueCheckSaveSpace(s32 chan, McDesc* desc)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 next;
    s32 ret;

    OSLockMutex(&base->mutex[1]);
    next = (gcpMemCardWork.wr + 1) % 16;

    if (gcpMemCardWork.rd == next) {
        ret = -1;
    } else {
        base->req[base->wr].desc = desc;
        base->req[base->wr].chan = chan;
        base->req[base->wr].cmd = 0;
        base->req[base->wr].result = 0xB;
        gcpmemcard_FillBytes(base->req[base->wr].fileName, 0, 0x20);
        gcpmemcard_FillBytes(base->req[base->wr].newName, 0, 0x20);
        ret = base->wr;
        base->lastResult = 0xB;
        base->wr = next;
    }
    OSUnlockMutex(&base->mutex[1]);
    gcpmemcard_ResumeWorkerThread();
    return ret;
}

s32 gcpmemcard_EnqueueFormat(s32 chan)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 next;
    s32 ret;

    OSLockMutex(&base->mutex[1]);
    next = (gcpMemCardWork.wr + 1) % 16;

    if (gcpMemCardWork.rd == next) {
        ret = -1;
    } else {
        base->req[base->wr].desc = 0;
        base->req[base->wr].chan = chan;
        base->req[base->wr].cmd = 1;
        base->req[base->wr].result = 0xB;
        gcpmemcard_FillBytes(base->req[base->wr].fileName, 0, 0x20);
        gcpmemcard_FillBytes(base->req[base->wr].newName, 0, 0x20);
        ret = base->wr;
        base->lastResult = 0xB;
        base->wr = next;
    }
    OSUnlockMutex(&base->mutex[1]);
    gcpmemcard_ResumeWorkerThread();
    return ret;
}

s32 gcpmemcard_EnqueueCreateSaveFile(s32 chan, McDesc* desc)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 next;
    s32 ret;

    OSLockMutex(&base->mutex[1]);
    next = (gcpMemCardWork.wr + 1) % 16;

    if (gcpMemCardWork.rd == next) {
        ret = -1;
    } else {
        base->req[base->wr].desc = desc;
        base->req[base->wr].chan = chan;
        base->req[base->wr].cmd = 2;
        base->req[base->wr].result = 0xB;
        gcpmemcard_FillBytes(base->req[base->wr].fileName, 0, 0x20);
        gcpmemcard_FillBytes(base->req[base->wr].newName, 0, 0x20);
        ret = base->wr;
        base->lastResult = 0xB;
        base->wr = next;
    }
    OSUnlockMutex(&base->mutex[1]);
    gcpmemcard_ResumeWorkerThread();
    return ret;
}

s32 gcpmemcard_EnqueueDeleteSaveFile(s32 chan, const char* fileName)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 next;
    s32 ret;

    OSLockMutex(&base->mutex[1]);
    next = (gcpMemCardWork.wr + 1) % 16;

    if (gcpMemCardWork.rd == next) {
        ret = -1;
    } else {
        base->req[base->wr].desc = 0;
        base->req[base->wr].chan = chan;
        base->req[base->wr].cmd = 3;
        base->req[base->wr].result = 0xB;
        gcpmemcard_FillBytes(base->req[base->wr].fileName, 0, 0x20);
        if (fileName != 0) {
            gcpmemcard_CopyString(base->req[base->wr].fileName, fileName);
        }
        gcpmemcard_FillBytes(base->req[base->wr].newName, 0, 0x20);
        ret = base->wr;
        base->lastResult = 0xB;
        base->wr = next;
    }
    OSUnlockMutex(&base->mutex[1]);
    gcpmemcard_ResumeWorkerThread();
    return ret;
}

s32 gcpmemcard_EnqueueSave(s32 chan, McDesc* desc)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 next;
    s32 ret;

    OSLockMutex(&base->mutex[1]);
    next = (gcpMemCardWork.wr + 1) % 16;

    if (gcpMemCardWork.rd == next) {
        ret = -1;
    } else {
        base->req[base->wr].desc = desc;
        base->req[base->wr].chan = chan;
        base->req[base->wr].cmd = 5;
        base->req[base->wr].result = 0xB;
        gcpmemcard_FillBytes(base->req[base->wr].fileName, 0, 0x20);
        gcpmemcard_FillBytes(base->req[base->wr].newName, 0, 0x20);
        ret = base->wr;
        base->lastResult = 0xB;
        base->wr = next;
    }
    OSUnlockMutex(&base->mutex[1]);
    gcpmemcard_ResumeWorkerThread();
    return ret;
}

s32 gcpmemcard_EnqueueLoad(s32 chan, McDesc* desc)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 next;
    s32 ret;

    OSLockMutex(&base->mutex[1]);
    next = (gcpMemCardWork.wr + 1) % 16;

    if (gcpMemCardWork.rd == next) {
        ret = -1;
    } else {
        base->req[base->wr].desc = desc;
        base->req[base->wr].chan = chan;
        base->req[base->wr].cmd = 6;
        base->req[base->wr].result = 0xB;
        gcpmemcard_FillBytes(base->req[base->wr].fileName, 0, 0x20);
        gcpmemcard_FillBytes(base->req[base->wr].newName, 0, 0x20);
        ret = base->wr;
        base->lastResult = 0xB;
        base->wr = next;
    }
    OSUnlockMutex(&base->mutex[1]);
    gcpmemcard_ResumeWorkerThread();
    return ret;
}

s32 gcpmemcard_EnqueueWriteIconTable(s32 chan, McDesc* desc)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 next;
    s32 ret;

    OSLockMutex(&base->mutex[1]);
    next = (gcpMemCardWork.wr + 1) % 16;

    if (gcpMemCardWork.rd == next) {
        ret = -1;
    } else {
        base->req[base->wr].desc = desc;
        base->req[base->wr].chan = chan;
        base->req[base->wr].cmd = 7;
        base->req[base->wr].result = 0xB;
        gcpmemcard_FillBytes(base->req[base->wr].fileName, 0, 0x20);
        gcpmemcard_FillBytes(base->req[base->wr].newName, 0, 0x20);
        ret = base->wr;
        base->lastResult = 0xB;
        base->wr = next;
    }
    OSUnlockMutex(&base->mutex[1]);
    gcpmemcard_ResumeWorkerThread();
    return ret;
}

s32 fn_gcpmemcard_RefreshSlotCardStatus(s32 chan)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    s32 idx;
    s32 var;
    s32 x;

    idx = chan;
    if (idx < 0 || idx > 1) {
        idx = 0;
    }

    switch (base->slot[idx].probeResult) {
    case -1:
        var = 0xB;
        break;
    case -3:
        var = 0xE;
        break;
    case -2:
        var = 0xF;
        break;
    case -4:
        var = 6;
        break;
    case 0:
        var = 0;
        break;
    case -5:
    case -128:
        var = 0xD;
        break;
    case -13:
        var = 9;
        break;
    case -6:
        var = 0xA;
        break;
    case 1:
    case -14:
    default:
        var = 0xC;
        break;
    }

    if (var == 0xE || var == 0xF) {
        return var;
    }

    x = gcpmemcard_MountAndCheckCard(chan);
    if (x != 0) {
        if (x == 9) {
            x = 0xA;
        }
        return x;
    }
    gcpMemCardMountCount[chan] -= 1;
    gcpmemcard_AppendLogf(String__GCP_MemCard_MOUNT_d_d, chan, gcpMemCardMountCount[chan]);
    CARDUnmount(chan);
    return x;
}

s32 gcpmemcard_CheckSaveSpaceStatus(void) {
    GcpMemCardWork* s = &gcpMemCardWork;
    s32 chan = s->chan;
    s32 r;

    if (gcpmemcard_GetDesc() == 0) {
        return 1;
    }
    if (gcpmemcard_MountAndCheckCard(chan) != 0) {
        return 1;
    }
    r = gcpmemcard_OpenCurrentSaveFile();
    if (r == 5) {
        return r;
    }
    if (r == 0) {
        s32 res;
        s32 t;
        gcpMemCardOpenCount--;
        res = CARDClose(&gcpMemCardWork.fileInfo);
        t = cardResultToMemCardResult(res);
        if (res != 0) {
            cardUnmount(chan);
        }
        if (t == 0) {
            cardUnmount(chan);
        }
        r = checkRegionStates(s);
        if (r != 0) {
            return r;
        }
        return 0;
    } else {
        s32 n;
        s32 files;
        s32 bytes;
        s32 a = gcpmemcard_GetFreeSectorCount();
        if (gcpmemcard_GetRequiredSectorCount() > a) {
            return 7;
        }
        r = CARDMount(chan, gcpMemCardWork.workArea, 0);
        if (r != 0 && r != -6) {
            gcpmemcard_AppendLogf(String__GCP_MemCard_Free_Sector_error_Cannot_mount, r);
            CARDUnmount(chan);
            n = 0;
        } else {
            r = CARDCheck(chan);
            if (r != 0) {
                gcpmemcard_AppendLogf(String__GCP_MemCard_Free_Sector_error_Cannot_check, r);
                CARDUnmount(chan);
                n = 0;
            } else if (CARDFreeBlocks(chan, &bytes, &files) != 0) {
                CARDUnmount(chan);
                n = 0;
            } else {
                CARDUnmount(chan);
                n = files;
            }
        }
        r = 6;
        if (n <= 0) {
            r = 8;
        }
        return r;
    }
}

#define G gcpMemCardWork
static inline s32 getReqCmd(void)
{
    s32 cmd;
    OSLockMutex(&G.mutex[1]);
    cmd = G.req[G.rd].cmd;
    OSUnlockMutex(&G.mutex[1]);
    return cmd;
}
static inline BOOL hasPendingReq(void)
{
    GcpMemCardWork* g = &G;
    BOOL r;
    OSLockMutex(&g->mutex[1]);
    r = g->rd != g->wr ? TRUE : FALSE;
    OSUnlockMutex(&g->mutex[1]);
    return r;
}
s32 gcpmemcard_StepWorkerRequest(void)
{
    s32 ret;

    ret = gcpmemcard_EnsureSaveContextCurrent(gcpmemcard_GetActiveWorkerRequest());
    if (ret == 0) {
        switch (getReqCmd()) {
        case 0:
            setState(1);
            ret = fn_gcpmemcard_PhaseCheckSaveSpace();
            break;
        case 1:
            setState(2);
            ret = gcpmemcard_PhaseFormat();
            break;
        case 2:
            setState(3);
            ret = gcpmemcard_PhaseCreateSaveFile();
            break;
        case 3:
            setState(4);
            ret = gcpmemcard_PhaseDeleteSaveFile();
            break;
        case 4:
            setState(5);
            ret = gcpmemcard_PhaseRenameSaveFile();
            break;
        case 5:
            setState(9);
            ret = gcpmemcard_PhaseSave();
            break;
        case 6:
            setState(7);
            ret = gcpmemcard_PhaseLoad();
            break;
        case 7:
            setState(8);
            ret = gcpmemcard_PhaseSaveIcon();
            break;
        }
        gcpmemcard_AppendLogf("[GCP_MemCard] RESULT: %d\n", ret);
        if (ret != 0) {
            s32 p = G.chan;
            gcpmemcard_RebuildSaveContext(p, gcpmemcard_GetDesc());
        }
        {
            s32 p = G.chan;
            gcpmemcard_SetSlotState(p, gcpmemcard_CheckSaveSpaceStatus());
        }
    }
    if (ret == 9) {
        ret = 10;
    }
    OSLockMutex(&G.mutex[1]);
    G.req[G.rd].result = ret;
    OSUnlockMutex(&G.mutex[1]);
    OSLockMutex(&G.mutex[1]);
    G.rd = (G.rd + 1) % 16;
    OSUnlockMutex(&G.mutex[1]);
    if (!hasPendingReq()) {
        OSLockMutex(&G.mutex[1]);
        G.lastResult = ret;
        OSUnlockMutex(&G.mutex[1]);
    }
    if (ret == 13) {
        OSLockMutex(&G.mutex[1]);
        G.lastResult = ret;
        OSUnlockMutex(&G.mutex[1]);
        OSLockMutex(&G.mutex[1]);
        G.rd = G.wr;
        OSUnlockMutex(&G.mutex[1]);
    }
    setState(0);
    return ret;
}
#undef G

McDesc* gcpmemcard_GetDesc(void)
{
    return gcpMemCardWork.desc;
}

u32 gcpmemcard_GetFreeSectorCount(void)
{
    return gcpMemCardWork.freeSectors;
}

s32 gcpmemcard_GetRequiredSectorCount(void)
{
    return gcpMemCardWork.needSectors;
}

void gcpmemcard_SetSlotState(s32 i, s32 state)
{
    GcpMemCardWork* b = &gcpMemCardWork;

    b->slot[i].state = state;
}

char String__GCP_MemCard_Free_Sector_d[0x20] = "[GCP_MemCard] Free Sector : %d\n";
char String__GCP_MemCard_Need_Sector_d[0x24] = "[GCP_MemCard] Need Sector %d\n";

#pragma push
static inline void rscFreeSectors(s32 chan, s32 ss, s32* pr) {
    s32 bytes;
    s32 files;
    *pr = CARDMount(chan, gcpMemCardWork.workArea, NULL);
    if (*pr != 0 && *pr != -6) {
        gcpmemcard_AppendLogf(String__GCP_MemCard_Free_Sector_error_Cannot_mount, *pr);
        CARDUnmount(chan);
    } else {
        *pr = CARDCheck(chan);
        if (*pr != 0) {
            gcpmemcard_AppendLogf(String__GCP_MemCard_Free_Sector_error_Cannot_check, *pr);
            CARDUnmount(chan);
        } else {
            *pr = sizeOf_80454E8C(CARDFreeBlocks(chan, &bytes, &files));
            if (*pr != 0) {
                gcpmemcard_AppendLogf(String__CCP_MemCard_FreeSector_sdkResult_not_READY);
            } else if (ss != 0) {
                *pr = sizeOf_80454E8C(bytes / ss);
                gcpmemcard_AppendLogf(String__CCP_MemCard_FreeSector_d_sectorSize_d, *pr, ss);
            } else {
                *pr = 0;
                gcpmemcard_AppendLogf(String__CCP_MemCard_FreeSector_d_sectorSize_d__1, 0, ss);
            }
            CARDUnmount(chan);
        }
    }
}
static inline void rscSetChan(s32 chan) {
    GcpMemCardWork* s = &gcpMemCardWork;
    if (chan >= 0 && chan <= 1) {
        s->chan = chan;
    }
}
static inline void rscLayout(s32 chan, McEntry* e, s32 pos, s32 i, s32 ss) {
    for (; i < 16; i++) {
        if (e[i].mode == 3) {
            break;
        }
        if (e[i].size > 0) {
            e[i].base = pos;
            e[i].count = gcpmemcard_CountPayloadSectorsCeil(e[i].size, ss);
            e[i].state[chan] = 1;
            if (e[i].mode == 1) {
                pos += e[i].count * 2;
            } else {
                pos += e[i].count;
            }
        }
    }
}
static inline void rscRefresh(McEntry* e, GcpMemCardWork* s) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if (e->mode == 3) {
            break;
        }
        if (e->size > 0) {
            switch (e->mode) {
            case 0:
                gcpmemcard_RefreshLinearRegionState(i);
                break;
            case 1:
                refreshMirrorRegion(s, i);
                break;
            case 2:
                gcpmemcard_RefreshRemappedRegionState(i);
                break;
            }
            gcpmemcard_AppendLogf(String__GCP_MemCard_region_check_d_type_d, i, e->mode);
        }
        e++;
    }
}
#pragma inline_max_size(10000)
static inline void rscBody(s32 chan, McDesc* desc, s32* ret, s32* res) {
    s32 r;
    McEntry* e;
    s32 ss;
    McIcon* info;
    s32 pos;
    s32 total;
    s32 rest;

    ss = gcpMemCardWork.slot[chan].sectorSize;
    *ret = 0;
    rscFreeSectors(chan, ss, &r);
    e = desc ? desc->entries : NULL;
    info = desc ? desc->icon : NULL;
    rscSetChan(chan);
    gcpMemCardWork.desc = desc;
    if (desc) {
        desc->icon = info;
    }
    if (gcpMemCardWork.desc) {
        gcpMemCardWork.desc->entries = e;
    }
    if (r < 0) {
        *res = r;
        return;
    }
    if (desc) {
        if (info) {
            gcpmemcard_UpdateIconDataSectorCount(info, ss);
        }
        if (e) {
            pos = info->regionCount;
            e[0].base = pos;
            rest = ss - (gcpmemcard_CalcIconDataSize(info) % ss + 0x20);
            e[0].count = gcpmemcard_CountPayloadSectorsCeil(e[0].size <= rest ? 0 : e[0].size - rest, ss);
            e[0].state[chan] = 1;
            rscLayout(chan, e, pos + e[0].count, 1, (s32)ss);
        }
        if (info && e) {
            total = calcSaveSectorCount(e, info, (s32)ss);
            gcpMemCardWork.needSectors = total;
            gcpmemcard_AppendLogf(String__GCP_MemCard_Need_Sector_d, total);
        }
        gcpMemCardWork.freeSectors = r;
        gcpmemcard_AppendLogf(String__GCP_MemCard_Free_Sector_d, r);
        *ret = gcpmemcard_PreloadSaveFile();
        if (*ret != 0) {
            *res = *ret;
            return;
        }
        rscRefresh(e, &gcpMemCardWork);
    }
    *res = *ret;
}
s32 gcpmemcard_RebuildSaveContext(s32 chan, McDesc* desc) {
    s32 res;
    s32 ret;

    rscBody(chan, desc, &ret, &res);
    return res;
}
#pragma pop

static inline s32 getReqChan(GcpMemCardRequest* req) {
    return req != NULL ? req->chan : 0;
}
static inline McDesc* getReqDesc(GcpMemCardRequest* req) {
    return req != NULL ? req->desc : NULL;
}
static inline McDesc* getCurDesc(void) {
    GcpMemCardWork* g = &gcpMemCardWork;
    return g->desc;
}
static inline BOOL isSaveContextCurrent(GcpMemCardRequest* req) {
    McDesc* a;
    McDesc* b;
    if (gcpMemCardWork.chan != getReqChan(req)) {
        return FALSE;
    }
    a = getCurDesc();
    b = req != NULL ? req->desc : NULL;
    if (a != b) {
        return FALSE;
    }
    if (a == NULL || b == NULL) {
        return FALSE;
    }
    return TRUE;
}
s32 gcpmemcard_EnsureSaveContextCurrent(GcpMemCardRequest* req) {
    GcpMemCardWork* s = &gcpMemCardWork;
    BOOL stale;
    s32 r;

    if (gcpmemcard_GetSlotContextDirty(s->chan) == 0) {
        if (isSaveContextCurrent(req)) {
            stale = FALSE;
        } else {
            stale = TRUE;
        }
    } else {
        stale = TRUE;
    }
    if (stale) {
        r = cardResultToMemCardResult(gcpmemcard_RebuildSaveContext(getReqChan(req), getReqDesc(req)));
        if (r == 0xD) {
            return r;
        }
        gcpmemcard_SetSlotContextDirty(s->chan, 0);
        gcpMemCardWork.slot[s->chan].state = gcpmemcard_CheckSaveSpaceStatus();
        gcpMemCardWork.slot[s->chan].result = fn_gcpmemcard_RefreshSlotCardStatus(s->chan);
    }
    return 0;
}

GcpMemCardRequest* gcpmemcard_GetActiveWorkerRequest(void)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    OSMutex* m = &base->mutex[1];
    GcpMemCardRequest* r;

    OSLockMutex(m);
    r = &base->req[base->rd];
    OSUnlockMutex(m);
    return r;
}

void* gcpmemcard_WorkerLoop(void* unused)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    BOOL diff;
    OSMutex* m = &base->mutex[1];

    while (gcpMemCardWork.workerRunning != 0) {
        OSLockMutex(m);
        diff = base->rd != base->wr;
        OSUnlockMutex(&base->mutex[1]);
        if (diff) {
            gcpmemcard_StepWorkerRequest();
        } else {
            gcpmemcard_SuspendWorkerThread();
        }
    }
    return 0;
}
#undef gcpMemCardWork

static inline void initMutexes(void)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        OSInitMutex(&gcpMemCardWork.mutex[i]);
    }
}

void gcpmemcard_Init(s32 arg)
{
    GcpMemCardWork* base = &gcpMemCardWork;
    OSMutex* m;

    CARDInit();
    gcpmemcard_FillBytes(&gcpMemCardWork, 0, sizeof(GcpMemCardWork));
    initMutexes();
    m = &gcpMemCardWork.mutex[0];
    OSLockMutex(m);
    gcpMemCardWork.state = 0;
    OSUnlockMutex(m);
    base->slot[0].probeResult = CARD_RESULT_NOCARD;
    base->slot[1].probeResult = CARD_RESULT_NOCARD;
    base->workerRunning = 1;
    gcpMemCardWork.slot[0].result = 1;
    gcpMemCardWork.slot[1].result = 1;
    gcpmemcard_InitWorkerThreadDefaults();
    gcpmemcard_SetWorkerStack(base->stack, sizeof(base->stack));
    gcpmemcard_SetWorkerPriority(arg);
    gcpmemcard_SetWorkerFunc(gcpmemcard_WorkerLoop);
    gcpmemcard_StartWorkerThread(0);
}

s32 gcpmemcard_GetSlotContextDirty(s32 i)
{
    GcpMemCardWork* b = &gcpMemCardWork;
    s32 level = OSDisableInterrupts();
    s32 r = b->slot[i].changed[0];

    OSRestoreInterrupts(level);
    return r;
}

s32 gcpmemcard_GetSlotProbeChanged(s32 i)
{
    GcpMemCardWork* b = &gcpMemCardWork;
    s32 level = OSDisableInterrupts();
    s32 r = b->slot[i].changed[1];

    OSRestoreInterrupts(level);
    return r;
}

void gcpmemcard_SetSlotContextDirty(s32 i, s32 v)
{
    GcpMemCardWork* b = &gcpMemCardWork;
    s32 level = OSDisableInterrupts();

    b->slot[i].changed[0] = v;
    OSRestoreInterrupts(level);
}

s32 gcpmemcard_SetSlotProbeChanged(s32 i, s32 v)
{
    GcpMemCardWork* b = &gcpMemCardWork;
    s32 level = OSDisableInterrupts();

    b->slot[i].changed[1] = v;
    OSRestoreInterrupts(level);
}

s32 gcpmemcard_PollCardProbeStatus(void)
{
    s32 chan;
    s32 changed;
    s32 irq;
    s32 r;
    s32 tries;
    s32 var;

    changed = 0;

    irq = OSDisableInterrupts();
    for (chan = 0; chan < 2; chan++) {
        tries = 0;
        do {
            r = CARDProbeEx(chan, &gcpMemCardWork.slot[chan].memSize, &gcpMemCardWork.slot[chan].sectorSize);
            if (r == 0) {
                break;
            }
            tries++;
        } while (tries < 10);
        if (r != gcpMemCardWork.slot[chan].probeResult) {
            if (r == -1) {
                OSRestoreInterrupts(irq);
                return 0;
            }
            gcpMemCardWork.slot[chan].changed[0] = 1;
            gcpMemCardWork.slot[chan].changed[1] = 1;
            switch (r) {
            case -1: var = 0xB; break;
            case -3: var = 0xE; break;
            case -2: var = 0xF; break;
            case -4: var = 6; break;
            case 0: var = 0; break;
            case -5:
            case -128: var = 0xD; break;
            case -13: var = 9; break;
            case -6: var = 0xA; break;
            case 1:
            case -14:
            default: var = 0xC; break;
            }
            gcpMemCardWork.slot[chan].result = var;
            changed = 1;
        }
        gcpMemCardWork.slot[chan].probeResult = r;
    }
    OSRestoreInterrupts(irq);
    return changed;
}
