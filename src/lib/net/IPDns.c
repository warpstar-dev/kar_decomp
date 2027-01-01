
#include <dolphin/ip.h>
#include <dolphin/private/ip.h>

/* KAR (2003 SDK) DNS resolver: only DNSOpen/DNSClose survive dead stripping. */

s32 DNSOpen(DNSInfo* info, const u8* addr) {
    BOOL enabled;
    s32 result;

    enabled = OSDisableInterrupts();
    result = UDPOpen(&info->udp, NULL, 0);
    if (0 <= result) {
        memset((u8*)info + sizeof(UDPInfo), 0, sizeof(DNSInfo) - sizeof(UDPInfo));
        info->id = (u16)(OSGetTime() / (OS_TIMER_CLOCK / 250000));
        OSCreateAlarm(&info->alarm);
        info->socket.len = IP_SOCKLEN;
        info->socket.family = IP_INET;
        memmove(info->socket.addr, addr, IP_ALEN);
        info->socket.port = 53;
        OSInitThreadQueue(&info->queueThread);
        result = UDPConnect(&info->udp, &info->socket);
        if (result < 0) {
            UDPClose(&info->udp);
        } else if (IPIsBroadcastAddr(IPGetRoute(addr, NULL), addr)) {
            info->flag |= 1;
        } else if ((addr[0] & 0xF0) == 0xE0) {
            info->flag |= 2;
        }
    }
    OSRestoreInterrupts(enabled);
    return result;
}

s32 DNSClose(DNSInfo* info) {
    s32 result;
    BOOL enabled;

    enabled = OSDisableInterrupts();
    if (info->busy > 0) {
        result = -1;
    } else {
        result = UDPClose(&info->udp);
    }
    if (0 <= result) {
        OSCancelAlarm(&info->alarm);
        OSWakeupThread(&info->queueThread);
    }
    OSRestoreInterrupts(enabled);
    return result;
}
