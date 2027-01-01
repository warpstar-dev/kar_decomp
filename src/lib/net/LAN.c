#include "types.h"
#include "dolphin/exi.h"
#include "dolphin/socket.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/upnp.h"
#include "dolphin/os/OSThread.h"
#include "msl/runtime.h"
#include "msl/string.h"
#include "dolphin/netstate.h"
#include "game/lbnet.h"

/*
 * The LAN link: bringing up the network, the three worker threads (gathering the members, passing the data around the ring,
 * shutting down), the datagram layer and the error state. One file: lanState and its initial value are private to it.
 */

static LANState lanState;

static const LANState lanStateInit = {
    /* hostAddr */ 0, /* netmask */ 0, /* sock */ -1, /* error */ 0,
    /* linkState */ 0, { 0 }, /* linkWaitStart */ 0,
    /* startupStep */ 0, /* phase */ 0, /* startupTime */ 0, /* soStarted */ 0, /* ssdpStarted */ 0,
    /* waitSeconds */ 0, /* secondsLeft */ 0, { 0 },
    /* members */ { 0 }, /* memberCount */ 0, /* selfIndex */ 0, /* prevIndex */ 0, /* nextIndex */ 0, /* expectedCount */ 0, { 0 },
    /* connectAlarm */ { 0 }, /* connectRunning */ 0, /* connectPriority */ 10, /* connectQueue */ { 0 },
    /* netRole */ 0, /* netCallback */ NULL, /* netAlarm */ { 0 }, /* netRunning */ 0, /* netPriority */ 2, /* netQueue */ { 0 },
    /* cleanupAlarm */ { 0 }, /* cleanupRunning */ 0, /* cleanupPriority */ 10, /* cleanupQueue */ { 0 },
    /* exitRequest */ 0, { 0 }, /* thread */ { 0 }, /* stack */ { 0 }, /* stackSize */ 0x8000, /* rootDesc */ NULL,
    /* config: version, DHCP flag, timeWaitBuffer, rdhcp */
    { 0, 0x100, NULL, NULL, 1, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, 0x1000, 0, 0, 0, 0, NULL, NULL, NULL, NULL, 3 },
};

s32 LANIsAdapterPresent(void) {
    u32 v;

    if (EXIGetType(0, 2, &v) == 0 || v - 0x4020000 != 0x200) {
        return 0;
    }
    return 1;
}

void LAN_Init(void) {
    lanState = lanStateInit;
    if (LANIsAdapterPresent() == 1) {
        SOInit();
    }
}

void LANInitWithConfig(SOAllocFunc allocFunc, SOFreeFunc freeFunc, char* rootDesc) {
    if (LANGetError() == 0) {
        lanState = lanStateInit;
        lanState.config.alloc = allocFunc;
        lanState.config.free = freeFunc;
        lanState.rootDesc = rootDesc;
        SOInit();
    }
}

void LANStartupStep(void)
{
    SOSockAddrIn addr;
    BOOL link;
    u32 a;
    u32 b;
    LANState* g;
    LANState* h;

    if (LANGetError() != 0) {
        return;
    }
    g = &lanState;
    if (g->phase == 2) {
        return;
    }
    if (g->linkState == 0) {
        OSTime t = OSGetTime();
        g->linkState = 1;
        lanState.linkWaitStart = t;
        return;
    }
    if (g->linkState == 1) {
        IPGetLinkState(NULL, &link);
        if (link == 1) {
            g->linkState = 2;
        } else {
            if (OSGetTime() - lanState.linkWaitStart > 0x73DF160) {
                LANSetError(1);
                return;
            }
            return;
        }
    }
    if (g->phase == 0) {
        UPnPInit(lanState.rootDesc);
        SOStartup(&lanState.config);
        lanState.startupStep = 0;
        g->phase = 1;
        lanState.soStarted = 1;
    }
    h = &lanState;
    switch (h->startupStep) {
    case 0: {
        s32 en = (s32)OSDisableInterrupts();
        s32 err = IPGetConfigError(NULL);
        (s32)OSRestoreInterrupts(en);
        if (err == -100) {
            IPClearConfigError(NULL);
            SOCleanup();
            lanState.config.flag = 0x8000;
            SOStartup(&lanState.config);
            h->startupStep = 1;
            lanState.startupTime = OSGetTime();
        }
        break;
    }
    case 1:
        if (OSGetTime() - lanState.startupTime >= 0xC11E7A00LL) {
            LANSetError(6);
            return;
        }
        break;
    }
    UPnPGetHostAddr(&a);
    if (a == 0) {
        return;
    }
    lanState.hostAddr = a;
    UPnPGetNetmask(&b);
    lanState.netmask = b;
    lanState.sock = SOSocket(2, 2, 0);
    addr.addr = 0;
    addr.len = 8;
    addr.family = 2;
    addr.port = 0x6786;
    SOBind(lanState.sock, &addr);
    UPnPStart();
    lanState.ssdpStarted = 1;
    g->phase = 2;
}

s32 LANIsReady(void) {
    LANStartupStep();
    return lanState.phase == 2;
}

void LANConnectAlarmHandler(OSAlarm* alarm, OSContext* context) {
    OSWakeupThread(&lanState.connectQueue);
}

typedef struct LANMemberList {
    u8 num;
    SOInAddr ids[4];
} LANMemberList;

void* LANConnectThread(void* unused) {
    LANPacket out;
    LANPacket msg;
    LANMemberList info2;
    LANMemberList info;
    SOInAddr buf[4];
    SOInAddr min;
    SOInAddr from;
    SOInAddr tmp;
    s32 welcome;
    OSAlarm* alarm;
    u8 tries;
    s32 n;
    s32 i;
    s32 j;
    s32 mi;

    alarm = &lanState.connectAlarm;
    OSCreateAlarm(alarm);
    OSInitThreadQueue(&lanState.connectQueue);
    welcome = 0;
    tries = 0;
    lanState.secondsLeft = lanState.waitSeconds;
    while (lanState.secondsLeft != 0) {
        LANCheckExit();
        if (welcome == 0) {
            welcome = 100;
            UPnPSearch();
        } else {
            welcome--;
        }
        n = UPnPGetDeviceAddrs(buf) + 1;
        if (lanState.memberCount != n) {
            lanState.memberCount = n;
            lanState.secondsLeft = lanState.waitSeconds;
        }
        if (lanState.memberCount == lanState.expectedCount) {
            break;
        }
        if (lanState.memberCount > lanState.expectedCount) {
            goto fail;
        }
        OSSetAlarm(alarm, 0x3DCC50, LANConnectAlarmHandler);
        OSSleepThread(&lanState.connectQueue);
        tries++;
        if (tries == 10) {
            tries = 0;
            lanState.secondsLeft--;
        }
    }
    if (lanState.secondsLeft == 0) {
        goto fail9;
    }
    for (i = 1; i < lanState.memberCount; i++) {
        lanState.members[i] = buf[i - 1];
    }
    for (i = 0; i < lanState.memberCount - 1; i++) {
        tmp = lanState.members[i];
        min = tmp;
        mi = i;
        for (j = i + 1; j < lanState.memberCount; j++) {
            if (lanState.members[j].addr < min.addr) {
                min = lanState.members[j];
                mi = j;
            }
        }
        lanState.members[mi] = tmp;
        lanState.members[i] = min;
    }
    for (i = 0; i < lanState.memberCount; i++) {
        if (lanState.members[i].addr == lanState.hostAddr) {
            break;
        }
    }
    lanState.selfIndex = i;
    lanState.prevIndex = (i == 0) ? lanState.memberCount - 1 : i - 1;
    lanState.nextIndex = (i == lanState.memberCount - 1) ? 0 : i + 1;
    if (lanState.selfIndex != 0) {
        do {
            LANCheckExit();
            LANReceive(&from, &msg, 0xC11E7A0);
            if (msg.type == 7) {
                goto fail;
            }
        } while (from.addr != lanState.members[0].addr || msg.type != 0);
        LANGetPacketPayload(&msg, &info);
        if (lanState.memberCount != info.num) {
            goto fail;
        }
        for (i = 0; i < 4; i++) {
            if (lanState.members[i].addr != info.ids[i].addr) {
                goto fail;
            }
        }
        LANMakePacket(&out, 1, NULL);
        if (LANSendTo(&lanState.members[0], &out) < 0) {
            goto err;
        }
        for (;;) {
            LANCheckExit();
            LANReceive(&from, &msg, 0xC11E7A0);
            if (msg.type == 7) {
                goto fail;
            }
            if (from.addr == lanState.members[0].addr && msg.type == 2) {
                goto ok;
            }
        }
    }
    info2.num = lanState.memberCount;
    info2.ids[0] = lanState.members[0];
    info2.ids[1] = lanState.members[1];
    info2.ids[2] = lanState.members[2];
    info2.ids[3] = lanState.members[3];
    LANMakePacket(&out, 0, &info2);
    for (i = 1; i < lanState.memberCount; i++) {
        if (LANSendTo(&lanState.members[i], &out) < 0) {
            goto err;
        }
        do {
            LANCheckExit();
            LANReceive(&from, &msg, 0xC11E7A0);
            if (msg.type == 7) {
                goto fail;
            }
        } while (from.addr != lanState.members[i].addr || msg.type != 1);
    }
    LANMakePacket(&out, 2, NULL);
    for (i = 1; i < lanState.memberCount; i++) {
        if (LANSendTo(&lanState.members[i], &out) < 0) {
            goto err;
        }
    }
ok:
    return 0;
err:
    return 0;
fail9:
    LANSetError(9);
    return 0;
fail:
    LANSetError(8);
    return 0;
}

void LANStartConnect(u8 expectedCount, u8 waitSeconds) {
    if (lanState.connectRunning != 1) {
        lanState.expectedCount = expectedCount;
        lanState.waitSeconds = waitSeconds;
        lanState.memberCount = 1;
        lanState.members[0].addr = lanState.hostAddr;
        lanState.members[1].addr = 0;
        lanState.members[2].addr = 0;
        lanState.members[3].addr = 0;
        UPnPClearDevices();
        OSCreateThread(&lanState.thread, LANConnectThread, 0,
                          lanState.stack + lanState.stackSize,
                          lanState.stackSize, lanState.connectPriority, 0);
        lanState.connectRunning = 1;
        OSResumeThread(&lanState.thread);
    }
}

s32 LANGetConnectSecondsLeft(void) {
    u8 v;
    s32 enabled = (s32)OSDisableInterrupts();
    v = lanState.secondsLeft;
    OSRestoreInterrupts(enabled);
    return v;
}

u8 LANGetMemberCount(void) {
    u8 v;
    s32 enabled = (s32)OSDisableInterrupts();
    v = lanState.memberCount;
    OSRestoreInterrupts(enabled);
    return v;
}

u8 LANGetSelfIndex(void) {
    u8 v;
    s32 enabled = (s32)OSDisableInterrupts();
    v = lanState.selfIndex;
    OSRestoreInterrupts(enabled);
    return v;
}

s32 LANIsConnectFinished(void) {
    s32 r;
    if (lanState.connectRunning == 1) {
        r = OSIsThreadTerminated(&lanState.thread);
    } else {
        r = 1;
    }
    return r;
}

void LANJoinConnect(void) {
    if (lanState.connectRunning == 1) {
        OSJoinThread(&lanState.thread, 0);
        lanState.connectRunning = 0;
    }
}

void LANNetworkAlarmHandler(OSAlarm* alarm, OSContext* context) {
    OSWakeupThread(&lanState.netQueue);
}

void* LANNetworkThread(void* arg)
{
    LANState* g;
    OSAlarm* alarm;
    OSThreadQueue* queue;
    u32 expect;
    OSTime timeout;
    OSTime start;
    s32 ok;
    LANPacket out;
    LANPacket msg;
    LANPacket msg2;
    LbNetPacket info;
    LbNetPacket rinfo;
    SOInAddr from;
    SOInAddr from2;

    expect = 0;
    start = 0;
    alarm = &lanState.netAlarm;
    OSCreateAlarm(alarm);
    queue = &lanState.netQueue;
    OSInitThreadQueue(queue);
    if (LANIsHost() == 1) {
        lanState.netCallback(NULL, &info);
        info.lap = 0;
        LANMakePacket(&out, 3, &info);
        if (LANSendTo(&lanState.members[lanState.nextIndex], &out) < 0) {
            goto fail;
        }
    }
    if (LANIsHost() == 1) {
        timeout = 2025000;
    } else {
        timeout = 202500000;
    }
    g = &lanState;
    for (;;) {
        do {
            LANCheckExit();
            LANReceive(&from, &msg, timeout);
        } while (msg.type == 6);
        do {
            LANCheckExit();
            LANReceive(&from2, &msg2, 0);
        } while (msg2.type != 5);
        switch (msg.type) {
        case 3:
            if (from.addr != lanState.members[g->prevIndex].addr) {
                break;
            }
            LANGetPacketPayload(&msg, &rinfo);
            if (rinfo.lap == expect) {
                ok = g->netCallback(&rinfo, &info);
                expect++;
                if (LANIsHost() == 1) {
                    info.lap = expect;
                    start = 0;
                } else {
                    info.lap = expect - 1;
                }
            } else {
                ok = 0;
            }
            if (LANIsHost() == 1 && ok == 1) {
                s32 j;
                s32 i;
                LANMakePacket(&out, 4, NULL);
                for (i = 1; i < lanState.memberCount; i++) {
                    LANCheckExit();
                    for (j = 0; j < 3; j++) {
                        if (LANSendTo(&lanState.members[i], &out) < 0) {
                            goto fail;
                        }
                        OSSetAlarm(&lanState.netAlarm, 40500, LANNetworkAlarmHandler);
                        OSSleepThread(&lanState.netQueue);
                    }
                }
                goto ok;
            }
            LANMakePacket(&out, 3, &info);
            if (LANSendTo(&lanState.members[g->nextIndex], &out) < 0) {
                goto fail;
            }
            break;
        case 4:
            if (LANIsHost() != 0) {
                break;
            }
            if (from.addr == g->members[0].addr) {
                goto ok;
            }
            break;
        case 7:
            if (LANIsHost() == 1) {
                if (start == 0) {
                    start = OSGetTime();
                }
                if (OSGetTime() - start > 162000000) {
                    LANSetError(10);
                    goto fail;
                }
                if (LANSendTo(&lanState.members[g->nextIndex], &out) < 0) {
                    goto fail;
                }
                break;
            }
            LANSetError(10);
            goto fail;
        }
    }
ok:
    return 0;
fail:
    return 0;
}

void LANStartNetwork(s32 (*cb)(void*, void*)) {
    u32 size;
    if (lanState.netRunning != 1) {
        u8 flag = lanState.selfIndex;
        lanState.netCallback = cb;
        if (flag == 0) {
            lanState.netRole = 1;
        } else {
            lanState.netRole = 2;
        }
        size = lanState.stackSize;
        OSCreateThread(&lanState.thread, LANNetworkThread, 0,
                          lanState.stack + size,
                          size, lanState.netPriority, 0);
        lanState.netRunning = 1;
        OSResumeThread(&lanState.thread);
    }
}

s32 LANIsHost(void) {
    return lanState.netRole == 1;
}

s32 LANIsNetworkFinished(void) {
    s32 r;
    if (lanState.netRunning == 1) {
        r = OSIsThreadTerminated(&lanState.thread);
    } else {
        r = 1;
    }
    return r;
}

void LANJoinNetwork(void) {
    if (lanState.netRunning == 1) {
        OSJoinThread(&lanState.thread, 0);
        lanState.netRunning = 0;
    }
}

void LANCleanupAlarmHandler(OSAlarm* alarm, OSContext* context) {
    OSWakeupThread(&lanState.cleanupQueue);
}

void* LANCleanupThread(void* unused) {
    if (lanState.ssdpStarted == 1) {
        OSCreateAlarm(&lanState.cleanupAlarm);
        OSInitThreadQueue(&lanState.cleanupQueue);
        UPnPStop();
        for (;;) {
            if (UPnPIsStopped() == 1) {
                break;
            }
            OSSetAlarm(&lanState.cleanupAlarm, (OSTime)((OSTime)40500000), LANCleanupAlarmHandler);
            OSSleepThread(&lanState.cleanupQueue);
        }
        lanState.ssdpStarted = 0;
    }
    if (lanState.soStarted == 1) {
        SOCleanup();
        IPClearConfigError(0);
        lanState.soStarted = 0;
    }
    return 0;
}

void LANStartCleanup(void) {
    if (lanState.cleanupRunning != 1) {
        if (lanState.connectRunning == 1 || lanState.netRunning == 1) {
            LANRequestExit();
            OSJoinThread(&lanState.thread, 0);
        }
        OSCreateThread(&lanState.thread, LANCleanupThread, 0,
                          lanState.stack + lanState.stackSize,
                          lanState.stackSize, lanState.cleanupPriority, 0);
        lanState.cleanupRunning = 1;
        OSResumeThread(&lanState.thread);
    }
}

s32 LANIsCleanupStarted(void) {
    return lanState.cleanupRunning;
}

s32 LANIsCleanupFinished(void) {
    s32 r;
    if (lanState.cleanupRunning == 1) {
        r = OSIsThreadTerminated(&lanState.thread);
    } else {
        r = 1;
    }
    return r;
}

void LANExit(void) {
    if (lanState.cleanupRunning == 1) {
        OSJoinThread(&lanState.thread, 0);
        lanState.cleanupRunning = 0;
    }
    lanState = lanStateInit;
}

void LANMakePacket(LANPacket* p, s32 type, void* src) {
    switch (type) {
    case 1:
    case 2:
    case 4:
        p->type = type;
        p->payloadLen = 0;
        p->wireLen = 1;
        p->wireType = type;
        return;
    case 0:
        p->payloadLen = 0x14;
        break;
    case 3:
        p->payloadLen = 0x15C;
        break;
    }
    p->type = type;
    p->wireLen = p->payloadLen + 1;
    p->wireType = type;
    memmove(p->payload, src, p->payloadLen);
}

void LANGetPacketPayload(LANPacket* p, void* dst) {
    switch (p->type) {
    case 0:
    case 3:
        memmove(dst, p->payload, p->payloadLen);
        break;
    case 4:
    default:
        break;
    }
}

s8 LANSendTo(SOInAddr* to, LANPacket* p) {
    SOSockAddrIn addr;
    addr.len = 8;
    addr.family = 2;
    addr.port = 0x6786;
    addr.addr = to->addr;
    if (SOSendTo(lanState.sock, &p->wireType, p->wireLen, 0, &addr) < 0) {
        return -1;
    }
    return 0;
}

void LANReceive(SOInAddr* from, LANPacket* msg, OSTime timeout) {
    SOSockAddrIn sa;
    SOPollFD fds;
    s32 rc;
    s32 expected;
    s32 ok;

    while (1) {
        if (timeout > 0) {
            fds.fd = lanState.sock;
            fds.events = 1;
            if (SOPoll(&fds, 1, timeout) == 0) {
                from->addr = 0;
                msg->wireLen = 0;
                msg->payloadLen = 0;
                msg->type = 7;
                return;
            }
        }

        {
            sa.len = 8;
            rc = SORecvFrom(lanState.sock, &msg->wireType, 0x174, 4, &sa);
            {
                if (lanState.hostAddr == sa.addr) {
                    continue;
                }
                from->addr = sa.addr;
            }
            if (rc == 0) {
                msg->wireLen = 0;
                msg->payloadLen = 0;
                msg->type = 6;
                return;
            }
            if (rc == -6) {
                from->addr = 0;
                msg->wireLen = 0;
                msg->payloadLen = 0;
                msg->type = 5;
                return;
            }

            msg->wireLen = rc;
            msg->payloadLen = rc - 1;
            msg->type = msg->wireType;

            switch (msg->type) {
            case 1:
            case 2:
            case 4:
                expected = 0;
                break;
            case 0:
                expected = 0x14;
                break;
            case 3:
                expected = 0x15C;
                break;
            default:
                ok = 0;
                goto done;
            }
            if (expected == msg->payloadLen) {
                ok = 1;
            } else {
                ok = 0;
            }

        done:
            if (ok == 0) {
                msg->wireLen = 0;
                msg->payloadLen = 0;
                msg->type = 6;
            }
            return;
        }
    }
}

void LANUpdateError(void) {
    s32 enabled;
    s32 v;
    s32 err;

    enabled = (s32)OSDisableInterrupts();
    v = lanState.error;
    OSRestoreInterrupts(enabled);
    if (v != 0) {
        return;
    }

    enabled = (s32)OSDisableInterrupts();
    err = IPGetConfigError(0);
    OSRestoreInterrupts(enabled);

    switch (err) {
    case -100:
        if (lanState.phase == 1 && lanState.startupStep == 0) {
            break;
        }
        LANSetError(3);
        break;
    case -101:
        LANSetError(4);
        break;
    case -102:
        LANSetError(5);
        break;
    case -111:
        LANSetError(7);
        break;
    case -112:
        if (lanState.linkState == 2) {
            LANSetError(2);
        } else {
            IPClearConfigError(0);
        }
        break;
    default:
        break;
    }

    if (lanState.phase == 2) {
        u32 hostAddr;
        UPnPGetHostAddr(&hostAddr);
        if (lanState.hostAddr != hostAddr) {
            LANSetError(7);
        }
    }
}
s32 LANGetError(void) {
    s32 enabled;
    s32 v;
    LANUpdateError();
    enabled = (s32)OSDisableInterrupts();
    v = lanState.error;
    OSRestoreInterrupts(enabled);
    return v;
}

void LANSetError(s32 error) {
    s32 enabled = (s32)OSDisableInterrupts();
    if (lanState.error == 0) {
        lanState.error = error;
    }
    OSRestoreInterrupts(enabled);
}

void LANClearError(void) {
    s32 enabled = (s32)OSDisableInterrupts();
    lanState.error = 0;
    OSRestoreInterrupts(enabled);
}

void LANRequestExit(void) {
    s32 enabled = (s32)OSDisableInterrupts();
    lanState.exitRequest = 1;
    OSRestoreInterrupts(enabled);
}

void LANCheckExit(void) {
    s32 enabled = (s32)OSDisableInterrupts();
    s32 v = lanState.exitRequest;
    OSRestoreInterrupts(enabled);
    if (v == 1) {
        OSExitThread(0);
    }
}
