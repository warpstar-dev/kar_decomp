#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "msl/string.h"
#include "msl/extras.h"
#include "msl/stdio.h"
#include "dolphin/upnp.h"
#include "dolphin/netstate.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/socket.h"

/* UPnP / SSDP: the handlers of a NOTIFY and of an M-SEARCH answer keep the table of the other consoles, the setup makes the
 * root device description and the advertisement table, and the last functions list the live consoles and stop the service. */

/* UPnPUuid.c takes the uuids as IPUuid* (the net library's header); they are plain bytes here */
extern s32 UPnPScanUuid(char*, u8*);
extern s32 UPnPCompareUuid(u8*, void*);
extern char* UPnPGetUuidString(void*, char*);
static char ssdpEntryStrings[6][0x80];
/* the SSDP and HTTP server threads and their stacks (.bss; mkdd BBAMgr's names) */
static OSThread sSSDPThread;
static OSThread sHTTPThread;
static u8 saSSDPStack[0x4000];
static u8 saHTTPStack[0x4000];

static SSDPDevice ssdpDevices[3];
static SSDPEntry ssdpEntries[3];

static SSDPConfig sSSDPServiceConfig = { &sSSDPThread, saSSDPStack + sizeof(saSSDPStack), sizeof(saSSDPStack), 8, UPnPOnNotify, 1 };
static SSDPSearchInfo sSearchInfo = { "upnp:rootdevice", UPnPOnSearchResponse };
static UPnPHttpFile sHttpFile = { "/rootDesc.xml", 0, 0 };
static UPnPHttpConfig sHTTPServiceConfig = { &sHTTPThread, saHTTPStack + sizeof(saHTTPStack), sizeof(saHTTPStack), 0x14, &sHttpFile, 1 };

/* Fill in the advertised NT / USN pairs from a uuid made of the MAC address and the disc id, and the same uuid in the
 * description's UDN element. Compiled ahead of the handlers: its literals and tables come first in the file's data. */
static void setupDevice(UPnPHttpFile* file)
{
    u8 ctx[0x10];
    u8 mac[12];
    char tmp[0x28];
    DVDDiskID* disk;
    char* p;

    disk = DVDGetCurrentDiskID();
    IPGetMacAddr(0, mac);
    memmove(mac + 6, disk->gameName, 4);
    memmove(mac + 10, disk->company, 2);
    UPnPCreateUuidFromName(ctx, UPnPUdnNameSpace, mac, 0xC);
    sprintf(ssdpEntryStrings[0], "upnp:rootdevice");
    sprintf(ssdpEntryStrings[1], "uuid:%s", UPnPGetUuidString(ctx, tmp));
    sprintf(ssdpEntryStrings[2], "urn:schemas-upnp-org:device:Basic:1");
    sprintf(ssdpEntryStrings[3], "uuid:%s::%s", UPnPGetUuidString(ctx, tmp), ssdpEntryStrings[0]);
    sprintf(ssdpEntryStrings[4], "uuid:%s", UPnPGetUuidString(ctx, tmp));
    sprintf(ssdpEntryStrings[5], "uuid:%s::%s", UPnPGetUuidString(ctx, tmp), ssdpEntryStrings[2]);
    p = strstr((char*)file->data, "<UDN>uuid:");
    memmove(p + 0xA, UPnPGetUuidString(ctx, tmp), 0x24);
    ssdpEntries[0].name = ssdpEntryStrings[0];
    ssdpEntries[1].name = ssdpEntryStrings[1];
    ssdpEntries[2].name = ssdpEntryStrings[2];
    ssdpEntries[0].usn = ssdpEntryStrings[3];
    ssdpEntries[1].usn = ssdpEntryStrings[4];
    ssdpEntries[2].usn = ssdpEntryStrings[5];
}

/* Find the live table entry of *ip (and uuid, when given), dropping expired entries on the way. The table is
 * indexed (`&ssdpDevices[i]`): the strength-reduced walker is then a copy of the shared table address. */
static inline SSDPDevice* ssdpFindDevice(u32* ip, u8* uuid)
{
    SSDPDevice* d;
    s32 i;
    SSDPDevice* found;
    s32 en;
    OSTime now;

    en = OSDisableInterrupts();
    found = NULL;
    now = OSGetTime();
    for (i = 0; i < 3; i++) {
        d = &ssdpDevices[i];
        if (d->ip != 0) {
            if (d->expiry < now) {
                memset(d, 0, 0x20);
            } else if (d->ip == *ip && (uuid == NULL || UPnPCompareUuid(uuid, d) == 0)) {
                found = d;
                break;
            }
        }
    }
    OSRestoreInterrupts(en);
    return found;
}

void UPnPOnNotify(char* req, u32* ip)
{
    s32 en;
    char usn[0x50];
    char server[0x40];
    char nts[0x10];
    u8 uuid[0x10];
    u32 myip;
    u32 mask;
    s32 maxage;
    SSDPDevice* d;

    if (req == NULL || ip == NULL) {
        return;
    }
    UPnPGetHostAddr(&myip);
    UPnPGetNetmask(&mask);
    if ((*ip & mask) != (myip & mask)) {
        return;
    }
    if (HTTPGetHeader(req, "USN", usn, 0x50) <= 0) {
        return;
    }
    if (strnicmp(usn, "uuid:", 5) != 0) {
        return;
    }
    if (UPnPScanUuid(usn + 5, uuid) < 0) {
        return;
    }
    if (strcmpi(usn + 0x29, "::upnp:rootdevice") != 0) {
        return;
    }
    if (HTTPGetHeader(req, "NTS", nts, 0x10) <= 0) {
        return;
    }
    if (strcmpi(nts, "ssdp:alive") == 0) {
        if (HTTPGetHeader(req, "SERVER", server, 0x40) <= 0) {
            return;
        }
        if (strcmp(SSDPGetServerName(), server) != 0) {
            return;
        }
        maxage = SSDPGetCacheControlMaxAge(req);
        if (maxage <= 0) {
            return;
        }
        {
            s32 i;

            d = ssdpFindDevice(ip, NULL);
            if (d == NULL) {
                for (i = 0; i < 3; i++) {
                    d = &ssdpDevices[i];
                    if (d->ip == 0) {
                        break;
                    }
                }
                if (i >= 3) {
                    return;
                }
                d->ip = *ip;
            }
        }
        memmove(d, uuid, 0x10);
        d->expiry = OSGetTime() + (OSTime)maxage * 40500000;
    } else if (strcmpi(nts, "ssdp:byebye") == 0) {
        d = ssdpFindDevice(ip, uuid);
        if (d != NULL) {
            memset(d, 0, 0x20);
        }
    }
}

void UPnPOnSearchResponse(char* msg, u32* addr, SSDPSearchInfo* info)
{
    s32 maxage;
    SSDPDevice* e;
    s32 i;
    u32 local;
    u32 mask;
    char server[0x40];
    char usn[0x50];
    u8 uuid[0x10];

    if (msg == NULL || addr == NULL) {
        return;
    }
    UPnPGetHostAddr(&local);
    UPnPGetNetmask(&mask);
    if ((*addr & mask) != (local & mask)) {
        return;
    }
    if (HTTPGetStatus(msg) != 200) {
        return;
    }
    if (HTTPGetHeader(msg, "USN", usn, 0x50) <= 0) {
        return;
    }
    if (strnicmp(usn, "uuid:", 5) != 0) {
        return;
    }
    if (UPnPScanUuid(usn + 5, uuid) < 0) {
        return;
    }
    if (strcmpi(usn + 0x29, "::upnp:rootdevice") != 0) {
        return;
    }
    if (HTTPGetHeader(msg, "SERVER", server, 0x40) <= 0) {
        return;
    }
    if (strcmp(SSDPGetServerName(), server) != 0) {
        return;
    }
    maxage = SSDPGetCacheControlMaxAge(msg);
    if (maxage <= 0) {
        return;
    }
    e = ssdpFindDevice(addr, NULL);
    if (e == NULL) {
        for (i = 0; i < 3; i++) {
            e = &ssdpDevices[i];
            if (e->ip == 0) {
                break;
            }
        }
        if (i >= 3) {
            return;
        }
        e->ip = *addr;
        memmove(e, uuid, 0x10);
    }
    e->expiry = OSGetTime() + (OSTime)maxage * 40500000;
}

void UPnPInit(char* desc)
{
    UPnPHttpFile* d;

    SSDPInit(&sSSDPServiceConfig);
    d = &sHttpFile;
    d->data = (u8*)desc;
    d->size = strlen(desc);
    UPnPHttpInit(&sHTTPServiceConfig);
    setupDevice(d);
}

void UPnPClearDevices(void) {
    s32 enabled = (s32)OSDisableInterrupts();
    memset(ssdpDevices, 0, 0x60);
    OSRestoreInterrupts(enabled);
}

void UPnPStart(void) {
    s32 enabled = (s32)OSDisableInterrupts();
    memset(ssdpDevices, 0, 0x60);
    OSRestoreInterrupts(enabled);
    SSDPStart(ssdpEntries, 3);
    UPnPHttpStart();
}

void UPnPSearch(void) {
    SSDPSearch(&sSearchInfo);
}

u8 UPnPGetDeviceAddrs(SOInAddr* out) {
    OSTime now;
    u8 count = 0;
    s32 i;
    out[0].addr = 0;
    out[1].addr = 0;
    out[2].addr = 0;
    out[3].addr = 0;
    now = OSGetTime();
    for (i = 0; i < 3; i++) {
        s32 state = (s32)OSDisableInterrupts();
        u32 v = ssdpDevices[i].ip;
        if (v == 0) {
            OSRestoreInterrupts(state);
            continue;
        }
        if (ssdpDevices[i].expiry < now) {
            memset(&ssdpDevices[i], 0, 0x20);
            OSRestoreInterrupts(state);
        } else {
            out[count].addr = v;
            count++;
            OSRestoreInterrupts(state);
        }
    }
    return count;
}

void UPnPStop(void) {
    SSDPStop();
}

s32 UPnPIsStopped(void) {
    return SSDPGetState() == 1;
}
