#ifndef __DOLPHIN_OS_IP_DNS_H__
#define __DOLPHIN_OS_IP_DNS_H__

#include <dolphin/ip/IP.h>
#include <dolphin/ip/IPUdp.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DNSCommand DNSCommand;
typedef struct DNSInfo DNSInfo;

typedef struct DNSHeader {
    // total size: 0xC
    u16 id; // offset 0x0, size 0x2
    u16 flags; // offset 0x2, size 0x2
    u16 qdcount; // offset 0x4, size 0x2
    u16 ancount; // offset 0x6, size 0x2
    u16 nscount; // offset 0x8, size 0x2
    u16 arcount; // offset 0xA, size 0x2
} DNSHeader;

typedef s32 (*DNSPreCallback)(DNSInfo*, DNSCommand*);
typedef void (*DNSPostCallback)(DNSCommand*, s32);
typedef void (*DNSCallback)(DNSInfo*, s32);

struct DNSCommand {
    // total size: 0x3C
    DNSInfo* info; // offset 0x0, size 0x4
    IFLink link; // offset 0x4, size 0x8
    int func; // offset 0xC, size 0x4
    DNSPreCallback precallback; // offset 0x10, size 0x4
    DNSPostCallback callback; // offset 0x14, size 0x4
    s32* result; // offset 0x18, size 0x4
    union {
        struct {
            // total size: 0x10
            const char* name; // offset 0x0, size 0x4
            u8* addr; // offset 0x4, size 0x4
            s32 addrLen; // offset 0x8, size 0x4
            DNSCallback callback; // offset 0xC, size 0x4
        } ga; // offset 0x0, size 0x10
        struct {
            // total size: 0xC
            const u8* addr; // offset 0x0, size 0x4
            char* name; // offset 0x4, size 0x4
            DNSCallback callback; // offset 0x8, size 0x4
        } gn; // offset 0x0, size 0xC
        struct {
            // total size: 0x14
            const u8* query; // offset 0x0, size 0x4
            s32 queryLen; // offset 0x4, size 0x4
            u8* response; // offset 0x8, size 0x4
            s32 responseLen; // offset 0xC, size 0x4
            DNSCallback callback; // offset 0x10, size 0x4
        } lu; // offset 0x0, size 0x14
        struct {
            // total size: 0x20
            const char* nodeName; // offset 0x0, size 0x4
            const char* servName; // offset 0x4, size 0x4
            u16 type; // offset 0x8, size 0x2
            int sockType; // offset 0xC, size 0x4
            u16 port; // offset 0x10, size 0x2
            u8* addrList; // offset 0x14, size 0x4
            char* cname; // offset 0x18, size 0x4
            DNSCallback callback; // offset 0x1C, size 0x4
        } ai; // offset 0x0, size 0x20
        struct {
            // total size: 0xC
            void* sa; // offset 0x0, size 0x4
            char* node; // offset 0x4, size 0x4
            unsigned int nodeLen; // offset 0x8, size 0x4
        } ni; // offset 0x0, size 0xC
    } data; // offset 0x1C, size 0x20
};

struct DNSInfo {
    // total size: 0x560 (KAR, 2003 SDK: the members read by DNSOpen / DNSClose; the 2004 order differs)
    UDPInfo udp; // offset 0x0, size 0xF0
    IPSocket socket; // offset 0xF0, size 0x8
    u8 _0F8[0x108 - 0x0F8];
    OSAlarm alarm; // offset 0x108, size 0x28
    u32 flag; // offset 0x130, size 0x4
    u8 _134[0x540 - 0x134];
    u16 id; // offset 0x540, size 0x2
    u8 _542[0x550 - 0x542];
    s32 busy; // offset 0x550, size 0x4
    OSThreadQueue queueThread; // offset 0x554, size 0x8
    u8 _55C[0x560 - 0x55C];
};

s32 DNSClose(DNSInfo * info /* r31 */);
s32 DNSOpen(DNSInfo * info /* r1+0x8 */, const unsigned char * addr /* r1+0xC */);
s32 DNSOpen2(DNSInfo * info /* r31 */, const unsigned char * dns1 /* r27 */, const unsigned char * dns2 /* r28 */);
void DNSDumpPacket(DNSHeader* dns);
void DNSGo(DNSInfo* info, DNSCommand* cmd);
s32 DNSGetAddrAsync(DNSInfo* info, const char* name, u8* addr, s32 addrLen, DNSCallback callback, s32* result);
s32 DNSGetAddr(DNSInfo* info, const char* name, u8* addr, s32 addrLen);
s32 DNSGetNameAsync(DNSInfo* info, const u8* addr, char* name, DNSCallback callback, s32* result);
s32 DNSGetName(DNSInfo* info, const u8* addr, char* name);
s32 DNSLookupAsync(DNSInfo* info, const u8* query, s32 queryLen, u8* response, s32 responseLen, DNSCallback callback, s32* result);
s32 DNSLookup(DNSInfo* info, const u8* query, s32 queryLen, u8* response, s32 responseLen);

#ifdef __cplusplus
}
#endif

#endif

