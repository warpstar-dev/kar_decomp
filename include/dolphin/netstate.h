#ifndef _DOLPHIN_NETSTATE_H_
#define _DOLPHIN_NETSTATE_H_

/* The LAN link: its state block LANState, the datagram buffer and the functions. The state's one object is private to the LAN
 * file. Three threads share `thread` / `stack`, each with its own alarm, running flag, priority and queue: the connect thread
 * gathers the members, sorts them and hands the list from member 0 to the others; the net thread passes the data around the
 * ring of members; the cleanup thread stops SSDP and the socket library. */

#include "types.h"
#include "dolphin/os.h"
#include "dolphin/socket.h"
#include "dolphin/upnp.h"

typedef struct LANState {
    /* 0x0000 */ u32 hostAddr;          /* UPnPGetHostAddr (LANStartupStep); a datagram from it is skipped (LANReceive) */
    /* 0x0004 */ u32 netmask;           /* UPnPGetNetmask (LANStartupStep) */
    /* 0x0008 */ s32 sock;              /* SOSocket(2, 2, 0), bound to port 0x6786; SOSendTo / SORecvFrom / SOPoll */
    /* 0x000C */ s32 error;             /* the first nonzero code LANSetError stores; LANGetError returns it, LANClearError clears it */
    /* 0x0010 */ s32 linkState;         /* LANStartupStep: 0 not polled yet, 1 waiting for IPGetLinkState (error 1 after 3 s), 2 link up
                                         * (LANUpdateError reports config error -112 only then) */
    /* 0x0014 */ u8 pad14[4];
    /* 0x0018 */ OSTime linkWaitStart;  /* LANStartupStep: when linkState became 1 */
    /* 0x0020 */ s32 startupStep;       /* LANStartupStep: 0 after the first SOStartup, 1 after config error -100 restarted it with
                                         * flag 0x8000 (error 6 when that takes 80 s) */
    /* 0x0024 */ s32 phase;             /* LANStartupStep: 0 idle, 1 SOStartup called, 2 socket bound and SSDP started (LANIsReady) */
    /* 0x0028 */ OSTime startupTime;    /* LANStartupStep: when startupStep became 1 */
    /* 0x0030 */ s32 soStarted;         /* 1 after SOStartup (LANStartupStep); the cleanup thread LANCleanupThread calls SOCleanup then */
    /* 0x0034 */ s32 ssdpStarted;       /* 1 after SSDPStart (UPnPStart in LANStartupStep); the cleanup thread stops SSDP then */
    /* 0x0038 */ u8 waitSeconds;        /* LANStartConnect's second argument: how long LANConnectThread waits for the members */
    /* 0x0039 */ u8 secondsLeft;        /* LANConnectThread: back to waitSeconds whenever the member count changes, -1 every 10
                                         * 0.1 s alarms, error 9 at 0 (LANGetConnectSecondsLeft reads it) */
    /* 0x003A */ u8 pad3A[2];
    /* 0x003C */ SOInAddr members[4];   /* the link members' addresses, [0] = hostAddr at the start (LANStartConnect), the others from
                                         * the SSDP device list (UPnPGetDeviceAddrs), sorted by address in LANConnectThread */
    /* 0x004C */ u8 memberCount;        /* LANGetMemberCount */
    /* 0x004D */ u8 selfIndex;          /* this machine's index in members (members[i] == hostAddr; LANGetSelfIndex) */
    /* 0x004E */ u8 prevIndex;          /* the member before it in the ring (LANNetworkThread receives from it) */
    /* 0x004F */ u8 nextIndex;          /* the member after it (LANNetworkThread sends to it) */
    /* 0x0050 */ u8 expectedCount;      /* LANStartConnect's first argument: the member count LANConnectThread waits for */
    /* 0x0051 */ u8 pad51[7];
    /* 0x0058 */ OSAlarm connectAlarm;  /* LANConnectThread's alarm (handler LANConnectAlarmHandler wakes connectQueue) */
    /* 0x0080 */ s32 connectRunning;    /* 1: LANConnectThread's thread running (LANStartConnect .. LANJoinConnect) */
    /* 0x0084 */ s32 connectPriority;
    /* 0x0088 */ OSThreadQueue connectQueue;
    /* 0x0090 */ s32 netRole;           /* LANStartNetwork: 1 when selfIndex == 0 (it starts the ring, LANIsHost), else 2 */
    /* 0x0094 */ s32 (*netCallback)(void*, void*); /* LANStartNetwork's argument, called by LANNetworkThread with (received, reply) */
    /* 0x0098 */ OSAlarm netAlarm;      /* LANNetworkThread's alarm (handler LANNetworkAlarmHandler wakes netQueue) */
    /* 0x00C0 */ s32 netRunning;        /* 1: LANNetworkThread running (LANStartNetwork .. LANJoinNetwork) */
    /* 0x00C4 */ s32 netPriority;
    /* 0x00C8 */ OSThreadQueue netQueue;
    /* 0x00D0 */ OSAlarm cleanupAlarm;  /* LANCleanupThread's alarm (handler LANCleanupAlarmHandler wakes cleanupQueue) */
    /* 0x00F8 */ s32 cleanupRunning;    /* 1: LANCleanupThread's thread running (LANStartCleanup .. LANExit) */
    /* 0x00FC */ s32 cleanupPriority;
    /* 0x0100 */ OSThreadQueue cleanupQueue;
    /* 0x0108 */ s32 exitRequest;       /* 1: the running thread should exit (LANRequestExit sets, LANCheckExit tests) */
    /* 0x010C */ u8 pad10C[4];
    /* 0x0110 */ OSThread thread;       /* OSCreateThread / OSResumeThread / OSJoinThread */
    /* 0x0428 */ u8 stack[0x8000];      /* its stack (OSCreateThread gets stack + stackSize) */
    /* 0x8428 */ u32 stackSize;
    /* 0x842C */ char* rootDesc;        /* LANInitWithConfig's third argument: the device description served as /rootDesc.xml
                                         * (UPnPInit) */
    /* 0x8430 */ SOConfig config;       /* SOStartup's (alloc / free from LANInitWithConfig; flag 0x8000 on the restart) */
} LANState;


/* the LAN datagram buffer (0x180; the connect and net threads keep it on the stack). LANMakePacket fills it,
 * LANSendTo sends wireLen bytes from wireType to port 0x6786, LANReceive receives into wireType.. (at most 0x174
 * bytes) and checks payloadLen against the type, LANGetPacketPayload copies the payload out. Types: 0 the member
 * list (0x14 bytes, LANConnectThread), 1 / 2 / 4 no payload (connect acknowledgements, the net thread's end), 3 the
 * ring data (0x15C bytes, LANNetworkThread); LANReceive also reports 5 (SORecvFrom -6: the net thread drains the
 * socket until it), 6 (an empty datagram, a length that does not fit the type, an unknown type) and 7 (SOPoll timed
 * out). */
typedef struct LANPacket {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 wireLen;    /* payloadLen + 1: the bytes sent from wireType */
    /* 0x08 */ s32 payloadLen;
    /* 0x0C */ u8 wireType;    /* type, as the first byte on the wire */
    /* 0x0D */ u8 payload[0x180 - 0xD];
} LANPacket;

/* the LAN link API (src/lib/LAN_Init .. LANRequestExit) */
void LAN_Init(void);
void LANInitWithConfig(SOAllocFunc allocFunc, SOFreeFunc freeFunc, char* rootDesc);
void LANStartupStep(void);
s32 LANIsReady(void);
void LANConnectAlarmHandler(OSAlarm* alarm, OSContext* context);
void* LANConnectThread(void* unused);
void LANStartConnect(u8 expectedCount, u8 waitSeconds);
s32 LANGetConnectSecondsLeft(void);
u8 LANGetMemberCount(void);
u8 LANGetSelfIndex(void);
s32 LANIsConnectFinished(void);
void LANJoinConnect(void);
void LANNetworkAlarmHandler(OSAlarm* alarm, OSContext* context);
void* LANNetworkThread(void* arg);
void LANStartNetwork(s32 (*cb)(void*, void*));
s32 LANIsHost(void);
s32 LANIsNetworkFinished(void);
void LANJoinNetwork(void);
void LANCleanupAlarmHandler(OSAlarm* alarm, OSContext* context);
void* LANCleanupThread(void* unused);
void LANStartCleanup(void);
s32 LANIsCleanupStarted(void);
s32 LANIsCleanupFinished(void);
void LANExit(void);
void LANMakePacket(LANPacket* p, s32 type, void* src);
void LANGetPacketPayload(LANPacket* p, void* dst);
s8 LANSendTo(SOInAddr* to, LANPacket* p);
void LANReceive(SOInAddr* from, LANPacket* msg, OSTime timeout);
void LANUpdateError(void);
s32 LANGetError(void);
void LANSetError(s32 error);
void LANClearError(void);
void LANRequestExit(void);
void LANCheckExit(void);

/* the UPnP glue (net/UPnPDevice.c): SSDP discovery of the other machines for LANConnectThread */
void UPnPOnNotify(char* req, u32* ip);
void UPnPOnSearchResponse(char* msg, u32* addr, SSDPSearchInfo* info);
void UPnPInit(char* desc);
void UPnPClearDevices(void);
void UPnPStart(void);
void UPnPSearch(void);
u8 UPnPGetDeviceAddrs(SOInAddr* out);
void UPnPStop(void);
s32 UPnPIsStopped(void);

#endif
