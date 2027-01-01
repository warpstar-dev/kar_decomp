/* PPP (LCP/IPCP state machine) for the 2003 Dolphin SDK IP library (Kirby
 * Air Ride). Simpler than the 2004 version: no interrupt locking, no layer
 * links; LCP knows its upper layer (IPCP) through conf->upper. */
#include <dolphin/ip.h>
#include <dolphin/private/ip.h>

#ifdef NULL
#undef NULL
#endif
#define NULL 0

/* this-layer actions */
#define TLU(conf) ((conf)->up(conf))
#define TLD(conf) (OSCancelAlarm(&(conf)->alarm), (conf)->down(conf))
#define TLS(conf) ((conf)->started(conf))
#define TLF(conf) (OSCancelAlarm(&(conf)->alarm), (conf)->finished(conf))

static void LCPOut(PPPConf* conf, u8 code, u8 id, s32 len, void* data) {
    IPInterface* interface;
    IFDatagram* datagram;
    u16* proto;
    LCPHeader* hdr;
    BOOL enabled;
    PPPConf* lcp;

    enabled = OSDisableInterrupts();
    interface = conf->interface;
    lcp = (PPPConf*)interface->ppp.next;
    if (code == 1 || code == 5) {
        OSCancelAlarm(&conf->alarm);
        OSSetAlarm(&conf->alarm, OSSecondsToTicks((OSTime)3), PPPTimeout);
    }

    if (lcp->mru < len + 4) {
        len = lcp->mru - sizeof(LCPHeader);
    }

    datagram = (IFDatagram*)interface->alloc(interface, sizeof(IFDatagram) + sizeof(u16) + sizeof(LCPHeader) + len);
    if (datagram != NULL) {
        proto = (u16*)(datagram + 1);
        *proto = conf->protocol;
        hdr = (LCPHeader*)(proto + 1);
        hdr->code = code;
        hdr->id = id;
        hdr->len = len + sizeof(LCPHeader);
        memmove(hdr + 1, data, len);
        datagram->nVec = 1;
        datagram->vec[0].data = proto;
        datagram->vec[0].len = len + sizeof(u16) + sizeof(LCPHeader);
        datagram->callback = NULL;
        datagram->param = NULL;
        datagram->type = 0x8864;
        datagram->flag = 0;
        datagram->queue = NULL;
        interface->out(interface, datagram);
    }

    OSRestoreInterrupts(enabled);
}

static inline void PPPInitializeRestartCount(PPPConf* conf) {
    conf->rxmit = 0;
    conf->configure = 10;
    conf->terminate = 2;
    conf->failure = 5;
    conf->id++;
}

static inline void PPPZeroRestartCount(PPPConf* conf) {
    conf->rxmit = 0;
    conf->configure = 0;
    conf->terminate = 0;
    conf->failure = 0;
}

static inline int SendConfigureRequest(PPPConf* conf) {
    if (0 < conf->configure) {
        conf->configure--;
        LCPOut(conf, 1, conf->id, conf->len, conf->data);
        return TRUE;
    }
    return FALSE;
}

static inline void SendConfigureAck(PPPConf* conf, LCPHeader* lcp) {
    conf->failure = 5;
    LCPOut(conf, 2, lcp->id, lcp->len - sizeof(LCPHeader), lcp + 1);
}

static inline void SendConfigureNak(PPPConf* conf, LCPHeader* lcp) {
    conf->failure--;
    LCPOut(conf, 3, lcp->id, lcp->len - sizeof(LCPHeader), lcp + 1);
}

static inline void SendConfigureReject(PPPConf* conf, LCPHeader* lcp) {
    LCPOut(conf, 4, lcp->id, lcp->len - sizeof(LCPHeader), lcp + 1);
}

static inline int SendTerminateRequest(PPPConf* conf) {
    if (0 < conf->terminate) {
        conf->terminate--;
        LCPOut(conf, 5, conf->id, 0, NULL);
        return TRUE;
    }
    return FALSE;
}

static inline void SendTerminateAck(PPPConf* conf) {
    LCPOut(conf, 6, conf->idTerminate, 0, NULL);
}

static inline void SendCodeReject(PPPConf* conf, LCPHeader* lcp) {
    conf->idReject++;
    LCPOut(conf, 7, conf->idReject, lcp->len, lcp);
}

static inline void SendProtocolReject(PPPConf* conf, LCPHeader* lcp) {
    conf->idReject++;
    LCPOut(conf, 8, conf->idReject, lcp->len, lcp);
}

static inline void SendEchoReply(PPPConf* conf, LCPHeader* lcp) {
    LCPOut(conf, 10, conf->idEcho, lcp->len - sizeof(LCPHeader), lcp + 1);
}

static void ReceiveConfigureRequest(PPPConf* conf, LCPHeader* lcp) {
    int rc;
    u8* data;

    data = (u8*)(lcp + 1);
    rc = conf->receiveConfigureRequest(conf, lcp);
    switch (rc) {
        case 0:
            switch (conf->state) {
                case PPP_STATE_CLOSED:
                    SendTerminateAck(conf);
                    break;
                case PPP_STATE_STOPPED:
                    PPPInitializeRestartCount(conf);
                    SendConfigureRequest(conf);
                    SendConfigureAck(conf, lcp);
                    conf->state = PPP_STATE_ACK_SENT;
                    break;
                case PPP_STATE_REQ_SENT:
                    SendConfigureAck(conf, lcp);
                    conf->state = PPP_STATE_ACK_SENT;
                    break;
                case PPP_STATE_ACK_RCVD:
                    SendConfigureAck(conf, lcp);
                    TLU(conf);
                    conf->state = PPP_STATE_OPENED;
                    break;
                case PPP_STATE_ACK_SENT:
                    SendConfigureAck(conf, lcp);
                    break;
                case PPP_STATE_OPENED:
                    TLD(conf);
                    SendConfigureRequest(conf);
                    SendConfigureAck(conf, lcp);
                    conf->state = PPP_STATE_ACK_SENT;
                    break;
            }
            break;
        case -1:
            switch (conf->state) {
                case PPP_STATE_CLOSED:
                    SendTerminateAck(conf);
                    break;
                case PPP_STATE_STOPPED:
                    PPPInitializeRestartCount(conf);
                    SendConfigureRequest(conf);
                    SendConfigureReject(conf, lcp);
                    conf->state = PPP_STATE_REQ_SENT;
                    break;
                case PPP_STATE_REQ_SENT:
                    SendConfigureReject(conf, lcp);
                    break;
                case PPP_STATE_ACK_RCVD:
                    SendConfigureReject(conf, lcp);
                    break;
                case PPP_STATE_ACK_SENT:
                    SendConfigureReject(conf, lcp);
                    conf->state = PPP_STATE_REQ_SENT;
                    break;
                case PPP_STATE_OPENED:
                    TLD(conf);
                    SendConfigureRequest(conf);
                    SendConfigureReject(conf, lcp);
                    conf->state = PPP_STATE_REQ_SENT;
                    break;
            }
            break;
        case -2:
            switch (conf->state) {
                case PPP_STATE_CLOSED:
                    SendTerminateAck(conf);
                    break;
                case PPP_STATE_STOPPED:
                    PPPInitializeRestartCount(conf);
                    SendConfigureRequest(conf);
                    SendConfigureNak(conf, lcp);
                    conf->state = PPP_STATE_REQ_SENT;
                    break;
                case PPP_STATE_REQ_SENT:
                    SendConfigureNak(conf, lcp);
                    break;
                case PPP_STATE_ACK_RCVD:
                    SendConfigureNak(conf, lcp);
                    break;
                case PPP_STATE_ACK_SENT:
                    SendConfigureNak(conf, lcp);
                    conf->state = PPP_STATE_REQ_SENT;
                    break;
                case PPP_STATE_OPENED:
                    TLD(conf);
                    SendConfigureRequest(conf);
                    SendConfigureNak(conf, lcp);
                    conf->state = PPP_STATE_REQ_SENT;
                    break;
            }
            break;
        case -3:
            return;
    }
}

static void ReceiveConfigureAck(PPPConf* conf, LCPHeader* lcp) {
    int rc;

    rc = conf->receiveConfigureAck(conf, lcp);
    if (rc) {
        switch (conf->state) {
            case PPP_STATE_CLOSED:
                SendTerminateAck(conf);
                break;
            case PPP_STATE_STOPPED:
                SendTerminateAck(conf);
                break;
            case PPP_STATE_REQ_SENT:
                PPPInitializeRestartCount(conf);
                conf->state = PPP_STATE_ACK_RCVD;
                break;
            case PPP_STATE_ACK_RCVD:
                SendConfigureRequest(conf);
                break;
            case PPP_STATE_ACK_SENT:
                PPPInitializeRestartCount(conf);
                TLU(conf);
                conf->state = PPP_STATE_OPENED;
                break;
            case PPP_STATE_OPENED:
                SendConfigureRequest(conf);
                conf->state = PPP_STATE_REQ_SENT;
                break;
        }
    }
}

static void ReceiveConfigureNak(PPPConf* conf, LCPHeader* lcp) {
    int rc;

    rc = conf->receiveConfigureNak(conf, lcp);
    if (rc) {
        switch (conf->state) {
            case PPP_STATE_CLOSED:
                SendTerminateAck(conf);
                break;
            case PPP_STATE_STOPPED:
                SendTerminateAck(conf);
                break;
            case PPP_STATE_REQ_SENT:
                PPPInitializeRestartCount(conf);
                SendConfigureRequest(conf);
                break;
            case PPP_STATE_ACK_RCVD:
                SendConfigureRequest(conf);
                break;
            case PPP_STATE_ACK_SENT:
                PPPInitializeRestartCount(conf);
                SendConfigureRequest(conf);
                break;
            case PPP_STATE_OPENED:
                TLD(conf);
                SendConfigureRequest(conf);
                conf->state = PPP_STATE_REQ_SENT;
                break;
        }
    }
}

static void ReceiveConfigureReject(PPPConf* conf, LCPHeader* lcp) {
    int rc;

    rc = conf->receiveConfigureReject(conf, lcp);
    if (rc) {
        switch (conf->state) {
            case PPP_STATE_CLOSED:
                SendTerminateAck(conf);
                break;
            case PPP_STATE_STOPPED:
                SendTerminateAck(conf);
                break;
            case PPP_STATE_REQ_SENT:
                PPPInitializeRestartCount(conf);
                SendConfigureRequest(conf);
                break;
            case PPP_STATE_ACK_RCVD:
                SendConfigureRequest(conf);
                break;
            case PPP_STATE_ACK_SENT:
                PPPInitializeRestartCount(conf);
                SendConfigureRequest(conf);
                break;
            case PPP_STATE_OPENED:
                TLD(conf);
                SendConfigureRequest(conf);
                conf->state = PPP_STATE_REQ_SENT;
                break;
        }
    }
}

static void ReceiveTerminateRequest(PPPConf* conf, LCPHeader* lcp) {
    conf->idTerminate = lcp->id;
    switch (conf->state) {
        case PPP_STATE_CLOSED:
            SendTerminateAck(conf);
            break;
        case PPP_STATE_STOPPED:
            SendTerminateAck(conf);
            break;
        case PPP_STATE_CLOSING:
            SendTerminateAck(conf);
            break;
        case PPP_STATE_STOPPING:
            SendTerminateAck(conf);
            break;
        case PPP_STATE_REQ_SENT:
            SendTerminateAck(conf);
            break;
        case PPP_STATE_ACK_RCVD:
            SendTerminateAck(conf);
            conf->state = PPP_STATE_REQ_SENT;
            break;
        case PPP_STATE_ACK_SENT:
            SendTerminateAck(conf);
            conf->state = PPP_STATE_REQ_SENT;
            break;
        case PPP_STATE_OPENED:
            TLD(conf);
            PPPZeroRestartCount(conf);
            SendTerminateAck(conf);
            conf->state = PPP_STATE_STOPPING;
            break;
    }
}

static void ReceiveTerminateAck(PPPConf* conf, LCPHeader* lcp) {
    switch (conf->state) {
        case PPP_STATE_CLOSING:
            TLF(conf);
            conf->state = PPP_STATE_CLOSED;
            break;
        case PPP_STATE_STOPPING:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_ACK_RCVD:
            conf->state = PPP_STATE_REQ_SENT;
            break;
        case PPP_STATE_OPENED:
            TLD(conf);
            SendConfigureRequest(conf);
            conf->state = PPP_STATE_REQ_SENT;
            break;
        case PPP_STATE_REQ_SENT:
            (void)0;
            break;
    }
}

static void ReceiveUnknownCode(PPPConf* conf, LCPHeader* lcp) {
    switch (conf->state) {
        case PPP_STATE_CLOSED:
            SendCodeReject(conf, lcp);
            break;
        case PPP_STATE_STOPPED:
            SendCodeReject(conf, lcp);
            break;
        case PPP_STATE_CLOSING:
            SendCodeReject(conf, lcp);
            break;
        case PPP_STATE_STOPPING:
            SendCodeReject(conf, lcp);
            break;
        case PPP_STATE_REQ_SENT:
            SendCodeReject(conf, lcp);
            break;
        case PPP_STATE_ACK_RCVD:
            SendCodeReject(conf, lcp);
            break;
        case PPP_STATE_ACK_SENT:
            SendCodeReject(conf, lcp);
            break;
        case PPP_STATE_OPENED:
            SendCodeReject(conf, lcp);
            break;
    }
}

static void ReceiveCodeReject(PPPConf* conf, LCPHeader* lcp) {
    int plus;

    switch (conf->state) {
        case PPP_STATE_CLOSED:
            TLF(conf);
            break;
        case PPP_STATE_STOPPED:
            TLF(conf);
            break;
        case PPP_STATE_CLOSING:
            TLF(conf);
            conf->state = PPP_STATE_CLOSED;
            break;
        case PPP_STATE_STOPPING:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_REQ_SENT:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_ACK_RCVD:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_ACK_SENT:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_OPENED:
            TLD(conf);
            PPPInitializeRestartCount(conf);
            conf->state = PPP_STATE_STOPPING;
            break;
    }
}

static void ReceiveProtocolReject(PPPConf* conf, LCPHeader* lcp) {
    int plus;

    switch (conf->state) {
        case PPP_STATE_CLOSED:
            TLF(conf);
            break;
        case PPP_STATE_STOPPED:
            TLF(conf);
            break;
        case PPP_STATE_CLOSING:
            TLF(conf);
            conf->state = PPP_STATE_CLOSED;
            break;
        case PPP_STATE_STOPPING:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_REQ_SENT:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_ACK_RCVD:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_ACK_SENT:
            TLF(conf);
            conf->state = PPP_STATE_STOPPED;
            break;
        case PPP_STATE_OPENED:
            TLD(conf);
            PPPInitializeRestartCount(conf);
            conf->state = PPP_STATE_STOPPING;
            break;
    }
}

static inline void ReceiveEchoRequest(PPPConf* conf, LCPHeader* lcp) {
    conf->idEcho = lcp->id;
    switch (conf->state) {
        case PPP_STATE_OPENED:
            SendEchoReply(conf, lcp);
            break;
    }
}

static void LCPIn(PPPConf* conf, LCPHeader* lcp, s32 len) {
    if (conf == NULL || len < 4 || len < lcp->len || lcp->len < sizeof(LCPHeader)) {
        return;
    }

    switch (lcp->code) {
        case 1:
            ReceiveConfigureRequest(conf, lcp);
            break;
        case 2:
            if (lcp->id == conf->id) {
                OSCancelAlarm(&conf->alarm);
                ReceiveConfigureAck(conf, lcp);
            }
            break;
        case 3:
            if (lcp->id == conf->id) {
                OSCancelAlarm(&conf->alarm);
                ReceiveConfigureNak(conf, lcp);
            }
            break;
        case 4:
            if (lcp->id == conf->id) {
                OSCancelAlarm(&conf->alarm);
                ReceiveConfigureReject(conf, lcp);
            }
            break;
        case 5:
            ReceiveTerminateRequest(conf, lcp);
            break;
        case 6:
            if (lcp->id == conf->id) {
                OSCancelAlarm(&conf->alarm);
                ReceiveTerminateAck(conf, lcp);
            }
            break;
        case 7:
            ReceiveCodeReject(conf, lcp);
            break;
        case 8:
            ReceiveProtocolReject(conf, lcp);
            break;
        case 9:
            ReceiveEchoRequest(conf, lcp);
            break;
        case 10:
        case 11:
            break;
        default:
            ReceiveUnknownCode(conf, lcp);
            break;
    }
}

void PPPIn(IPInterface* interface, u8* ppp, s32 len, u32 flag) {
    PPPConf* lcp;

    if (len < 2) {
        return;
    }

    switch (*(u16*)ppp) {
        case PPP_LCP:
            LCPIn((PPPConf*)interface->ppp.next, (LCPHeader*)(ppp + 2), len - 2);
            break;
        case PPP_IPCP:
            LCPIn((PPPConf*)interface->ppp.prev, (LCPHeader*)(ppp + 2), len - 2);
            break;
        case PPP_PAP:
            PAPIn(interface, (LCPHeader*)(ppp + 2), len - 2);
            break;
        case PPP_CHAP:
            CHAPIn(interface, (LCPHeader*)(ppp + 2), len - 2);
            break;
        case PPP_IP:
            IPIn(interface, (IPHeader*)(ppp + 2), len - 2, flag);
            break;
        default:
            lcp = (PPPConf*)interface->ppp.next;
            if (lcp->state == PPP_STATE_OPENED) {
                SendProtocolReject(lcp, (LCPHeader*)(ppp + 2));
            }
            break;
    }
}

void PPPOpen(PPPConf* conf) {
    switch (conf->state) {
        case PPP_STATE_INITIAL:
            TLS(conf);
            conf->state = PPP_STATE_STARTING;
            break;
        case PPP_STATE_STARTING:
            break;
        case PPP_STATE_CLOSED:
            PPPInitializeRestartCount(conf);
            SendConfigureRequest(conf);
            conf->state = PPP_STATE_REQ_SENT;
            break;
        case PPP_STATE_STOPPED:
            break;
        case PPP_STATE_CLOSING:
            conf->state = PPP_STATE_STOPPING;
            break;
        case PPP_STATE_STOPPING:
        case PPP_STATE_REQ_SENT:
        case PPP_STATE_ACK_RCVD:
        case PPP_STATE_ACK_SENT:
        case PPP_STATE_OPENED:
            break;
    }
}

void PPPUp(PPPConf* conf) {
    switch (conf->state) {
        case PPP_STATE_INITIAL:
            conf->state = PPP_STATE_CLOSED;
            break;
        case PPP_STATE_STARTING:
            PPPInitializeRestartCount(conf);
            SendConfigureRequest(conf);
            conf->state = PPP_STATE_REQ_SENT;
            break;
    }
}

void PPPDown(PPPConf* conf) {
    switch (conf->state) {
        case PPP_STATE_CLOSED:
            conf->state = PPP_STATE_INITIAL;
            break;
        case PPP_STATE_STOPPED:
            TLS(conf);
            conf->state = PPP_STATE_STARTING;
            break;
        case PPP_STATE_CLOSING:
            conf->state = PPP_STATE_INITIAL;
            break;
        case PPP_STATE_STOPPING:
            conf->state = PPP_STATE_STARTING;
            break;
        case PPP_STATE_REQ_SENT:
            conf->state = PPP_STATE_STARTING;
            break;
        case PPP_STATE_ACK_RCVD:
            conf->state = PPP_STATE_STARTING;
            break;
        case PPP_STATE_ACK_SENT:
            conf->state = PPP_STATE_STARTING;
            break;
        case PPP_STATE_OPENED:
            TLD(conf);
            conf->state = PPP_STATE_STARTING;
            break;
    }
}

void PPPClose(PPPConf* conf) {
    switch (conf->state) {
        case PPP_STATE_STARTING:
            TLF(conf);
            conf->state = PPP_STATE_INITIAL;
            break;
        case PPP_STATE_STOPPED:
            conf->state = PPP_STATE_CLOSED;
            break;
        case PPP_STATE_STOPPING:
            conf->state = PPP_STATE_CLOSING;
            break;
        case PPP_STATE_REQ_SENT:
            PPPInitializeRestartCount(conf);
            SendTerminateRequest(conf);
            conf->state = PPP_STATE_CLOSING;
            break;
        case PPP_STATE_ACK_RCVD:
            PPPInitializeRestartCount(conf);
            SendTerminateRequest(conf);
            conf->state = PPP_STATE_CLOSING;
            break;
        case PPP_STATE_ACK_SENT:
            PPPInitializeRestartCount(conf);
            SendTerminateRequest(conf);
            conf->state = PPP_STATE_CLOSING;
            break;
        case PPP_STATE_OPENED:
            TLD(conf);
            PPPInitializeRestartCount(conf);
            SendTerminateRequest(conf);
            conf->state = PPP_STATE_CLOSING;
            break;
    }
}

void PPPTimeout(OSAlarm* alarm, OSContext* context) {
    PPPConf* conf;

    conf = (PPPConf*)((u8*)alarm - offsetof(PPPConf, alarm));
    conf->rxmit++;
    switch (conf->state) {
        case PPP_STATE_CLOSING:
            if (!SendTerminateRequest(conf)) {
                TLF(conf);
                conf->state = PPP_STATE_CLOSED;
            }
            break;
        case PPP_STATE_STOPPING:
            if (!SendTerminateRequest(conf)) {
                TLF(conf);
                conf->state = PPP_STATE_STOPPED;
            }
            break;
        case PPP_STATE_REQ_SENT:
            if (!SendConfigureRequest(conf)) {
                TLF(conf);
                conf->state = PPP_STATE_STOPPED;
            }
            break;
        case PPP_STATE_ACK_RCVD:
            if (SendConfigureRequest(conf)) {
                conf->state = PPP_STATE_REQ_SENT;
            } else {
                TLF(conf);
                conf->state = PPP_STATE_STOPPED;
            }
            break;
        case PPP_STATE_ACK_SENT:
            if (!SendConfigureRequest(conf)) {
                TLF(conf);
                conf->state = PPP_STATE_STOPPED;
            }
            break;
    }
}

u16 PPPDeleteOpt(u8* data, u16 len, LCPOpt* opt) {
    u16 optlen;
    u8* next;

    optlen = opt->len;
    next = (u8*)opt + optlen;
    memmove(opt, next, data + len - next);
    return len - optlen;
}

u16 PPPInsertOpt(u8* data, u16 len, LCPOpt* at, LCPOpt* opt) {
    u8* to;

    to = (u8*)at + opt->len;
    memmove(to, at, data + len - (u8*)at);
    memmove(at, opt, opt->len);
    return len + opt->len;
}

int PPPInit(IPInterface* interface, PPPConf* lcp, PPPConf* ipcp, const char* peerId, const char* password) {
    if (!PPPInitLCP(lcp, interface, peerId, password)) {
        return FALSE;
    }
    PPPInitIPCP(ipcp, interface);
    lcp->upper = ipcp;
    ipcp->upper = NULL;
    interface->ppp.next = (IFQueue*)lcp;
    interface->ppp.prev = (IFQueue*)ipcp;
    return TRUE;
}
