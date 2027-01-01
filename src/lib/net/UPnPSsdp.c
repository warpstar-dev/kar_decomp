/* UPnPSsdp.c: dolphin/upnp/UPnPSsdp.c (same 16 functions in the same order) */
#include "types.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/dvd.h"
#include "dolphin/os.h"
#include "msl/runtime.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/socket.h"
#include "dolphin/upnp.h"
#include "msl/ctype.h"

/* UPnP discovery: NOTIFY / M-SEARCH senders, the receive / dispatch loop, the discovery thread and the search list. Function
 * and data names are those of mkdd's symbol map. */

/* the queued searches (SearchList) */
typedef struct SSDPHandlerList {
    SSDPSearchInfo* head;
    SSDPSearchInfo* tail;
} SSDPHandlerList;

static const u32 var_ssdpResendTimes[4] = {2250, 4750, 7250, 0};
static OSThreadQueue Event;
static SSDPEntry* InfoTable;
static s32 NumInfo;
static volatile s32 State;
static SSDPHandlerList SearchList;
static volatile u8 Ttl;
static void (*Callback)(char* msg, u32* addr);
static volatile u32 HostAddr;

/* .bss 0x805C2AF8 */
static char ServerString[64];
static char LocationString[64];
static char OutputBuffer[516];
static char InputBuffer[1032];
static s32 Stat[7];

static s32 SendNotify(s32 sock, SSDPEntry* info)
{
    s32 len;

    {
        SOSockAddrIn addr;

        memset(&addr, 0, 8);
        addr.family = 2;
        addr.len = 8;
        addr.addr = 0xEFFFFFFA;
        addr.port = 1900;
        if (State != 2 && State != 3) {
            return -1;
        }
        HTTPCreateRequest(OutputBuffer, "NOTIFY", "*", "HTTP/1.1");
        HTTPAddHeader(OutputBuffer, "HOST", "239.255.255.250:1900");
        if (State == 2) {
            HTTPAddHeader(OutputBuffer, "CACHE-CONTROL", "max-age=1800");
            HTTPAddHeader(OutputBuffer, "LOCATION", LocationString);
            HTTPAddHeader(OutputBuffer, "NT", info->name);
            HTTPAddHeader(OutputBuffer, "NTS", "ssdp:alive");
            HTTPAddHeader(OutputBuffer, "SERVER", ServerString);
        } else {
            HTTPAddHeader(OutputBuffer, "NT", info->name);
            HTTPAddHeader(OutputBuffer, "NTS", "ssdp:byebye");
        }
        len = HTTPAddHeader(OutputBuffer, "USN", info->usn);
        if (len <= 0) {
            return -1;
        }
        {
            u32 id;
            UPnPGetHostAddr(&id);
            if (id != HostAddr) {
                return -1;
            }
            Stat[4]++;
            return SOSendTo(sock, OutputBuffer, len, 0, &addr);
        }
    }
}

static inline s32 __ir3(s32 v) { return v; }

static s32 SendOk(s32 sock, SSDPEntry* info, SSDPReply* sub) {
    u32 t;
    s32 len;

    if (State != 2) {
        return -1;
    }
    {
        s32 lvl = __ir3(OSDisableInterrupts());
        sub->state = 0;
        OSRestoreInterrupts(lvl);
    }
    sub->retry = 0;
    HTTPCreateResponse(OutputBuffer, 0xC8, "OK", "HTTP/1.1");
    HTTPAddHeader(OutputBuffer, "CACHE-CONTROL", "max-age=1800");
    HTTPAddHeader(OutputBuffer, "EXT", "");
    HTTPAddHeader(OutputBuffer, "LOCATION", LocationString);
    HTTPAddHeader(OutputBuffer, "SERVER", ServerString);
    HTTPAddHeader(OutputBuffer, "ST", info->name);
    len = HTTPAddHeader(OutputBuffer, "USN", info->usn);
    UPnPGetHostAddr(&t);
    if (t != HostAddr) {
        return -1;
    }
    Stat[5]++;
    return SOSendTo(sock, OutputBuffer, len, 0, &sub->addr);
}

u32 __OSBusClock : 0x800000F8;

static inline OSTime ssdpSubBackoff(s32 level, s32 count) {
    u32 tick;
    OSTime ret;
    tick = OSGetTick();
    tick = (tick << (tick & 31)) | (tick >> (32 - (tick & 31)));
    tick %= (__OSBusClock / 4 / 1000) * 2200;
    ret = (u32)(count * ((__OSBusClock >> 2) / 1000 * var_ssdpResendTimes[3 - level] - tick)) / 10;
    return ret;
}
static inline void ssdpSubSetTimer(SSDPReply* t, s32 count, s32 level) {
    BOOL enabled = OSDisableInterrupts();
    t->retry = count;
    t->state = level;
    t->start = OSGetTime();
    t->deadline = t->start + ssdpSubBackoff(t->state, t->retry);
    OSRestoreInterrupts(enabled);
}
static s32 DoRequest(char* req, SOSockAddrIn* from, char* method)
{
    char* p;
    s32 all;
    s32 off;
    s32 i;
    char* a;
    s32 j;
    char* b;
    s32 wait;
    s32 match;
    SSDPEntry* ent;
    SSDPReply* sub;
    char host[4];
    char nt[24];
    char man[24];
    char mx[12];
    char st_[128];
    u8 pad[8];

    HTTPGetRequestURI(req, host, 2);
    if (strcmp(host, "*") != 0) {
        return -1;
    }
    HTTPGetHeader(req, "HOST", nt, 0x18);
    if (strcmp(nt, "239.255.255.250:1900") != 0) {
        return -1;
    }
    if (strcmpi(method, "M-SEARCH") == 0) {
        if (HTTPGetHeader(req, "MAN", man, 0x18) <= 0 || strcmpi(man, "\"ssdp:discover\"") != 0) {
            return -1;
        }
        if (HTTPGetHeader(req, "MX", mx, 0xC) <= 0) {
            return -1;
        }
        p = mx;
        wait = 0;
        while (isdigit(*p)) {
            wait *= 10;
            wait = *p + wait;
            wait -= 0x30;
            p++;
        }
        if (*p != 0 || wait == 0) {
            return -1;
        }
        if (wait > 10) {
            wait = 10;
        }
        if (HTTPGetHeader(req, "ST", st_, 0x80) <= 0) {
            return -1;
        }
        Stat[2]++;
        all = (strcmpi(st_, "ssdp:all") == 0) ? 1 : 0;
        for (i = 0, off = 0; i < NumInfo; off += 0x228, i++) {
            ent = (SSDPEntry*)((u8*)InfoTable + off);
            if (!all) {
                b = ent->name;
                a = st_;
                while (*a) {
                    if (*a != *b) {
                        match = 0;
                        goto done;
                    }
                    a++;
                    b++;
                }
                match = 1;
            done:
                if (!match) {
                    continue;
                }
            }
            {
                for (j = 0; j < 16; j++) {
                    sub = &ent->subs[j];
                    if (sub->retry == 0) {
                        memmove(&sub->addr, from, from->len);
                        ssdpSubSetTimer(sub, wait, 3);
                        break;
                    }
                }
                if (j >= 16) {
                    Stat[3]++;
                }
            }
        }
    } else {
        if (strcmpi(method, "NOTIFY") == 0) {
            Stat[0]++;
            if (Callback != NULL) {
                Callback(req, &from->addr);
            }
            return 0;
        }
        return -1;
    }
    return 0;
}

static inline int ssdpMatch(char* a, char* b) {
    while (*a != 0) {
        if (*a != *b) {
            return 0;
        }
        a++;
        b++;
    }
    return 1;
}

static s32 DoResponse(char* msg, SOSockAddrIn* from) {
    char buf[128];
    char c[4];
    SSDPSearchInfo* h;
    SSDPSearchInfo* next;
    s32 r;

    r = HTTPGetStatus(InputBuffer);
    if (r < 0 || r != 200) {
        return -1;
    }
    if (HTTPGetHeader(msg, "ST", buf, 0x80) <= 0) {
        return -1;
    }
    Stat[1]++;
    h = SearchList.head;
    next = (h == NULL) ? NULL : h->next;
    while (h != NULL) {
        int w;
        if (strcmpi(h->name, "ssdp:all") == 0) {
            w = 1;
        } else {
            w = 0;
        }
        if (w || ssdpMatch(h->name, buf)) {
            h->func(msg, &from->addr, h);
        }
        h = next;
        next = (next == NULL) ? NULL : next->next;
    }
    return 0;
}

static inline void ssdpEntSetTimer0(SSDPEntry* t, s32 count, s32 level) {
    BOOL enabled = OSDisableInterrupts();
    t->retry = count;
    t->state = level;
    t->start = OSGetTime();
    t->deadline = t->start + ssdpSubBackoff(t->state, t->retry);
    OSRestoreInterrupts(enabled);
}
#define OS_BUS_CLOCK __OSBusClock
#define OS_TIMER_CLOCK (OS_BUS_CLOCK / 4)
#define OSSecondsToTicks(sec) ((sec) * OS_TIMER_CLOCK)
static s32 SSDPLoop(s32 sock)
{
    s32 i;
    s32 j;
    SSDPEntry* ent;
    SSDPReply* sub;
    s32 r;
    BOOL en;
    BOOL found;
    OSTime now;
    OSTime next;
    OSTime d;
    OSTime timeout;
    SOSockAddrIn from;
    char ver[16];
    char method[16];
    SOPollFD pfd;
    u8 pad[32];

    for (i = 0; i < NumInfo; i++) {
        ent = &InfoTable[i];
        ssdpEntSetTimer0(ent, 10, 3);
    }
    pfd.fd = sock;
    pfd.events = 1;
    next = OSGetTime();
    while (State == 2 || State == 3) {
        timeout = next - OSGetTime();
        if (timeout > 0) {
            if (timeout > 200 * (__OSBusClock / 4 / 1000)) {
                timeout = timeout % (100 * (__OSBusClock / 4 / 1000)) + 100 * (__OSBusClock / 4 / 1000);
            }
            r = SOPoll(&pfd, 1, timeout);
        } else {
            r = 0;
        }
        if (r < 0) {
            return r;
        }
        if (r == 0) {
            now = OSGetTime();
            next = now + OSSecondsToTicks((OSTime)1800);
            for (i = 0; i < NumInfo; i++) {
                ent = &InfoTable[i];
                if (now >= ent->expire) {
                    ent->expire = now + OSSecondsToTicks((OSTime)1800) / 2;
                    ssdpEntSetTimer0(ent, 10, 3);
                }
                en = OSDisableInterrupts();
                if (ent->retry > 0 && ent->state > 0) {
                    if (now >= (d = ent->deadline)) {
                        if (--ent->state > 0) {
                            ent->deadline = ent->start + ssdpSubBackoff(ent->state, ent->retry);
                        }
                    }
                } else {
                    d = now + OSSecondsToTicks((OSTime)1800);
                }
                OSRestoreInterrupts(en);
                if (now >= d) {
                    SendNotify(sock, ent);
                }
                if (d > next) {
                    d = next;
                }
                next = d;
                if (State == 2) {
                    for (j = 0; j < 16; j++) {
                        sub = &ent->subs[j];
                        if (sub->retry != 0) {
                            en = OSDisableInterrupts();
                            if (sub->retry > 0 && sub->state > 0) {
                                if (now >= (d = sub->deadline)) {
                                    if (--sub->state > 0) {
                                        sub->deadline = sub->start + ssdpSubBackoff(sub->state, sub->retry);
                                    }
                                }
                            } else {
                                d = now + OSSecondsToTicks((OSTime)1800);
                            }
                            OSRestoreInterrupts(en);
                            if (now >= d) {
                                SendOk(sock, ent, sub);
                            }
                            if (d > next) {
                                d = next;
                            }
                            next = d;
                        }
                    }
                }
            }
            if (State == 2) {
                d = ProcessSearchList(sock, now);
                if (d > next) {
                    d = next;
                }
                next = d;
            }
        } else {
            memset(&from, 0, 8);
            from.len = 8;
            r = SORecvFrom(sock, InputBuffer, 0x201, 4, &from);
            if (r == -39) {
                return r;
            }
            if (State != 2 || r <= 0 || r > 0x200) {
                continue;
            }
            InputBuffer[r] = 0;
            if (strstr(InputBuffer, "\r\n\r\n") == NULL) {
                continue;
            }
            if (HTTPGetProtocol(InputBuffer, ver) <= 0) {
                continue;
            }
            if (strcmp(ver, "HTTP/1.1") != 0) {
                continue;
            }
            if (HTTPGetMethod(InputBuffer, method) > 0) {
                DoRequest(InputBuffer, &from, method);
            } else {
                DoResponse(InputBuffer, &from);
            }
        }
        if (State == 3) {
            found = 0;
            ent = InfoTable;
            for (i = 0; i < NumInfo; i++, ent++) {
                if (ent->state > 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                break;
            }
        }
    }
    ClearSearchList();
    return 0;
}

static void* SSDPMain(void* unused)
{
    s32 one;
    SOIpMreq tv;
    u8 optval;
    SOSockAddrIn sa;
    char ipstr[16];
    s32 sock;

    for (;;) {
        UPnPGetHostAddr((u32*)&HostAddr);
        if (HostAddr == 0 || State != 2) {
            OSSleepThread(&Event);
            continue;
        }
        (s32)sprintf(LocationString, "http://%s:%d/rootDesc.xml", SOInetNtoP(2, (void*)&HostAddr, ipstr, 0x10), 0x76c);
        sock = SOSocket(2, 2, 0);
        if (sock < 0) {
            continue;
        }
        one = 1;
        if (SOSetSockOpt(sock, 0xFFFF, 4, &one, 4) < 0) {
            goto close;
        }
        tv.multiaddr.addr = 0xEFFFFFFA;
        tv.interface.addr = 0;
        if (SOSetSockOpt(sock, 0, 0xb, &tv, 8) < 0) {
            goto close;
        }
        optval = 0;
        if (SOSetSockOpt(sock, 0, 9, &optval, 1) < 0) {
            goto close;
        }
        if (SOSetSockOpt(sock, 0, 0xa, (void*)&Ttl, 1) < 0) {
            goto close;
        }
        memset(&sa, 0, 8);
        sa.family = 2;
        sa.len = 8;
        sa.addr = 0;
        sa.port = 0x76c;
        if (SOBind(sock, &sa) < 0) {
            goto close;
        }
        if (SSDPLoop(sock) < 0) {
            goto close;
        }
        tv.multiaddr.addr = 0xEFFFFFFA;
        tv.interface.addr = 0;
        if (SOSetSockOpt(sock, 0, 0xc, &tv, 8) < 0) {
            goto close;
        }
    close:
        SOClose(sock);
        State = 1;
    }
}

void SSDPInit(SSDPConfig* conf) {
    u8 v;
    char* id;

    if (State == 0) {
        State = 1;
        Callback = conf->callback;
        v = conf->ttl;
        if (v == 0) {
            v = 4;
        }
        Ttl = v;
        SearchList.tail = 0;
        SearchList.head = 0;
        id = (char*)DVDGetCurrentDiskID();
        (char*)sprintf(ServerString, "Nintendo-GameCube/1.0 UPnP/1.0 %2.2s-%4.4s/1.0", id + 4, id);
        OSInitThreadQueue(&Event);
        OSCreateThread(conf->thread, SSDPMain, 0, conf->stack, conf->stackSize, conf->priority, 0);
        OSResumeThread(conf->thread);
    }
}

/* reset the advertisement table: every slot expires after half of max-age=1800 s.
   __OSBusClock as the SDK's fixed-address object (not *(u32*)0x800000F8) lets the
   clock load be hoisted out of the loop; the two inlines and the unused e2 give the
   target 0x48 frame (1.2.5n reserves a slot per local). */
static inline OSTime ssdpNow(void) {
    return OSGetTime();
}
static inline void ssdpClearLocked(s32* p) {
    s32 en = OSDisableInterrupts();
    *p = 0;
    OSRestoreInterrupts(en);
}
void SSDPStart(SSDPEntry* ents, s32 count)
{
    s32 i;
    s32 en;
    s32 j;
    OSTime now;
    s32 e2;

    en = OSDisableInterrupts();
    if (State == 1) {
        InfoTable = ents;
        NumInfo = count;
        SearchList.tail = NULL;
        SearchList.head = NULL;
        now = ssdpNow();
        for (i = 0; i < NumInfo; i++) {
            SSDPEntry* e = &InfoTable[i];
            e->expire = now + OSSecondsToTicks((OSTime)1800) / 2;
            ssdpClearLocked(&e->state);
            for (j = 0; j < 16; j++) {
                SSDPReply* sub = &e->subs[j];
                ssdpClearLocked(&sub->state);
                sub->retry = 0;
            }
        }
        State = 2;
        OSWakeupThread(&Event);
    }
    OSRestoreInterrupts(en);
}

static inline u32 ssdpTick(void) {
    return OSGetTick();
}
static inline OSTime ssdpBackoff(s32 level, s32 count) {
    u32 tick;
    OSTime ret;
    tick = ssdpTick();
    tick = (tick << (tick & 31)) | (tick >> (32 - (tick & 31)));
    tick %= (__OSBusClock / 4 / 1000) * 2200;
    ret = (u32)(count * ((__OSBusClock >> 2) / 1000 * var_ssdpResendTimes[3 - level] - tick)) / 10;
    return ret;
}
static inline void ssdpEntSetTimer(SSDPEntry* t, s32 count, s32 level) {
    BOOL enabled = OSDisableInterrupts();
    t->retry = count;
    t->state = level;
    t->start = OSGetTime();
    t->deadline = t->start + ssdpBackoff(t->state, t->retry);
    OSRestoreInterrupts(enabled);
}
static inline s32 __ir1(s32 v) { return v; }
static inline SSDPEntry* __aw1(SSDPEntry* v) { return v; }
static inline s32 __ir2(s32 v) { return v; }
void SSDPStop(void)
{
    s32 j;
    SSDPReply* sub;
    u32 id;
    SSDPEntry* ent;
    s32 enabled;
    s32 i;

    if (State != 2) {
        return;
    }
    enabled = __ir1(OSDisableInterrupts());
    State = 3;
    UPnPGetHostAddr(&id);
    for (i = 0; i < NumInfo; i++) {
        ent = &InfoTable[i];
        for (j = 0; __ir2(j) < 16; j++) {
            sub = &ent->subs[j];
            ssdpClearLocked(&sub->state);
            sub->retry = 0;
        }
        ssdpClearLocked(&ent->state);
        if (id == HostAddr) {
            ssdpEntSetTimer(__aw1(ent), 10, 3);
        }
    }
    OSRestoreInterrupts(enabled);
}

s32 SSDPGetState(void) {
    return State;
}

static inline void SetTimer(SSDPSearchInfo* t, s32 count, s32 level)
{
    BOOL enabled = OSDisableInterrupts();
    OSTime delay;

    t->count = count;
    t->level = level;
    t->start = OSGetTime();
    delay = ssdpBackoff(t->level, t->count);
    t->due = t->start + delay;
    OSRestoreInterrupts(enabled);
}
void SSDPSearch(SSDPSearchInfo* info) {
    BOOL enabled = OSDisableInterrupts();
    if (State == 2) {
        SSDPSearchInfo* prev;
        SetTimer(info, 10, 3);
        prev = SearchList.tail;
        if (prev == NULL) {
            SearchList.head = info;
        } else {
            prev->next = info;
        }
        info->prev = prev;
        info->next = NULL;
        SearchList.tail = info;
    }
    OSRestoreInterrupts(enabled);
}

static s32 SendSearch(s32 sock, SSDPSearchInfo* info)
{
    s32 len;

    {
        SOSockAddrIn socket;

        memset(&socket, 0, 8);
        socket.family = 2;
        socket.len = 8;
        socket.addr = 0xEFFFFFFA;
        socket.port = 0x76c;

        if (State != 2 && State != 3) {
            return -1;
        }

        len = HTTPCreateRequest(OutputBuffer, "M-SEARCH", "*", "HTTP/1.1");
        HTTPAddHeader(OutputBuffer, "HOST", "239.255.255.250:1900");
        HTTPAddHeader(OutputBuffer, "MAN", "\"ssdp:discover\"");
        HTTPAddHeader(OutputBuffer, "MX", "10");
        if ((len = HTTPAddHeader(OutputBuffer, "ST", *(char* volatile*)&info->name)) <= 0) {
            return -1;
        }
        {
            u32 tm;
            UPnPGetHostAddr(&tm);
            if (tm != (u32)HostAddr) {
                return -1;
            }
            Stat[6]++;
            len = SOSendTo(sock, OutputBuffer, len, 0, &socket);
        }
    }
    return len;
}

/* walk the search-response handler list: re-arm or expire each handler's timer and
   return the earliest deadline.  GC/1.2.5n: the poll result has to be an inline
   local (function-level locals are never coalesced with an inline's objects), the
   deadline load is its own statement, and the minimum is a ?: (64-bit temp). */
#pragma push
#pragma inline_depth(4)
static inline void ssdpHandlerSend(s32 sock, SSDPSearchInfo* node, OSTime now, OSTime t) {
    if (now >= t) {
        SendSearch(sock, node);
    }
}
static inline void ssdpEarliest(OSTime* earliest, OSTime t) {
    *earliest = t > *earliest ? *earliest : t;
}
static inline OSTime ssdpHandlerPoll(SSDPSearchInfo* node, OSTime now) {
    OSTime t;
    BOOL enabled;

    enabled = OSDisableInterrupts();
    if (node->count > 0 && node->level > 0) {
        t = node->due;
        if (now >= t) {
            if (--node->level > 0) {
                node->due = node->start + ssdpBackoff(node->level, node->count);
            }
        }
    } else {
        t = now + OSSecondsToTicks((OSTime)1800);
    }
    OSRestoreInterrupts(enabled);
    return t;
}
static inline void ssdpHandlerStep(s32 sock, SSDPSearchInfo* node, OSTime now, OSTime* earliest) {
    OSTime t;

    t = ssdpHandlerPoll(node, now);
    ssdpHandlerSend(sock, node, now, t);
    ssdpEarliest(earliest, t);
}
OSTime ProcessSearchList(s32 sock, OSTime now)
{
    BOOL enabled;
    BOOL en;
    SSDPSearchInfo* node;
    SSDPSearchInfo* next;
    SSDPSearchInfo* p;
    SSDPSearchInfo* n;
    OSTime earliest;

    enabled = OSDisableInterrupts();
    node = SearchList.head;
    earliest = now + OSSecondsToTicks((OSTime)1800);
    next = node == NULL ? NULL : node->next;
    while (node != NULL) {
        OSRestoreInterrupts(enabled);
        ssdpHandlerStep(sock, node, now, &earliest);
        if (now >= node->start + (u32)(node->count * OS_TIMER_CLOCK)) {
            en = OSDisableInterrupts();
            p = node->next;
            n = node->prev;
            if (p == NULL) {
                SearchList.tail = n;
            } else {
                p->prev = n;
            }
            if (n == NULL) {
                SearchList.head = p;
            } else {
                n->next = p;
            }
            OSRestoreInterrupts(en);
            ssdpClearLocked(&node->level);
            node->func(0, 0, node);
        }
        enabled = OSDisableInterrupts();
        node = next;
        next = next == NULL ? NULL : next->next;
    }
    OSRestoreInterrupts(enabled);
    return earliest;
}
#pragma pop

static inline void dequeueSearch(SSDPSearchInfo** node)
{
    SSDPSearchInfo* next = SearchList.head->next;

    *node = SearchList.head;
    if (next == NULL) {
        SearchList.tail = NULL;
    } else {
        next->prev = NULL;
    }
    SearchList.head = next;
}

void ClearSearchList(void)
{
    SSDPSearchInfo* node;
    BOOL en;

    en = OSDisableInterrupts();
    while (SearchList.head != NULL) {
        dequeueSearch(&node);
        OSRestoreInterrupts(en);
        ssdpClearLocked(&node->level);
        node->func(0, 0, node);
        en = OSDisableInterrupts();
    }
    OSRestoreInterrupts(en);
}

char* SSDPGetServerName(void) {
    return ServerString;
}

s32 SSDPGetCacheControlMaxAge(char* msg)
{
    char cache_control[24];
    s8 max_age[24];
    s32 val;
    s8* p;

    if (HTTPGetHeader(msg, "CACHE-CONTROL", cache_control, 0x18) <= 0) {
        return -1;
    }
    if (HTTPGetParameter(cache_control, "max-age", max_age) <= 0) {
        return -1;
    }
    p = max_age;
    val = 0;
    while (isdigit(*p)) {
        val *= 10;
        val = *p + val;
        val -= 0x30;
        p++;
    }
    if (*p != 0) {
        return -1;
    }
    return val;
}
