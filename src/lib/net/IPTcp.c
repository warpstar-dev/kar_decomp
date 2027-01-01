/* Target symbol names (see config/GKYE01/symbols.txt). These must precede the
   includes so the shared-header prototypes also adopt the target names. */
#define TCPRespond TCPRespond
#define DoOption DoOption
#define DoUrg DoUrg
#define DoData DoData
#define TCPStopRxmitTimer TCPStopRxmitTimer
#define TCPInitRtt TCPInitRtt
#define IFRingInEx IFRingInEx
#define TCPOutput TCPOutput

#include <dolphin/ip.h>
#include <dolphin/private/ip.h>

#undef IFIsEmptyQueue
#define IFIsEmptyQueue(queue) ((queue)->next == NULL)

/* KAR (2003 SDK) version of the TCP input path. */

TCPStatistics TCPStat; // size: 0x14

static TCPInfo* DoListen(IPInterface* interface, TCPInfo* info, IPHeader* ip, TCPHeader* seg);
static TCPInfo* DoSynSent(IPInterface* interface, TCPInfo* info, IPHeader* ip, TCPHeader* seg);
static void DoData(IPInterface* interface, TCPInfo* info, IPHeader* ip, TCPHeader* tcp, u16 flag);

u16 TCPCheckSum(IFVec* vec /* r29 */, s32 nVec /* r23 */) {
    // Local variables
    IPHeader* ip; // r30
    s32 hlen; // r24
    u16* p; // r27
    s32 len; // r28
    u32 sum; // r31
    u32 odd; // r25

    sum = 0;
    ASSERTLINE(263, 0 < nVec);
    ASSERTLINE(264, IP_MIN_HLEN + TCP_MIN_HLEN <= vec->len);
    ip = (IPHeader*)vec->data;
    ASSERTLINE(268, ip->proto == IP_PROTO_TCP);
    hlen = IP_HLEN(ip);

    sum += ((u16*)ip->src)[0];
    sum += ((u16*)ip->src)[1];
    sum += ((u16*)ip->dst)[0];
    sum += ((u16*)ip->dst)[1];
    sum += IP_PROTO_TCP;
    sum += ip->len - hlen;

    p = (u16*)((u8*)ip + hlen);
    len = vec->len - hlen;
    for (;;) {
        while (1 < len) {
            sum += *p++;
            len -= 2;
        }
        if (len == 1) {
            odd = *(u8*)p << 8;
        } else {
            odd = 0;
        }
        do {
            if (--nVec <= 0) {
                sum += odd;
                goto done;
            }
            vec++;
        } while (vec->len == 0);
        p = (u16*)vec->data;
        if (len == 1) {
            odd |= *(u8*)p;
            sum += odd;
            ((u8*)p)++;
            len = vec->len - 1;
        } else {
            len = vec->len;
        }
    }
done:
    sum = (sum & 0xFFFF) + (sum >> 16);
    sum = (sum & 0xFFFF) + (sum >> 16);
    return sum ^ 0xFFFF;
}

#ifndef __OSSystemTime
#define __OSSystemTime ((volatile u32*)0x800030DC)
#endif

static inline u32 Rotate(u32 n, u32 s) {
    return (n << s) | (n >> (32 - s));
}

static inline s32 TCPIsn(IPInfo* info) {
    u32 m;

    m = *__OSSystemTime;
    m = Rotate(m, m % 32);
    if (info) {
        m ^= IPU32(info->local.addr);
        m = Rotate(m, m % 32);
        m ^= Rotate(info->local.port, info->remote.port & 31);
        m ^= IPU32(info->remote.addr);
        m = Rotate(m, m % 32);
        m ^= Rotate(info->remote.port, info->local.port & 31);
    }
    m += (u32)(OSGetTime() / (OSTime)(OS_TIMER_CLOCK / 250000));
    return m;
}

static int DoOption(TCPInfo* info, IPHeader*, TCPHeader* tcp) {
    int optlen;
    u8* opt;
    int len;
    u16 mss;

    for (optlen = TCP_HLEN(tcp) - TCP_MIN_HLEN, opt = (u8*)(tcp + 1); 0 < optlen && *opt != TCP_OPT_EOL; opt += len, optlen -= len) {
        if (*opt == TCP_OPT_NOP) {
            len = 1;
        } else {
            len = opt[1];
            if (len < 2) {
                break;
            }
        }
        switch (*opt) {
            case TCP_OPT_MSS:
                if (len == 4) {
                    mss = *(u16*)(opt + 2);
                    info->mss = MIN(mss, info->mss);
                    info->cWin = info->mss;
                    info->ssThresh = 65535;
                }
                break;
        }
    }
    return TRUE;
}

static inline s32 TCPGetSegmentLength(IPHeader* ip, TCPHeader* tcp) {
    s32 len;

    len = ip->len - IP_HLEN(ip) - TCP_HLEN(tcp);
    if (tcp->flag & TCP_FLAG_SYN) {
        len++;
    }
    if (tcp->flag & TCP_FLAG_FIN) {
        len++;
    }
    return len;
}

void TCPRespond(IPInterface* interface, u8* dstAddr, u16 dst, u8* srcAddr, u16 src, s32 seq, s32 ack, u16 flag, u16 win) {
    IPHeader* ip;
    TCPHeader* tcp;
    IFDatagram* datagram;

    datagram = interface->alloc(interface, sizeof(IFDatagram) + sizeof(IPHeader) + sizeof(TCPHeader));
    if (datagram != NULL) {
        ip = (IPHeader*)(datagram + 1);
        memmove(ip->dst, dstAddr, IP_ALEN);
        memmove(ip->src, srcAddr, IP_ALEN);
        ip->verlen = 0x45;
        ip->tos = 0;
        ip->len = IP_HLEN(ip) + TCP_MIN_HLEN;
        ip->ttl = 255;
        ip->proto = IP_PROTO_TCP;
        ip->frag = 0;

        tcp = (TCPHeader*)((u8*)ip + IP_HLEN(ip));
        tcp->src = src;
        tcp->dst = dst;
        tcp->seq = seq;
        tcp->ack = ack;
        tcp->flag = 0x5000 | (flag & 0x3F);
        tcp->win = win;
        tcp->sum = 0;
        tcp->urg = 0;

        datagram->nVec = 1;
        datagram->vec[0].data = ip;
        datagram->vec[0].len = ip->len;
        datagram->callback = NULL;
        datagram->param = NULL;
        datagram->queue = NULL;
        datagram->flag = 0;
        if (IPOut(datagram) < 0) {
            interface->free(interface, datagram, sizeof(IFDatagram) + sizeof(IPHeader) + sizeof(TCPHeader));
        }
    }
}

static inline void DoReset(IPInterface* interface, IPHeader* ip, TCPHeader* tcp) {
    u16 flag;
    s32 seq;
    s32 ack;

    flag = tcp->flag;
    if (!(flag & TCP_FLAG_RST)) {
        if (!(flag & TCP_FLAG_ACK)) {
            seq = 0;
            ack = tcp->seq + TCPGetSegmentLength(ip, tcp);
            flag = TCP_FLAG_RST | TCP_FLAG_ACK;
        } else {
            seq = tcp->ack;
            ack = 0;
            flag = TCP_FLAG_RST;
        }
        TCPRespond(interface, ip->src, tcp->src, ip->dst, tcp->dst, seq, ack, flag, 0);
    }
}

static inline void DoAck(IPInterface* interface, TCPInfo* info, IPHeader* ip, TCPHeader* tcp) {
    if (!(tcp->flag & TCP_FLAG_RST)) {
        TCPRespond(interface, ip->src, tcp->src, ip->dst, tcp->dst, info->sendMax, info->recvNext, 0x5000 | TCP_FLAG_ACK, info->recvWin);
    }
}

static int TCPTrimSegment(TCPInfo* info /* r31 */, TCPHeader* tcp /* r30 */, u16* flag /* r26 */) {
    // Local variables
    s32 drop; // r29
    int accept; // r27
    s32 end; // r25

    ASSERTLINE(654, flag);
    ASSERTLINE(655, TCP_STATE_SYN_RECEIVED <= info->state);

    *flag = (0 < info->segLen) ? TCP_FLAG_ACK : 0;
    drop = info->recvNext - tcp->seq;
    if (0 < drop) {
        *flag |= TCP_FLAG_ACK;
        if (tcp->flag & TCP_FLAG_SYN) {
            tcp->flag &= ~TCP_FLAG_SYN;
            tcp->seq++;
            info->segLen--;
            if (1 < tcp->urg) {
                tcp->urg--;
            } else {
                tcp->flag &= ~TCP_FLAG_URG;
            }
            drop--;
        }
        if (info->segLen <= drop) {
            if (tcp->flag & TCP_FLAG_FIN) {
                tcp->flag &= ~TCP_FLAG_FIN;
                info->segLen--;
            }
            drop = info->segLen;
        }
        if (0 < drop) {
            tcp->seq += drop;
            info->segLen -= drop;
            info->segBegin += drop;
            if (drop < tcp->urg) {
                tcp->urg -= (u16)drop;
            } else {
                tcp->flag &= ~TCP_FLAG_URG;
                tcp->urg = 0;
            }
        }
    }

    drop = (tcp->seq + info->segLen) - (info->recvNext + info->recvWin);
    if (0 < drop) {
        *flag |= TCP_FLAG_ACK;
        if (tcp->flag & TCP_FLAG_FIN) {
            tcp->flag &= ~TCP_FLAG_FIN;
            info->segLen--;
            drop--;
        }
        if (info->segLen < drop) {
            drop = info->segLen;
        }
        info->segLen -= drop;
    }

    if (info->recvWin == 0) {
        return tcp->seq == info->recvNext && info->segLen == 0;
    }

    ASSERTLINE(731, 0 < info->recvWin);
    accept = TCP_SEQ_GE(info->recvNext, tcp->seq) && TCP_SEQ_GT(tcp->seq, info->recvNext + info->recvWin);
    if (info->segLen == 0) {
        return accept;
    }

    ASSERTLINE(740, 0 < info->segLen);
    end = tcp->seq + info->segLen - 1;
    accept = TCP_SEQ_GE(info->recvNext, end) && TCP_SEQ_GT(end, info->recvNext + info->recvWin);
    return accept;
}

void TCPIn(IPInterface* interface, IPHeader* ip, u32) {
    TCPInfo* info;
    TCPHeader* tcp;
    IFVec vec;
    u16 flag;
    s32 len;
    TCPCallback callback;
    s32 sent;
    s32 sendLen;
    int finacked;
    TCPInfo* accepted;

    flag = 0;
    tcp = (TCPHeader*)((u8*)ip + IP_HLEN(ip));
    if (TCP_HLEN(tcp) < TCP_MIN_HLEN) {
        return;
    }
    if (ip->len < IP_HLEN(ip) + TCP_HLEN(tcp)) {
        return;
    }

    vec.data = ip;
    vec.len = ip->len;
    if (TCPCheckSum(&vec, 1) != 0) {
        return;
    }

    TCPStat.recvTotal++;
    info = TCPLookupInfo(ip, tcp);
    if ((info == NULL || info->state < TCP_STATE_ESTABLISHED) && TCPTestTimeWait(interface, ip, tcp)) {
        return;
    }
    if (info == NULL) {
        DoReset(interface, ip, tcp);
        return;
    }

    info->interface = interface;
    if (info->state == TCP_STATE_CLOSED) {
        return;
    }

    info->lastSend = OSGetTime();
    info->segLen = TCPGetSegmentLength(ip, tcp);
    info->segBegin = (u8*)tcp + TCP_HLEN(tcp);

    switch (info->state) {
        case TCP_STATE_LISTEN:
            accepted = DoListen(interface, info, ip, tcp);
            if (!accepted) {
                return;
            }
            TCPTrimSegment(accepted, tcp, &flag);
            if (tcp->flag & TCP_FLAG_FIN) {
                tcp->flag &= ~TCP_FLAG_FIN;
                accepted->segLen--;
            }
            DoData(interface, accepted, ip, tcp, 0);
            return;
        case TCP_STATE_SYN_SENT:
            if (!DoSynSent(interface, info, ip, tcp)) {
                return;
            }
            TCPTrimSegment(info, tcp, &flag);
            if (tcp->flag & TCP_FLAG_FIN) {
                tcp->flag &= ~TCP_FLAG_FIN;
                info->segLen--;
            }
            DoData(interface, info, ip, tcp, 0);
            return;
        case TCP_STATE_SYN_RECEIVED:
            if (tcp->flag & TCP_FLAG_ACK) {
                if (TCP_SEQ_GE(tcp->ack, info->sendUna) || TCP_SEQ_GT(info->sendMax, tcp->ack)) {
                    DoReset(interface, ip, tcp);
                    return;
                }
            }
            if (TCP_SEQ_GT(tcp->seq, info->irs)) {
                DoReset(interface, ip, tcp);
                return;
            }
            break;
    }

    if (tcp->flag & TCP_FLAG_RST) {
        if (TCP_SEQ_GE(info->recvNext, tcp->seq) && TCP_SEQ_GT(tcp->seq, info->recvNext + info->recvWin)) {
            switch (info->state) {
                case TCP_STATE_SYN_RECEIVED:
                    info->err = -11;
                    TCPAbort(info);
                    return;
                case TCP_STATE_ESTABLISHED:
                case TCP_STATE_FIN_WAIT1:
                case TCP_STATE_FIN_WAIT2:
                case TCP_STATE_CLOSE_WAIT:
                    info->err = -3;
                    TCPAbort(info);
                    return;
                case TCP_STATE_CLOSING:
                case TCP_STATE_LAST_ACK:
                    TCPAbort(info);
                    return;
                case TCP_STATE_TIME_WAIT:
                    return;
            }
        } else {
            return;
        }
    }

    if (!TCPTrimSegment(info, tcp, &flag)) {
        DoAck(interface, info, ip, tcp);
        return;
    }

    if (tcp->flag & TCP_FLAG_SYN) {
        info->err = -3;
        DoReset(interface, ip, tcp);
        TCPAbort(info);
        return;
    }

    if (!(tcp->flag & TCP_FLAG_ACK)) {
        return;
    }

    sendLen = info->sendLen;
    if (info->sendCallback && 0 < info->userSendLen) {
        sendLen += info->userSendLen;
    }

    switch (info->state) {
        case TCP_STATE_SYN_RECEIVED:
            if (info->sendUna == info->iss) {
                info->sendUna++;
                if (TCP_SEQ_GT(info->sendNext, info->sendUna)) {
                    info->sendNext = info->sendUna;
                }
            }
            info->sendWin = tcp->win;
            info->sendWL1 = tcp->seq;
            info->sendWL2 = tcp->ack;
            info->sendMaxWin = info->sendWin;
            info->state = TCP_STATE_ESTABLISHED;
            if (info->openCallback) {
                if (info->openResult) {
                    *info->openResult = 0;
                    info->openResult = NULL;
                }
                callback = info->openCallback;
                info->openCallback = NULL;
                callback(info, 0);
            }
            // fallthrough
        case TCP_STATE_ESTABLISHED:
        case TCP_STATE_FIN_WAIT1:
        case TCP_STATE_FIN_WAIT2:
        case TCP_STATE_CLOSE_WAIT:
        case TCP_STATE_CLOSING:
            if (TCP_SEQ_GT(info->sendMax, tcp->ack)) {
                DoAck(interface, info, ip, tcp);
                return;
            }

            if (TCP_SEQ_GT(info->sendWL1, tcp->seq) || (info->sendWL1 == tcp->seq && TCP_SEQ_GE(info->sendWL2, tcp->ack)) || (info->sendWL2 == tcp->ack && info->sendWin < tcp->win)) {
                info->sendWin = tcp->win;
                info->sendWL1 = tcp->seq;
                info->sendWL2 = tcp->ack;
                if (info->sendMaxWin < info->sendWin) {
                    info->sendMaxWin = info->sendWin;
                }
            }

            if (info->cWin <= info->ssThresh) {
                info->cWin += info->mss;
            } else {
                info->cWin += info->mss * info->mss / info->cWin;
            }
            if (65535 < info->cWin) {
                info->cWin = 65535;
            }

            if (info->rttTiming && TCP_SEQ_GT(info->rttSeq, tcp->ack)) {
                info->rttTiming = FALSE;
                TCPUpdateRtt(info, OSGetTime() - info->rtt);
            }

            if (TCP_SEQ_GT(info->sendUna, tcp->ack)) {
                sent = tcp->ack - info->sendUna;
                if (sendLen < sent) {
                    finacked = TRUE;
                    sent--;
                } else {
                    finacked = FALSE;
                }
                info->sendUna = tcp->ack;
                if (TCP_SEQ_GT(info->sendNext, info->sendUna)) {
                    info->sendNext = info->sendUna;
                }
                if (0 < sent && 0 < info->sendLen) {
                    len = MIN(sent, info->sendLen);
                    info->sendPtr = IFRingPut(info->sendData, info->sendBuff, info->sendPtr, info->sendLen, len);
                    sent -= len;
                    info->sendLen -= len;
                }
                if (0 < sent && info->sendCallback && 0 < info->userSendLen) {
                    info->userSendData += sent;
                    info->userSendLen -= sent;
                    info->userAcked += sent;
                }
                TCPSendIn(info, FALSE);
                if (0 < info->pair.poll) {
                    __IPWakeupPollingThreads();
                }
            } else {
                finacked = FALSE;
            }

            TCPStopRxmitTimer(info, tcp);

            callback = info->sendCallback;
            if (callback && info->userSendLen <= 0) {
                if (info->sendResult) {
                    *info->sendResult = info->userAcked;
                    info->sendResult = NULL;
                }
                info->sendCallback = NULL;
                callback(info, info->userAcked);
            }

            switch (info->state) {
                case TCP_STATE_FIN_WAIT1:
                    if (finacked) {
                        info->state = TCP_STATE_FIN_WAIT2;
                    }
                    break;
                case TCP_STATE_CLOSING:
                    if (finacked) {
                        info->state = TCP_STATE_TIME_WAIT;
                        TCPStartTimeWait(interface, info);
                    }
                    break;
            }
            break;
        case TCP_STATE_LAST_ACK:
            if (sendLen < tcp->ack - info->sendUna) {
                if (info->recvCallback) {
                    if (info->recvResult) {
                        *info->recvResult = 0;
                        info->recvResult = NULL;
                    }
                    info->recvCallback(info, 0);
                }
                TCPAbort(info);
                return;
            }
            break;
    }

    DoData(interface, info, ip, tcp, flag);
}

static TCPInfo* DoListen(IPInterface* interface /* r22 */, TCPInfo* info /* r30 */, IPHeader* ip /* r28 */, TCPHeader* seg /* r29 */) {
    // Local variables
    IPHeader* header; // r24
    TCPInfo* accepted; // r31
    int accept; // r23
    IFQueue* ___next; // r27
    IFQueue* ___prev; // r26

    // References
    // -> struct IFQueue TCPInfoQueue;
    ASSERTLINE(1364, seg->dst == info->pair.local.port);

    if (IPIsBroadcastAddr(info->interface, ip->src) || IP_CLASSD(ip->src)) {
        return NULL;
    }
    if (seg->flag & TCP_FLAG_RST) {
        return NULL;
    }
    if (seg->flag & TCP_FLAG_ACK) {
        DoReset(info->interface, ip, seg);
        return NULL;
    }
    if (!(seg->flag & TCP_FLAG_SYN)) {
        return NULL;
    }

    if (info->local) {
        memmove(info->local->addr, ip->dst, IP_ALEN);
        info->local->port = seg->dst;
    }
    if (info->remote) {
        memmove(info->remote->addr, ip->src, IP_ALEN);
        info->remote->port = seg->src;
    }

    if (info->openCallback) {
        if (info->openResult) {
            *info->openResult = 0;
        }
        accept = ((int (*)(TCPInfo*, s32))info->openCallback)(info, 0);
        if (!accept) {
            return NULL;
        }
    }

    if (info->queueListen.next == NULL) {
        return NULL;
    }

    accepted = (TCPInfo*)info->queueListen.next;
    ___next = accepted->linkListen.next;
    if (___next == NULL) {
        info->queueListen.prev = NULL;
    } else {
        ((TCPInfo*)___next)->linkListen.prev = NULL;
    }
    info->queueListen.next = ___next;

    ASSERTLINE(1424, accepted->listening == info);
    accepted->listening = NULL;
    accepted->interface = interface;
    accepted->err = 0;
    TCPInitRtt(accepted);
    accepted->flag &= ~0x30086;
    accepted->flag |= info->flag & 0x30086;
    accepted->flag |= 0x100;
    accepted->linger = info->linger;

    accepted->sendPtr = accepted->sendData;
    accepted->sendLen = 0;
    accepted->recvPtr = accepted->recvData;
    accepted->recvWin = accepted->recvBuff;
    accepted->recvUser = 0;
    ASSERTLINE(1440, IFIsEmptyQueue(&accepted->queueListen));
    accepted->userSendData = NULL;
    accepted->userSendLen = 0;
    accepted->userData = NULL;
    accepted->userBuff = 0;
    accepted->userLen = 0;

    memmove(accepted->pair.remote.addr, ip->src, IP_ALEN);
    memmove(accepted->pair.local.addr, ip->dst, IP_ALEN);
    accepted->pair.remote.port = seg->src;
    accepted->pair.local.port = seg->dst;

    header = (IPHeader*)accepted->header;
    memmove(header->dst, ip->src, IP_ALEN);
    memmove(header->src, ip->dst, IP_ALEN);

    accepted->mss = interface->mtu - 40;
    accepted->cWin = accepted->mss;
    accepted->ssThresh = 65535;
    DoOption(accepted, ip, seg);

    accepted->iss = TCPIsn(&accepted->pair);
    accepted->irs = seg->seq;
    accepted->recvAcked = accepted->irs;
    accepted->recvNext = seg->seq + 1;
    accepted->recvUp = info->recvNext;
    accepted->sendUna = accepted->iss;
    accepted->sendNext = accepted->iss;
    accepted->sendMax = accepted->iss;
    accepted->sendUp = accepted->iss;
    accepted->segLen = info->segLen;
    accepted->segBegin = info->segBegin;
    info->segLen = 0;
    info->segBegin = NULL;
    accepted->state = TCP_STATE_SYN_RECEIVED;

    ___prev = TCPInfoQueue.prev;
    if (___prev == NULL) {
        TCPInfoQueue.next = (IFQueue*)accepted;
    } else {
        ((TCPInfo*)___prev)->pair.link.next = (IFQueue*)accepted;
    }
    accepted->pair.link.prev = ___prev;
    accepted->pair.link.next = NULL;
    TCPInfoQueue.prev = (IFQueue*)accepted;

    return accepted;
}

static TCPInfo* DoSynSent(IPInterface*, TCPInfo* info /* r31 */, IPHeader* ip /* r28 */, TCPHeader* seg /* r30 */) {
    // Local variables
    TCPCallback callback; // r29

    if (seg->flag & TCP_FLAG_ACK) {
        if (TCP_SEQ_GE(seg->ack, info->iss) || TCP_SEQ_GT(info->sendMax, seg->ack)) {
            DoReset(info->interface, ip, seg);
            return NULL;
        }
    }

    if (seg->flag & TCP_FLAG_RST) {
        if (seg->flag & TCP_FLAG_ACK) {
            info->err = -3;
            TCPAbort(info);
        }
        return NULL;
    }

    if (!(seg->flag & TCP_FLAG_SYN)) {
        return NULL;
    }

    info->recvNext = seg->seq + 1;
    info->recvUp = info->recvNext;
    info->irs = seg->seq;
    info->recvAcked = info->irs;
    DoOption(info, ip, seg);

    if (seg->flag & TCP_FLAG_ACK) {
        if (info->rttTiming && TCP_SEQ_GT(info->rttSeq, seg->ack)) {
            info->rttTiming = FALSE;
            TCPUpdateRtt(info, OSGetTime() - info->rtt);
        }
        info->sendWin = seg->win;
        info->sendWL1 = seg->seq;
        info->sendWL2 = seg->ack;
        info->sendMaxWin = info->sendWin;
        if (info->sendUna == info->iss) {
            info->sendUna++;
            if (TCP_SEQ_GT(info->sendNext, info->sendUna)) {
                info->sendNext = info->sendUna;
            }
        }
        TCPStopRxmitTimer(info, seg);
        info->state = TCP_STATE_ESTABLISHED;
        if (info->openCallback) {
            if (info->openResult) {
                *info->openResult = 0;
                info->openResult = NULL;
            }
            callback = info->openCallback;
            info->openCallback = NULL;
            callback(info, 0);
        }
        return info;
    }

    info->state = TCP_STATE_SYN_RECEIVED;
    return info;
}

static int DoUrg(TCPInfo* info /* r31 */, TCPHeader* tcp /* r30 */) {
    // Local variables
    s32 up; // r29

    ASSERTLINE(1615, (tcp->flag & TCP_FLAG_SYN) == 0);
    if ((tcp->flag & TCP_FLAG_URG) && tcp->urg != 0) {
        switch (info->state) {
            case TCP_STATE_ESTABLISHED:
            case TCP_STATE_FIN_WAIT1:
            case TCP_STATE_FIN_WAIT2:
                up = tcp->seq + tcp->urg;
                up = TCP_SEQ_GT(info->recvUp, up) ? up : info->recvUp;
                info->recvUp = up;
                info->flag &= ~0x60;
                if (tcp->urg <= info->segLen) {
                    info->oob = info->segBegin[tcp->urg - 1];
                    info->flag |= 0x20;
                }
                info->recvUrg = info->userLen + info->recvUser + (info->recvUp - info->recvNext);
                break;
            case TCP_STATE_CLOSE_WAIT:
            case TCP_STATE_CLOSING:
            case TCP_STATE_LAST_ACK:
            case TCP_STATE_TIME_WAIT:
                break;
        }
    } else {
        if (TCP_SEQ_GT(info->recvUp, info->recvNext)) {
            info->recvUp = info->recvNext;
        }
    }
    return 0;
}

static void DoData(IPInterface* interface, TCPInfo* info, IPHeader* ip, TCPHeader* tcp, u16 flag) {
    TCPCallback callback;
    s32 result;
    s32 adv;
    int urg;

    info->err = 0;
    urg = DoUrg(info, tcp);

    switch (info->state) {
        case TCP_STATE_SYN_RECEIVED:
        case TCP_STATE_ESTABLISHED:
            if (info->closeCallback || (info->flag & 0x8)) {
                info->state = TCP_STATE_FIN_WAIT1;
            }
            // fallthrough
        case TCP_STATE_FIN_WAIT1:
        case TCP_STATE_FIN_WAIT2:
            adv = info->segLen;
            if (tcp->flag & TCP_FLAG_SYN) {
                adv--;
            }
            if (tcp->flag & TCP_FLAG_FIN) {
                adv--;
            }
            if ((info->flag & 0x11) && 0 < adv) {
                info->err = -8;
                DoReset(interface, ip, tcp);
                TCPAbort(info);
                return;
            }

            if (info->recvNext == tcp->seq) {
                adv -= urg;
                if (0 < adv) {
                    flag |= TCP_FLAG_ACK;
                    info->recvPtr = IFRingInEx(info->recvData, info->recvBuff, info->recvPtr, info->recvUser, 0, info->segBegin, &adv, info->asb, 4);
                    info->recvUser += adv;
                    info->segBegin += adv;
                    info->recvNext += adv;
                    info->recvWin -= adv;
                }
            } else {
                info->recvPtr = IFRingInEx(info->recvData, info->recvBuff, info->recvPtr, info->recvUser, tcp->seq - info->recvNext, info->segBegin, &adv, info->asb, 4);
                if (tcp->flag & TCP_FLAG_FIN) {
                    tcp->flag &= ~TCP_FLAG_FIN;
                    info->segLen--;
                }
            }
            break;
        case TCP_STATE_CLOSE_WAIT:
        case TCP_STATE_CLOSING:
        case TCP_STATE_LAST_ACK:
        case TCP_STATE_TIME_WAIT:
            break;
    }

    if (tcp->flag & TCP_FLAG_FIN) {
        info->recvNext++;
        info->flag &= ~0x4;
        switch (info->state) {
            case TCP_STATE_SYN_RECEIVED:
            case TCP_STATE_ESTABLISHED:
                info->state = TCP_STATE_CLOSE_WAIT;
                break;
            case TCP_STATE_FIN_WAIT1:
                info->state = TCP_STATE_CLOSING;
                break;
            case TCP_STATE_FIN_WAIT2:
                info->state = TCP_STATE_TIME_WAIT;
                break;
        }
    }

    if (info->recvCallback) {
        result = TCPRecvOut(info);
        if (0 < result || (tcp->flag & TCP_FLAG_FIN)) {
            callback = info->recvCallback;
            if (info->recvResult) {
                *info->recvResult = result;
                info->recvResult = NULL;
            }
            info->recvCallback = NULL;
            info->userData = NULL;
            info->userLen = 0;
            callback(info, result);
        }
    }

    if (0 < info->recvUrg && (0 < info->recvUrg || (info->flag & 0x20)) && info->urgCallback && !(info->flag & 0x40)) {
        if (info->flag & 0x20) {
            result = TRUE;
            if (!(info->flag & 0x800)) {
                info->flag ^= 0x60;
            }
        } else {
            result = FALSE;
        }
        if (info->urgResult) {
            *info->urgResult = result;
            info->urgResult = NULL;
        }
        if (info->urgData) {
            *info->urgData = info->oob;
            info->urgData = NULL;
        }
        callback = info->urgCallback;
        info->urgCallback = NULL;
        callback(info, result);
    }

    if (tcp->flag & TCP_FLAG_FIN) {
        if (info->state == TCP_STATE_TIME_WAIT) {
            TCPStartTimeWait(info->interface, info);
        }
        if (0 < info->pair.poll) {
            __IPWakeupPollingThreads();
        }
    }
    TCPOutput(info, flag);
}

s32 TCPSendIn(TCPInfo* info /* r31 */, BOOL nonblock /* r28 */) {
    // Local variables
    s32 useable; // r29
    s32 len; // r30

    if (info->sendCallback == NULL || info->userSendLen <= 0) {
        return 0;
    }

    if (!nonblock && info->sendLen == 0 && info->sendBuff < info->userSendLen) {
        len = 0;
    } else {
        useable = info->sendBuff - info->sendLen;
        len = MIN(useable, info->userSendLen);
    }

    if (0 < len) {
        info->sendPtr = IFRingIn(info->sendData, info->sendBuff, info->sendPtr, info->sendLen, info->userSendData, len);
        info->sendLen += len;
        info->userSendData += len;
        info->userSendLen -= len;
        info->userAcked += len;
    }

    if (nonblock) {
        info->userSendData = NULL;
        info->userSendLen = 0;
    }
    return len;
}

s32 TCPPeekOut(TCPInfo* info /* r31 */, void* ptr /* r1+0xC */, s32 len /* r30 */, BOOL peek /* r1+0x14 */) {
    // Local variables
    void* nextPtr; // r28
    u8 oob; // r1+0x1C

    len = MIN(len, info->recvUser);
    if (len <= 0) {
        return 0;
    }

    if (0 < info->recvUrg) {
        if (info->recvUrg == 1) {
            if (info->flag & 0x80) {
                info->recvPtr = IFRingOut(info->recvData, info->recvBuff, info->recvPtr, info->recvUser, &oob, 1);
                info->recvUser--;
                info->recvUrg--;
                len = MIN(len, info->recvUser);
            } else {
                len = 1;
            }
        } else if (info->recvUrg <= len) {
            len = info->recvUrg - 1;
        }
    }

    if (0 < len) {
        nextPtr = IFRingOut(info->recvData, info->recvBuff, info->recvPtr, info->recvUser, ptr, len);
        if (!peek) {
            info->recvPtr = nextPtr;
            info->recvUser -= len;
            if (0 < info->recvUrg) {
                info->recvUrg -= len;
            }
        }
    }
    return len;
}

s32 TCPRecvOut(TCPInfo* info /* r31 */) {
    // Local variables
    u8* ptr; // r28
    s32 len; // r30
    BOOL peek; // r29

    peek = (info->flag & 0x400) ? TRUE : FALSE;
    ASSERTLINE(2017, info->userData);
    ptr = info->userData + info->userLen;
    len = info->userBuff - info->userLen;
    len = TCPPeekOut(info, ptr, len, peek);
    if (peek) {
        return len;
    }
    return info->userLen += len;
}

void TCPNotify(IPHeader* ip /* r31 */, const u8*, s32 err /* r1+0x10 */) {
    // Local variables
    TCPInfo* info; // r30
    TCPHeader* tcp; // r29

    // References
    // -> struct IFQueue TCPInfoQueue;
    tcp = (TCPHeader*)((u8*)ip + IP_HLEN(ip));
    info = (TCPInfo*)IPLookupInfo(&TCPInfoQueue, ip->dst, ip->src, tcp->dst, tcp->src, 0);
    if (info) {
        info->err = err;
    }
}

void TCPSourceQuench(IPHeader* ip /* r30 */, const u8*) {
    // Local variables
    TCPInfo* info; // r31
    TCPHeader* tcp; // r29

    // References
    // -> struct IFQueue TCPInfoQueue;
    tcp = (TCPHeader*)((u8*)ip + IP_HLEN(ip));
    info = (TCPInfo*)IPLookupInfo(&TCPInfoQueue, ip->dst, ip->src, tcp->dst, tcp->src, 0);
    if (info) {
        info->cWin = info->mss;
    }
}

