#include "types.h"
#include "dolphin/os.h"
#include "game/lbheap.h"
#include "game/lbnet.h"
#include "game/lbmemory.h"
#include "game/gmmain.h"
#include "dolphin/netstate.h"
#include "sysdolphin/baselib/debug.h"
#include "msl/string.h"
#include "game/lbaudio.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/dvd.h"
#include "sysdolphin/baselib/spline.h"
#include "game/padalarm.h"

u32 DebugLap;
s32 TotalMemorySize;
LbNetState lbNetState;
LbNetPacket lbNetEmulateCirculation;

void* lbNetAlloc(u32 name, s32 size) {
    void* p;
    HSD_AllocEntry* r;
    if (size > 0) {
        OSLockMutex((OSMutex*)lbNetState.mutex);
        size = (size + 0x1F) & ~0x1F;
        r = lbheap_Alloc(LbHeapKind_Net, size);
        if (r != NULL) {
            p = r->addr;
        } else {
            p = NULL;
        }
        TotalMemorySize += size;
        OSUnlockMutex((OSMutex*)lbNetState.mutex);
        return p;
    }
    return NULL;
}

void lbNetFree(u32 name, void* p, s32 size) {
    if (p != NULL && size > 0) {
        OSLockMutex((OSMutex*)lbNetState.mutex);
        lbheap_Free(LbHeapKind_Net, p);
        size = (size + 0x1F) & ~0x1F;
        TotalMemorySize -= size;
        OSUnlockMutex((OSMutex*)lbNetState.mutex);
    }
}

BOOL lbNetIsInitialized(void) {
    return lbNetState.initialized != 0;
}

s32 lbNetGetLinkMode(void) {
    return lbNetState.link_mode;
}

BOOL lbNetIsLinked(void) {
    return lbNetState.link_mode != 0;
}

void lbNetClearError(void) {
    lbNetState.error = 0;
    LANClearError();
}

void lbNetSetError(s32 error) {
    lbNetState.error = error;
}

char* root_xml_Wrapper = "<?xml version=\"1.0\"?>\r\n<root xmlns=\"urn:schemas-upnp-org:device-1-0\">\r\n   <specVersion>\r\n       <major>1</major>\r\n       <minor>0</minor>\r\n   </specVersion>\r\n   <device>\r\n       <deviceType>urn:schemas-upnp-org:device:Basic:1</deviceType>\r\n       <friendlyName>Kirby AIR RIDE</friendlyName>\r\n       <manufacturer>Nintendo of America Inc.</manufacturer>\r\n       <manufacturerURL>http://www.nintendo.com/</manufacturerURL>\r\n       <modelDescription>NINTENDO GAMECUBE Title</modelDescription>\r\n       <modelName>DOL-GKYE-USA</modelName>\r\n       <modelURL>http://www.nintendo.com/gcn/gkye/index.html</modelURL>\r\n       <UDN>uuid:xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx</UDN>\r\n   </device>\r\n</root>\r\n";

s32 lbNetGetError(void) {
    if (lbNetState.error != 0) {
        return lbNetState.error;
    }
    switch (LANGetError()) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: return 5;
    case 6: return 6;
    case 7: return 7;
    case 8: return 8;
    case 9: return 9;
    case 10: return 10;
    }
    __assert("lbnet.c", 0x161, "0");
    return 0;
}

s32 fn_lbNetHasAdapter(void) {
    return LANIsAdapterPresent();
}

void fn_lbNetInitLan(void) {
    LAN_Init();
}

void lbNetInit(void) {
    OSInitMutex((OSMutex*)lbNetState.mutex);
    LANInitWithConfig(lbNetAlloc, lbNetFree, root_xml_Wrapper);
    lbNetState.initialized = 1;
}

s32 fn_lbNetIsReady(void) {
    return LANIsReady();
}

void lbNetStartDisconnect(void) {
    LANStartCleanup();
}

s32 lbNetIsDisconnectStarted(void) {
    return LANIsCleanupStarted();
}

s32 lbNetIsDisconnectFinished(void) {
    return LANIsCleanupFinished();
}

void lbNetExit(void) {
    LANExit();
    if ((u32)TotalMemorySize != 0) {
        __assert("lbnet.c", 0x1b4, "TotalMemorySize == 0");
    }
    lbNetState.error = 0;
    lbNetState.initialized = 0;
}

void lbNetStartConnect(u8 expectedCount, u8 waitSeconds) {
    LANStartConnect(expectedCount, waitSeconds);
}

s32 lbNetIsConnectFinished(void) {
    return LANIsConnectFinished();
}

void lbNetJoinConnect(void) {
    LANJoinConnect();
}

s32 lbNetGetConnectSecondsLeft(void) {
    return LANGetConnectSecondsLeft();
}

u8 lbNetGetGcCount(void) {
    if (lbNetState.emulate) {
        return lbNetState.gc_count;
    }
    return LANGetMemberCount();
}

u8 lbNetGetGcIndex(void) {
    if (lbNetState.emulate) {
        return lbNetState.local_index;
    }
    return LANGetSelfIndex();
}

/* the LAN thread's callback: takes the frame received from the console before this one and fills the frame to send on */
static s32 lbNetCirculate(void* received, void* reply) {
    LbNetPacket* net_recv = received;
    LbNetPacket* out = reply;
    HSD_PadData now;
    HSD_PadData pd[4];
    LbNetCirculationData h;
    s32 result;
    LbNetCirculationData* ih;
    LbNetCirculationData* oh;
    LbNetCirculationData* gh;
    s32 i;
    u32 j;
    s32 n;
    u8 bad;
    s32 ok;
    s32 ok2;
    u8 q;

    result = 0;
    HSD_ASSERTSTR("lbnet.c", 0x216, (net_recv == NULL && DebugLap == 0) ||
                          (net_recv != NULL && DebugLap == net_recv->lap), "(net_recv == NULL && DebugLap == 0) || (net_recv != NULL && DebugLap == net_recv->lap)");
    HSD_ASSERTSTR("lbnet.c", 0x217, net_recv == NULL || net_recv->len == sizeof(LbNetCirculationData), "net_recv == NULL || net_recv->len == sizeof(LbNetCirculationData)");
    if (net_recv != NULL) {
        DebugLap++;
    }
    if (lbNetState.local_index == 0) {
        PadAlarm_ReceiveMessage(1);
    }
    if (net_recv != NULL) {
        ih = (LbNetCirculationData*)net_recv->data;
    } else {
        ih = NULL;
    }
    oh = (LbNetCirculationData*)out->data;
    gh = &lbNetState.data;
    if (lbNetState.frame != 0) {
        bad = 0;
        for (i = 0; i < lbNetState.local_index; i++) {
            h.e[i] = gh->e[i];
        }
        for (; i < 4; i++) {
            h.e[i] = ih->e[i];
        }
        h.hdr = ih->hdr;
        if (lbNetState.local_index == 0) {
            for (i = 0; i < lbNetState.gc_count; i++) {
                if (h.e[i].a == 0) {
                    break;
                }
            }
            if (i == lbNetState.gc_count) {
                result = 1;
                goto end;
            }
        }
        if (lbNetState.var_link_ended != 0) {
            bad = 1;
        }
        for (i = 0; i < lbNetState.gc_count; i++) {
            if (h.e[i].b == 5) {
                bad = 1;
                break;
            }
        }
        if (lbNetState.seed_sync == 1) {
            ok = 0;
            if (lbNetState.emulate != 0) {
                for (i = 0; i < lbNetState.gc_count; i++) {
                    if (h.e[i].c != 0) {
                        ok = 1;
                        break;
                    }
                }
            } else {
                for (i = 0; i < lbNetState.gc_count; i++) {
                    if (h.e[i].c == 0) {
                        break;
                    }
                }
                if (i == lbNetState.gc_count) {
                    ok = 1;
                }
            }
            if (ok != 0) {
                lbNetState.seed_sync = 2;
                lbNetState.sync_seed = h.hdr;
            } else {
                bad = 1;
            }
        }
        if (lbNetState.var_info_sync == 1) {
            ok2 = 0;
            if (lbNetState.emulate != 0) {
                for (i = 0; i < lbNetState.gc_count; i++) {
                    if (h.e[i].d != 0) {
                        ok2 = 1;
                        break;
                    }
                }
            } else {
                for (i = 0; i < lbNetState.gc_count; i++) {
                    if (h.e[i].d == 0) {
                        break;
                    }
                }
                if (i == lbNetState.gc_count) {
                    ok2 = 1;
                }
            }
            if (ok2 != 0) {
                lbNetState.var_info_sync = 2;
                if (lbNetState.emulate != 0) {
                    for (i = 0; i < lbNetState.gc_count; i++) {
                        lbNetState.min_version = lbNetState.entries[i].version = h.e[lbNetState.local_index].ent.version;
                        for (j = 0; j < 0x18; j++) {
                            lbNetState.entries[i].unlock_bits[j] = h.e[lbNetState.local_index].ent.unlock_bits[j];
                        }
                    }
                } else {
                    lbNetState.min_version = 0xFF;
                    for (i = 0; i < lbNetState.gc_count; i++) {
                        lbNetState.entries[i].version = h.e[i].ent.version;
                        if (lbNetState.min_version > h.e[i].ent.version) {
                            lbNetState.min_version = h.e[i].ent.version;
                        }
                        for (j = 0; j < 0x18; j++) {
                            lbNetState.entries[i].unlock_bits[j] = h.e[i].ent.unlock_bits[j];
                        }
                    }
                }
                lbNetState.rand_seed = h.hdr;
            }
        }
        if (bad == 0) {
            for (i = 0; i < 4; i++) {
                pd[i] = h.e[i].pad;
            }
            HSD_PadPushMappedRawQueue(pd, 0);
        }
    }
    if (lbNetState.frame == 0 && (lbNetState.emulate != 0 || lbNetState.local_index == 0)) {
        oh->hdr = 0;
        for (i = 0; i < 4; i++) {
            memset(&oh->e[i].pad, 0, sizeof(HSD_PadData));
            oh->e[i].pad.stat[0].err = -1;
            oh->e[i].pad.stat[1].err = -1;
            oh->e[i].pad.stat[2].err = -1;
            oh->e[i].pad.stat[3].err = -1;
            oh->e[i].a = 0;
            oh->e[i].b = 0;
            oh->e[i].c = 0;
            oh->e[i].d = 0;
            oh->e[i].ent.version = 0;
            {
                u32 k;
                for (k = 0; k < 0x18; k++) {
                    oh->e[i].ent.unlock_bits[k] = 0;
                }
            }
        }
    } else {
        *oh = *ih;
    }
    if (lbNetState.var_link_ended == 0) {
        HSD_PadReadStatus(&now);
        HSD_PadResetRawErrorChannels(&now);
        oh->e[lbNetState.local_index].pad = now;
    } else {
        oh->e[lbNetState.local_index].a = 1;
    }
    q = HSD_PadGetMappedRawQueueCount();
    if (q != 0) {
        PadAlarm_SendMessage(0);
    }
    oh->e[lbNetState.local_index].b = q;
    if (lbNetState.seed_sync == 1) {
        oh->e[lbNetState.local_index].c = 1;
        if (lbNetState.local_index == 0) {
            oh->hdr = lbNetState.sync_seed;
        }
    } else {
        oh->e[lbNetState.local_index].c = 0;
    }
    if (lbNetState.var_info_sync == 1) {
        oh->e[lbNetState.local_index].d = 1;
        oh->e[lbNetState.local_index].ent.version = lbNetState.entries[lbNetState.local_index].version;
        for (j = 0; j < 0x18; j++) {
            oh->e[lbNetState.local_index].ent.unlock_bits[j] = lbNetState.entries[lbNetState.local_index].unlock_bits[j];
        }
        if (lbNetState.local_index == 0) {
            oh->hdr = lbNetState.rand_seed;
        }
    } else {
        oh->e[lbNetState.local_index].d = 0;
    }
    out->len = 0x154;
    if (lbNetState.frame != 0 || lbNetState.local_index != 0 || lbNetState.emulate != 0) {
        *gh = *ih;
    }
    lbNetState.frame++;
end:
    return result;
}

void lbNetEmulateCirculate(void) {
    lbNetCirculate(&lbNetEmulateCirculation, &lbNetEmulateCirculation);
    lbNetEmulateCirculation.lap++;
}

void lbNetInitLink(s32 gc_count, s32 gc_index, u8* unlock_bits, s32 size) {
    s32 intr;
    s32 v;
    u32 i;

    intr = (s32)OSDisableInterrupts();
    DebugLap = 0;
    v = 1;
    if (gc_count == 2) {
        v = 2;
    }
    lbNetState.link_mode = v;
    lbNetState.gc_count = gc_count;
    lbNetState.local_index = gc_index;
    lbNetState.frame = 0;
    lbNetState.seed_sync = 0;
    lbNetState.var_link_ended = 0;
    lbNetState.var_info_sync = 1;
    lbNetState.min_version = lbNetState.entries[gc_index].version = DVDGetCurrentDiskID()->gameVersion;
    if (lbNetState.local_index == 0) {
        lbNetState.rand_seed = *HSD_RandSeedPtr;
    }
    if (unlock_bits != NULL) {
        for (i = 0; i < 0x18; i++) {
            lbNetState.entries[gc_index].unlock_bits[i] = unlock_bits[i];
        }
    }
    HSD_PadClearMasterStatus();
    HSD_PadClearMappedMasterStatus();
    HSD_PadClearCopyStatus();
    HSD_PadClearMappedCopyStatus();
    HSD_PadFlushQueue(1);
    HSD_PadFlushMappedQueue(1);
    HSD_PadState.local_gc_index = gc_index;
    HSD_PadState.port[0].a = -1;
    HSD_PadState.port[0].b = -1;
    HSD_PadState.port[1].a = -1;
    HSD_PadState.port[1].b = -1;
    HSD_PadState.port[2].a = -1;
    HSD_PadState.port[2].b = -1;
    HSD_PadState.port[3].a = -1;
    HSD_PadState.port[3].b = -1;
    (s32)OSRestoreInterrupts(intr);
}

void lbNetStartNetwork(void* unlock_bits, s32 size) {
    u8 gc_index = lbNetGetGcIndex();
    lbNetInitLink(lbNetGetGcCount(), gc_index, unlock_bits, size);
    lbNetState.emulate = 0;
    LANStartNetwork(lbNetCirculate);
}

void lbNetStartEmulate(s32 gc_count, s32 gc_index, void* unlock_bits, s32 size) {
    lbNetInitLink(gc_count, gc_index, unlock_bits, size);
    lbNetState.emulate = 1;
    lbNetEmulateCirculation.lap = 0;
    lbNetEmulateCirculation.len = sizeof(LbNetCirculationData);
    PadAlarm_SetCallback(lbNetEmulateCirculate);
}

void lbNetRequestSeedSync(void) {
    s32 intr;
    if (lbNetState.link_mode != 0) {
        intr = (s32)OSDisableInterrupts();
        lbNetState.seed_sync = 1;
        HSD_PadFlushMappedQueue(1);
        if (lbNetState.local_index == 0) {
            lbNetState.sync_seed = *HSD_RandSeedPtr;
        }
        (s32)OSRestoreInterrupts(intr);
    }
}

void lbNetApplySeedSync(void) {
    s32 intr;
    if (lbNetState.link_mode != 0) {
        intr = (s32)OSDisableInterrupts();
        if (lbNetState.seed_sync == 2) {
            lbNetState.seed_sync = 0;
            *HSD_RandSeedPtr = lbNetState.sync_seed;
        }
        (s32)OSRestoreInterrupts(intr);
    }
}

void* lbNetGetUnlockBits(u8 i) {
    return lbNetState.entries[i].unlock_bits;
}

void lbNetRestoreRandSeed(void) {
    *HSD_RandSeedPtr = lbNetState.rand_seed;
}

void lbNetUnlink(void) {
    s32 intr = (s32)OSDisableInterrupts();
    lbNetState.var_link_ended = 1;
    lbNetState.link_mode = 0;
    HSD_PadClearMasterStatus();
    HSD_PadClearMappedMasterStatus();
    HSD_PadClearCopyStatus();
    HSD_PadClearMappedCopyStatus();
    HSD_PadFlushQueue(1);
    HSD_PadFlushMappedQueue(1);
    HSD_PadState.local_gc_index = 0;
    HSD_PadState.port[0].a = 0;
    HSD_PadState.port[0].b = 0;
    HSD_PadState.port[1].a = 0;
    HSD_PadState.port[1].b = 1;
    HSD_PadState.port[2].a = 0;
    HSD_PadState.port[2].b = 2;
    HSD_PadState.port[3].a = 0;
    HSD_PadState.port[3].b = 3;
    (s32)OSRestoreInterrupts(intr);
}

void lbNetQuitLink(void) {
    s32 intr = (s32)OSDisableInterrupts();
    lbNetState.var_link_ended = 1;
    lbNetState.link_mode = 0;
    HSD_PadClearMasterStatus();
    HSD_PadClearMappedMasterStatus();
    HSD_PadClearCopyStatus();
    HSD_PadClearMappedCopyStatus();
    HSD_PadFlushQueue(1);
    HSD_PadFlushMappedQueue(1);
    HSD_PadState.local_gc_index = 0;
    HSD_PadState.port[0].a = 0;
    HSD_PadState.port[0].b = 0;
    HSD_PadState.port[1].a = 0;
    HSD_PadState.port[1].b = 1;
    HSD_PadState.port[2].a = 0;
    HSD_PadState.port[2].b = 2;
    HSD_PadState.port[3].a = 0;
    HSD_PadState.port[3].b = 3;
    (s32)OSRestoreInterrupts(intr);
}

s32 lbNetIsNetworkFinished(void) {
    return LANIsNetworkFinished();
}

void lbNetJoinNetwork(void) {
    LANJoinNetwork();
}

void lbNetClearState(void) {
    lbNetState.initialized = 0;
    lbNetState.link_mode = 0;
    lbNetState.error = 0;
}

