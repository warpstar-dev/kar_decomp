/* UPnPHttpd.c: dolphin/upnp/UPnPHttpd.c (same 8 functions in the same order). the file's own data tail is written out:
 * CheckMethod's method-name array (its .rodata image 0x8048C620 and the "GET" .. "OPTIONS" strings at 4 mod 8 behind
 * GetRequestedFile's "/" in .sdata), SendResponse's "CAB" / "CB" and "Accept-Language". */
#include "types.h"
#include "msl/string.h"
#include "dolphin/upnp.h"
#include "dolphin/socket.h"
#include "dolphin/os.h"
#include "dolphin/os/OSThread.h"

static OSThreadQueue Event;
static u32 HostAddr;
static UPnPHttpFile* HttpFile; /* the served file table */
static u32 NumOfFile;
static volatile s32 State;

s32 GetRequestedFile(char* path)
{
    char buf[0x200];
    char prefix[8] = "http://";
    u32 len;
    char* p;
    u32 i;

    len = strlen(path);
    if (strncmp(path, prefix, 7) == 0) {
        if (len <= 7) {
            return -1;
        }
        p = strchr(path + 7, '/');
        path = p;
        if (p == NULL) {
            return -1;
        }
    }
    UPnPReplaceEscaped(path);
    UPnPRemoveSemicolon(path);
    if (UPnPRemoveDots(path) < 0) {
        return -1;
    }
    if (*path != '/') {
        strcpy(buf, "/");
        strcat(buf, path);
    } else {
        strcpy(buf, path);
    }
    if (buf[strlen(buf) - 1] == '/') {
        strcat(buf, "index.html");
    }
    for (i = 0; i < NumOfFile; i++) {
        if (strcmp(buf, HttpFile[i].name) == 0) {
            break;
        }
    }
    if (i == NumOfFile) {
        return -1;
    }
    return i;
}

s32 CheckMethod(char *name, s32 flag)
{
    char* tbl[8] = { "GET", "PUT", "POST", "HEAD", "TRACE", "DELETE", "CONNECT", "OPTIONS" };
    u32 len0;
    u32 lenLast;
    u32 len;
    u32 i;
    u32 pad;

    len0 = strlen(tbl[0]);
    lenLast = strlen(tbl[7]);
    len = strlen(name);
    if (len > lenLast) {
        return -1;
    }
    if (flag != 0) {
        if (len < len0) {
            return -1;
        }
        for (i = 0; i < 8; i++) {
            u32 l = strlen(tbl[i]);
            if (len == l && (s32)strncmp(name, tbl[i], l) == 0) {
                return i;
            }
        }
        return -1;
    }
    for (i = 0; i < 8; i++) {
        if ((s32)strncmp(name, tbl[i], len) == 0) {
            return 8;
        }
    }
    return -1;
}

s32 ReadHttpHeader(char* msg, s32 len, s32* method, char* buf)
{
    char tmp1[0x10];
    char tmp2[0x10];
    s32 i;
    s32 r;

    if (msg[0] == 0xD && msg[1] == 0xA) {
        len -= 2;
        msg += 2;
        if (len <= 0) {
            return 1;
        }
    }
    memset(tmp1, 0, 0x10);
    r = HTTPGetMethod(msg, tmp1);
    if (r < 0) {
        return -1;
    }
    if (r == 0) {
        if (CheckMethod(tmp1, 0) == -1) {
            return -1;
        }
        return 1;
    }
    *method = CheckMethod(tmp1, 1);
    if (*method == -1) {
        return -1;
    }
    memset(buf, 0, 0x200);
    if (HTTPGetRequestURI(msg, buf, 0x200) == 0) {
        return 1;
    }
    r = HTTPGetProtocol(msg, tmp2);
    if (r < 0) {
        return -1;
    }
    if (r == 0) {
        return 1;
    }
    for (i = len - 4; i >= 0; i--) {
        if (msg[i] == 0xD && msg[i + 1] == 0xA && msg[i + 2] == 0xD && msg[i + 3] == 0xA) {
            return 0;
        }
    }
    return 1;
}

/* The debug HTTP server's request handler (called by its poll loop HTTPLoop once a request is complete):
   GET (method 0) / HEAD (3) of a file in the served table, else 405 Method Not Allowed (with Allow) or
   404 Not Found through SendResponseStatus. Returns 1 when the caller should send the file body. */


s32 SendResponse(s32 fd, char* buf, s32 method, char* path, s32* file)
{
    char lang[0x40] = { 0 };
    UPnPHttpFile* rec;
    s32 idx;

    if (buf[0] == 0xD && buf[1] == 0xA) {
        buf += 2;
    }

    if (method != 0 && method != 3) {
        if (SendResponseStatus(fd, 405, "CAB") != 0) {
            return 0;
        }
        return -1;
    }

    *file = GetRequestedFile(path);
    if (*file < 0) {
        if (SendResponseStatus(fd, 404, "CB") != 0) {
            return 0;
        }
        return -1;
    }

    HTTPGetHeader(buf, "Accept-Language", lang, 0x40);
    rec = HttpFile;
    idx = *file;
    if (SendResponseOK(fd, rec[idx].size, rec[idx].name, lang) == 0) {
        return -1;
    }
    if (method == 0) {
        return 1;
    }
    SOShutdown(fd, 1);
    return 0;
}

#pragma opt_loop_invariants off

#define OS_BUS_CLOCK (*(u32*)0x800000F8)

typedef struct Client {
    char buf[0x200];
    s32 len;
    s32 size;
    u8* data;
    s32 sent;
    s64 time;
    s32 keep;
    u8 pad[4];
} Client;

static Client Sdata[5]; /* the connection slots (mkdd UPnPHttpd.c .bss Sdata, 5 x 0x220) */

inline void closeConn(SOPollFD* p, s32 fd, SOPollFD* fds, s32 listen)
{
    SOLinger l;
    l.linger = 0;
    l.onoff = 1;
    SOSetSockOpt(fd, 0xFFFF, 0x80, &l, 8);
    SOClose(fd);
    p->fd = -1;
    if (fds[0].fd == -1) {
        fds[0].fd = listen;
    }
}

inline s32 sendMore(s32 fd, Client* c)
{
    s32 n = c->size - c->sent;
    s32 r = SOWrite(fd, c->data + c->sent, n);
    if (r < 0) {
        return -1;
    }
    if (r < n) {
        c->sent += r;
        return 1;
    }
    c->sent += r;
    SOShutdown(fd, 1);
    return 0;
}

/* The debug HTTP server's loop: polls the listening socket and up to 5 connections, reads each request into its
   Client, parses it (ReadHttpHeader), answers it (SendResponse) and streams a file's body (sendMore); a connection idle
   for 30 s is closed. */
s32 HTTPLoop(s32 listen)
{
    SOPollFD* p;
    SOPollFD fds[6];
    SOSockAddr addr;
    s32 i;
    s32 idx;
    s32 fd;
    s32 sock;
    s32 r;
    s32 method;
    Client* c;
    char buf[0x200];
    u32 busClock;
    Client* clients = Sdata;

    fds[0].fd = listen;
    fds[0].events = 1;
    for (i = 1; i < 6; i++) {
        fds[i].fd = -1;
        memset(&clients[i - 1], 0, sizeof(Client));
    }
    busClock = OS_BUS_CLOCK;
    while (1) {
        r = SOPoll(fds, 6, busClock / 4);
        if (r < 0) {
            return r;
        }
        if (fds[0].revents & 1) {
            memset(&addr, 0, 8);
            addr.len = 8;
            sock = SOAccept(listen, &addr);
            if (sock < 0) {
                return sock;
            }
            for (i = 1; i < 6; i++) {
                if (fds[i].fd < 0) {
                    c = &clients[i - 1];
                    fds[i].fd = sock;
                    fds[i].events = 1;
                    memset(c, 0, sizeof(Client));
                    c->time = OSGetTime() + (busClock >> 2) * 30;
                    c->keep = 1;
                    break;
                }
            }
            for (i = 1; i < 6; i++) {
                if (fds[i].fd < 0) {
                    break;
                }
            }
            if (i == 6) {
                fds[0].fd = -1;
            }
        } else if (fds[0].revents & 0x20) {
            continue;
        }
        for (i = 1; i < 6; i++) {
            p = &fds[i];
            fd = p->fd;
            c = &clients[i - 1];
            if (fd < 0) {
                continue;
            }
            if (c->time < OSGetTime()) {
                closeConn(p, fd, fds, listen);
            } else if (p->revents & 1) {
                r = SORead(fd, c->buf + c->len, 0x200 - c->len);
                if (r < 0) {
                    closeConn(p, fd, fds, listen);
                } else if (r == 0) {
                    if (c->keep == 0) {
                        r = SOFcntl(fd, 3, 0);
                        SOFcntl(fd, 4, r & ~4);
                        SOClose(fd);
                        p->fd = -1;
                        if (fds[0].fd == -1) {
                            fds[0].fd = listen;
                        }
                    } else {
                        closeConn(p, fd, fds, listen);
                    }
                } else {
                    if ((c->len += r) >= 0x200) {
                        closeConn(p, fd, fds, listen);
                    } else {
                        switch (ReadHttpHeader(c->buf, c->len, &method, buf)) {
                        case -1:
                            closeConn(p, fd, fds, listen);
                            break;
                        case 0:
                            switch (SendResponse(fd, c->buf, method, buf, &idx)) {
                            case -1:
                                closeConn(p, fd, fds, listen);
                                break;
                            case 1:
                                c->data = HttpFile[idx].data;
                                c->size = HttpFile[idx].size;
                                switch (sendMore(fd, c)) {
                                case -1:
                                    closeConn(p, fd, fds, listen);
                                    break;
                                case 1:
                                    p->events = 8;
                                    break;
                                case 0:
                                    c->keep = 0;
                                    break;
                                }
                                break;
                            case 0:
                                c->keep = 0;
                                break;
                            }
                            break;
                        case 1:
                            break;
                        }
                    }
                }
            } else if (p->revents & 8) {
                switch (sendMore(fd, c)) {
                case -1:
                    closeConn(p, fd, fds, listen);
                    break;
                case 0:
                    c->keep = 0;
                    p->events = 1;
                    break;
                case 1:
                    break;
                }
            } else if (p->revents & 0x20) {
                SORead(fd, c->buf + c->len, 0x200 - c->len);
                closeConn(p, fd, fds, listen);
            }
        }
    }
}

void* HTTPMain(void* unused) {
    s32 s;
    s32 one;
    SOSockAddrIn addr;
    s32 flags;

    for (;;) {
        UPnPGetHostAddr(&HostAddr);
        if (HostAddr == 0 || State != 2) {
            OSSleepThread(&Event);
            continue;
        }
        s = SOSocket(2, 1, 0);
        if (s < 0) {
            continue;
        }
        one = 1;
        SOSetSockOpt(s, 0xFFFF, 4, &one, 4);
        memset(&addr, 0, 8);
        addr.family = 2;
        addr.len = 8;
        addr.addr = 0;
        addr.port = 0x76C;
        if (SOBind(s, &addr) >= 0 && SOListen(s, 5) >= 0) {
            flags = SOFcntl(s, 3, 0);
            SOFcntl(s, 4, flags | 4);
            HTTPLoop(s);
        }
        SOClose(s);
        State = 1;
    }
}

void UPnPHttpInit(UPnPHttpConfig* conf) {
    if (State == 0) {
        State = 1;
        OSInitThreadQueue(&Event);
        HttpFile = conf->file;
        NumOfFile = conf->fileNum;
        OSCreateThread(conf->thread, HTTPMain, NULL,
                          conf->stack, conf->stackSize, conf->priority, 0);
        OSResumeThread(conf->thread);
    }
}


void UPnPHttpStart(void) {
    if (State == 1) {
        State = 2;
        OSWakeupThread(&Event);
    }
}
