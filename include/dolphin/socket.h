#ifndef _DOLPHIN_SOCKET_H_
#define _DOLPHIN_SOCKET_H_

/* Dolphin SDK socket library (SO*) types. */

#include "types.h"
#include "dolphin/os.h"

typedef struct SOSockAddrIn {
    u8 len;
    u8 family;
    u16 port;
    u32 addr;
} SOSockAddrIn;

/* IP_ADD_MEMBERSHIP / IP_DROP_MEMBERSHIP option value (SDK IPSocket.h, src/lib/net/include/dolphin/ip) */
typedef struct SOInAddr {
    u32 addr;
} SOInAddr;

/* SO_LINGER option value */
typedef struct SOLinger {
    int onoff;
    int linger;
} SOLinger;

typedef struct SOIpMreq {
    SOInAddr multiaddr;
    SOInAddr interface;
} SOIpMreq;

typedef struct SOSockAddr {
    u8 len;
    u8 family;
    u8 data[6];
} SOSockAddr;

typedef struct SOPollFD {
    s32 fd;
    s16 events;
    s16 revents;
} SOPollFD;

typedef void* (*SOAllocFunc)(u32 name, s32 size);
typedef void (*SOFreeFunc)(u32 name, void* ptr, s32 size);

/* SOStartup's configuration (SDK IPSocket.h; the field names are the SDK's, refs/dolsocketlibrary). This binary's SDK
 * has no udpSendBuff / udpRecvBuff yet: its SOStartup (src/lib/net/IPSocket.c) never reads them, and the LAN state
 * LANState (dolphin/netstate.h) ends 0x58 bytes after its config. */
typedef struct SOConfig {
    /* 0x00 */ u16 vendor;
    /* 0x02 */ u16 version;
    /* 0x04 */ SOAllocFunc alloc;
    /* 0x08 */ SOFreeFunc free;
    /* 0x0C */ u32 flag;
    /* 0x10 */ SOInAddr addr;
    /* 0x14 */ SOInAddr netmask;
    /* 0x18 */ SOInAddr router;
    /* 0x1C */ SOInAddr dns1;
    /* 0x20 */ SOInAddr dns2;
    /* 0x24 */ s32 timeWaitBuffer;
    /* 0x28 */ s32 reassemblyBuffer;
    /* 0x2C */ s32 mtu;
    /* 0x30 */ s32 rwin;
    /* 0x38 */ OSTime r2;
    /* 0x40 */ const char* peerid;
    /* 0x44 */ const char* passwd;
    /* 0x48 */ const char* serviceName;
    /* 0x4C */ const char* hostName;
    /* 0x50 */ s32 rdhcp;
} SOConfig;

/* The socket library's entry points (src/lib/net/IPSocket.c). */
void SOInit(void);
int SOStartup(const SOConfig* config);
int SOCleanup(void);
int SOSocket(int af, int type, int protocol);
int SOClose(int s);
int SOListen(int s, int backlog);
int SOAccept(int s, void* sockAddr);
int SOBind(int s, void* sockAddr);
int SOShutdown(int s, int how);
int SORead(int s, void* buf, int len);
int SORecvFrom(int s, void* buf, int len, int flags, void* sockFrom);
int SOWrite(int s, void* buf, int len);
int SOSendTo(int s, void* buf, int len, int flags, void* sockTo);
int SOSetSockOpt(int s, int level, int optname, void* optval, int optlen);
int SOFcntl(int s, int cmd, ...);
int SOPoll(SOPollFD* fds, u32 nfds, s64 timeout);
char* SOInetNtoP(int af, void* src, char* dst, u32 len);

/* The IP stack's interface state (src/lib/net/IPRoute.c); the game passes NULL for the default interface. */
struct IPInterface;
void IPGetLinkState(struct IPInterface* interface, BOOL* up);
s32 IPGetConfigError(struct IPInterface* interface);
s32 IPClearConfigError(struct IPInterface* interface);
void IPGetNetmask(struct IPInterface* interface, u8* netmask);
void IPGetAddr(struct IPInterface* interface, u8* addr);
void IPGetAlias(struct IPInterface* interface, u8* alias);
void IPGetMacAddr(struct IPInterface* interface, u8* macAddr);

#endif
