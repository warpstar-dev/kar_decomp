#ifndef _DOLPHIN_UPNP_H_
#define _DOLPHIN_UPNP_H_

/* Dolphin SDK UPnP library (dolphin/upnp: UPnP.c, UPnPHttp.c, UPnPSsdp.c). The names are those of mkdd's symbol map
 * (refs/mkdd config/MarioClub_us/symbols.txt); the forms are this binary's definitions (src/lib/net/UPnP.c,
 * UPnPHttp.c, UPnPSsdp.c). */

#include "types.h"
#include "dolphin/os.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/socket.h"

/* UPnP.c */
void UPnPGetHostAddr(u32* addr);
void UPnPGetNetmask(u32* out);

/* UPnPHttp.c */
s32 HTTPGetProtocol(char* msg, char* out);
s32 HTTPGetMethod(char* msg, char* out);
s32 HTTPGetRequestURI(char* msg, char* out, s32 max);
s32 HTTPGetHeader(char* msg, char* nm, char* out, s32 size);
s32 HTTPGetParameter(char* value, char* name, s8* out);
s32 HTTPGetStatus(char* msg);
s32 HTTPAddHeader(char* buf, char* name, char* value);
s32 HTTPCreateRequest(char* dst, char* method, char* uri, char* version);
s32 HTTPCreateResponse(char* dst, s32 code, char* reason, char* version);

/* UPnPSsdp.c: an M-SEARCH that SSDPSearch queues (mkdd's NetGameMgr::callbackSearch takes one as its third
 * argument). name is the search target (ST); the callback gets each matching response (the message and the
 * sender's address), and (0, 0, info) when the search expires or is cleared. */
typedef struct SSDPSearchInfo {
    /* 0x00 */ char* name;
    /* 0x04 */ void (*func)(char* msg, u32* addr, struct SSDPSearchInfo* info);
    /* 0x08 */ struct SSDPSearchInfo* next;
    /* 0x0C */ struct SSDPSearchInfo* prev;
    /* 0x10 */ s32 count;
    /* 0x14 */ s32 level;
    /* 0x18 */ OSTime start;
    /* 0x20 */ OSTime due;
} SSDPSearchInfo;

/* UPnPSsdp.c: a pending answer to an M-SEARCH, with the requester's address */
typedef struct SSDPReply {
    s32 retry;
    s32 state;
    OSTime start;
    OSTime deadline;
    SOSockAddrIn addr;
} SSDPReply;

/* one advertisement (0x228 bytes): NOTIFY sends name as NT and usn as USN, the answers send name as ST */
typedef struct SSDPEntry {
    char* name;
    char* usn;
    OSTime expire;
    s32 retry;
    s32 state;
    OSTime start;
    OSTime deadline;
    SSDPReply subs[16];
} SSDPEntry;

/* SSDPInit's argument: the server thread it creates, the callback that gets every NOTIFY (the message and the
 * sender's address) and the multicast time to live (0: 4) */
typedef struct SSDPConfig {
    OSThread* thread;
    void* stack; /* the stack top */
    u32 stackSize;
    u32 priority;
    void (*callback)(char* msg, u32* addr);
    u8 ttl;
} SSDPConfig;

void SSDPInit(SSDPConfig* conf);
void SSDPStart(SSDPEntry* ents, s32 count);
void SSDPStop(void);
s32 SSDPGetState(void);
void SSDPSearch(SSDPSearchInfo* info);
char* SSDPGetServerName(void);
s32 SSDPGetCacheControlMaxAge(char* msg);

/* UPnPSsdp.c: one remembered SSDP device, 3 slots at ssdpDevices (the alive / byebye handlers fill it, UPnPGetDeviceAddrs lists the live ips): ip 0 = free, expiry in OS ticks. */
typedef struct SSDPDevice {
    u8 uuid[0x10];
    u32 ip;
    u8 pad14[4];
    OSTime expiry;
} SSDPDevice;

/* UPnPUri.c; GoUpper is file-local in the SDK */
s32 UPnPReplaceEscaped(char* s);
s32 UPnPRemoveSemicolon(char* s);
char* GoUpper(char* path, int c);
s32 UPnPRemoveDots(char* src);

/* UPnPHttpd.c (UPnPHttpd.c): the HTTP server thread that serves the file table
 * UPnPHttpInit installs. Only UPnPHttpInit / UPnPHttpStart are global in the SDK; the rest are file-local there
 * and separate units here. */

/* a served file: UPnPHttpInit installs the table HttpFile / NumOfFile from its argument's file / fileNum;
 * GetRequestedFile matches name, SendResponse / HTTPLoop send data. */
typedef struct UPnPHttpFile {
    char* name;   /* the path ("/index.html") */
    u8* data;     /* the body */
    u32 size;
} UPnPHttpFile; /* placeholder, an element of the table HttpFile (.sbss 0x805DE6F4) points to */
/* UPnPHttpInit's argument (UPnPDevice.c sHTTPServiceConfig): the server thread it creates and starts
 * (OSCreateThread(thread, HTTPMain, NULL, stack, stackSize, priority, 0)) and the file table it installs. Placeholder
 * named after UPnPHttpInit's address. */
typedef struct UPnPHttpConfig {
    /* 0x00 */ OSThread* thread;
    /* 0x04 */ void* stack;      /* the stack top */
    /* 0x08 */ u32 stackSize;
    /* 0x0C */ u32 priority;
    /* 0x10 */ UPnPHttpFile* file; /* -> HttpFile */
    /* 0x14 */ u32 fileNum;      /* -> NumOfFile */
} UPnPHttpConfig;
void UPnPHttpInit(UPnPHttpConfig* conf);

s32 GetRequestedFile(char* path);
s32 CheckMethod(char* name, s32 flag);
s32 ReadHttpHeader(char* msg, s32 len, s32* method, char* buf);
s32 SendResponse(s32 fd, char* buf, s32 method, char* path, s32* file);
s32 HTTPLoop(s32 listen);
void* HTTPMain(void* unused);
void UPnPHttpStart(void);

/* UPnPHttpdResponse.c; GetStatusString is file-local in the SDK */
char* GetStatusString(s32 code);
BOOL SendResponseOK(s32 sock, s32 len, const char* name, const char* lang);
int SendResponseStatus(int sock, int code, char* flags);
extern u8 UPnPUdnNameSpace[0x10]; /* UPnPUuid.c: the name space uuid the UDN is made in */
void UPnPCreateUuidFromName(u8* out, u8* src, u8* buf, u32 len);
char* HTTPSkipSpaces(char* p, char** endp);
char *HTTPReadToken(char *s, char **start, s32 *len);
char* HTTPSkipHeaderField(char* p);
char *__HTTPGetVersion(char *s, char **start, s32 *arg2);
char* HTTPReadUntil(char* p, char* set, char** out, s32* len);
char* __HTTPGetParameter(u8* line, char* key);
s32 HTTPReadStatus(char* s);
void ClearSearchList(void);
OSTime ProcessSearchList(s32 sock, OSTime now);

#ifdef __cplusplus
extern "C" {
#endif
s32 LANIsAdapterPresent(void);
#ifdef __cplusplus
}
#endif

#endif
