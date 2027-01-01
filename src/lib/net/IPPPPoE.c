/* PPPoE for the 2003 Dolphin SDK IP library (Kirby Air Ride). */
#include <dolphin/ip.h>
#include <dolphin/private/ip.h>

#ifdef NULL
#undef NULL
#endif

#define NULL 0


static void TimeoutCallback(OSAlarm* alarm, OSContext*);

PPPConf __PPPConf[2]; // LCP, IPCP; size: 0x530

static PPPoEConf Conf = { 0, 0xFFFF, 0xFFFF }; // size: 0x628

static void OutPADT(IPInterface* interface, u8* mac, u16 session) {
    BOOL enabled;
    IFDatagram* datagram;
    PPPoEHeader* pppoe;
    PPPoEConf* conf;

    conf = &Conf;
    enabled = OSDisableInterrupts();
    datagram = interface->alloc(interface, sizeof(IFDatagram) + sizeof(PPPoEHeader));
    pppoe = (PPPoEHeader*)(datagram + 1);
    if (datagram) {
        pppoe->vertype = 0x11;
        pppoe->code = PPPoE_PADT;
        pppoe->session = session;
        pppoe->len = 0;
        datagram->nVec = 1;
        datagram->vec[0].data = pppoe;
        datagram->vec[0].len = sizeof(PPPoEHeader);
        datagram->callback = NULL;
        datagram->param = NULL;
        datagram->type = ETH_PPPoE_DISCOVERY;
        datagram->flag = 0;
        memmove(datagram->hwAddr, mac, 6);
        datagram->queue = NULL;
        conf->out(interface, datagram);
    }
    OSRestoreInterrupts(enabled);
}

static void PPPoEOut(IPInterface* interface, PPPoEConf* conf) {
    BOOL enabled;
    IFDatagram* datagram;
    PPPoEHeader* pppoe;

    enabled = OSDisableInterrupts();
    OSCancelAlarm(&conf->alarm);
    OSSetAlarm(&conf->alarm, OSSecondsToTicks((OSTime)3), TimeoutCallback);
    if (conf->code == PPPoE_PADT) {
        OutPADT(interface, conf->mac, conf->session);
    } else {
        datagram = interface->alloc(interface, sizeof(IFDatagram));
        pppoe = (PPPoEHeader*)conf->pppoe;
        pppoe->code = conf->code;
        pppoe->session = conf->session;
        pppoe->len = conf->len;
        if (datagram) {
            datagram->nVec = 1;
            datagram->vec[0].data = pppoe;
            datagram->vec[0].len = conf->len + sizeof(PPPoEHeader);
            datagram->callback = NULL;
            datagram->param = NULL;
            datagram->type = ETH_PPPoE_DISCOVERY;
            datagram->flag = 0;
            memmove(datagram->hwAddr, conf->mac, 6);
            datagram->queue = NULL;
            conf->out(interface, datagram);
        }
    }
    OSRestoreInterrupts(enabled);
}

static inline void PPPoEQuit(PPPoEConf* conf, u16 last) {
    OSCancelAlarm(&conf->alarm);
    conf->code = 0;
    conf->session = 0xFFFF;
    conf->last = last;
    if (last != 0xFFFF) {
        memmove(conf->lastmac, conf->mac, 6);
    }
    conf->interface->mtu = 1500;
}

static void TimeoutCallback(OSAlarm* alarm, OSContext*) {
    PPPoEConf* conf;

    conf = (PPPoEConf*)((u8*)alarm - offsetof(PPPoEConf, alarm));
    conf->rxmit++;
    if (conf->rxmit > 6) {
        IPSetConfigError(conf->interface, -0x67);
        PPPoEQuit(conf, 0xFFFF);
    } else {
        PPPoEOut(conf->interface, conf);
    }
}

// Range: 0x65C -> 0x7B0
static void Out(IPInterface* interface /* r25 */, IFDatagram* datagram /* r31 */) {
    // Local variables
    BOOL enabled; // r27
    PPPoEConf* conf; // r29
    PPPoEHeader* pppoe; // r30
    IFVec* vec; // r28
    IFVec* end; // r26

    // References
    // -> static struct PPPoEConf Conf;
    conf = &Conf;
    enabled = OSDisableInterrupts();
    if (datagram->type != ETH_IP || !IPIsLoopbackAddr(interface, datagram->dst)) {
        pppoe = (PPPoEHeader*)datagram->prefix;
        pppoe->vertype = 0x11;
        pppoe->code = conf->code;
        pppoe->session = conf->session;
        pppoe->len = 0;
        for (vec = datagram->vec, end = &datagram->vec[datagram->nVec]; vec < end; vec++) {
            pppoe->len += (u16)vec->len;
        }
        switch (datagram->type) {
            case ETH_IP:
                *(u16*)&datagram->prefix[sizeof(PPPoEHeader)] = 0x0021;
                pppoe->len += 2;
                datagram->prefixLen = 8;
                datagram->type = ETH_PPPoE_SESSION;
                break;
            case ETH_PPPoE_SESSION:
                datagram->prefixLen = 6;
                break;
            default:
                datagram->prefixLen = 0;
                break;
        }
        if (datagram->type == ETH_PPPoE_SESSION) {
            memmove(datagram->hwAddr, conf->mac, 6);
        }
    }
    conf->out(interface, datagram);
    OSRestoreInterrupts(enabled);
}

BOOL PPPoEOpen(IPInterface* interface, const char* peerId, const char* password) {
    PPPoEHeader* pppoe;
    PPPoETag* tag;
    PPPoEConf* conf;

    conf = &Conf;
    if (conf->session != 0xFFFF) {
        return FALSE;
    }
    interface = interface ? interface : &__IFDefault;
    if (!PPPInit(interface, &PPPLcpConf, &PPPIpcpConf, peerId, password)) {
        return FALSE;
    }
    PPPLcpConf.mru = 1492;
    conf->code = PPPoE_PADI;
    conf->len = sizeof(PPPoETag);
    conf->session = 0;
    memset(conf->mac, 0xFF, 6);
    OSCreateAlarm(&conf->alarm);
    conf->rxmit = 0;

    pppoe = (PPPoEHeader*)conf->pppoe;
    pppoe->vertype = 0x11;
    pppoe->code = conf->code;
    pppoe->session = conf->session;
    pppoe->len = conf->len;
    tag = (PPPoETag*)(pppoe + 1);
    tag->type = PPPoE_TAG_SERVICE_NAME;
    tag->len = 0;

    conf->interface = interface;
    conf->out = interface->out;
    interface->out = Out;
    PPPoEOut(interface, conf);
    return TRUE;
}

void PPPoETerminate(IPInterface* interface) {
    PPPoEConf* conf;
    PPPConf* lcp;

    conf = &Conf;
    interface = interface ? interface : &__IFDefault;
    lcp = (PPPConf*)interface->ppp.next;
    if (lcp && conf->session != 0xFFFF && conf->code == 0) {
        PPPClose(lcp);
        while (*(volatile int*)&lcp->state == PPP_STATE_CLOSING) {
        }
        PPPDown(lcp);
        conf->rxmit = 0;
        conf->code = PPPoE_PADT;
        PPPoEOut(interface, conf);
    }
    if (interface->out == Out) {
        interface->out = conf->out;
    }
}

// Range: 0x998 -> 0xB10
static s32 ParseTags(PPPoEConf* conf /* r28 */, PPPoEHeader* pppoe /* r25 */) {
    // Local variables
    int result; // r30
    PPPoETag* tag; // r31
    BOOL cookie; // r27
    BOOL acname; // r26
    u16 confLen; // r29

    result = 0;
    acname = cookie = FALSE;
    confLen = conf->len;
    for (tag = (PPPoETag*)(pppoe + 1); (u8*)tag < (u8*)pppoe + pppoe->len && tag->type != PPPoE_TAG_END_OF_LIST;
         tag = (PPPoETag*)((u8*)tag + (tag->len + sizeof(PPPoETag)))) {
        switch (tag->type) {
            case PPPoE_TAG_END_OF_LIST:
            case PPPoE_TAG_SERVICE_NAME:
            case PPPoE_TAG_HOST_UNIQ:
            case PPPoE_TAG_VENDOR_SPECIFIC:
            case PPPoE_TAG_RELAY_SESSION_ID:
                break;
            case PPPoE_TAG_AC_NAME:
                if (!acname && conf->code == PPPoE_PADI) {
                    acname = TRUE;
                    memmove(conf->pppoe + sizeof(PPPoEHeader) + confLen, tag, tag->len + sizeof(PPPoETag));
                    confLen += tag->len + sizeof(PPPoETag);
                }
                break;
            case PPPoE_TAG_AC_COOKIE:
                if (!cookie && conf->code == PPPoE_PADI) {
                    cookie = TRUE;
                    memmove(conf->pppoe + sizeof(PPPoEHeader) + confLen, tag, tag->len + sizeof(PPPoETag));
                    confLen += tag->len + sizeof(PPPoETag);
                }
                break;
            case PPPoE_TAG_SERVICE_NAME_ERROR:
                result = -0x68;
                break;
            case PPPoE_TAG_AC_SYSTEM_ERROR:
                result = -0x69;
                break;
            case PPPoE_TAG_GENERIC_ERROR:
                result = -0x6A;
                break;
        }
    }
    if (result == 0) {
        conf->len = confLen;
    }
    return result;
}

void PPPoEIn(IPInterface* interface, ETHHeader* eh, s32 len, u32 flag) {
    PPPoEConf* conf;
    PPPoEHeader* pppoe;
    s32 result;

    conf = &Conf;
    pppoe = (PPPoEHeader*)(eh + 1);
    if (len < 20 || len < pppoe->len + 20) {
        return;
    }
    if (pppoe->vertype != 0x11) {
        return;
    }

    switch (eh->type) {
        case ETH_PPPoE_DISCOVERY:
            switch (pppoe->code) {
                case PPPoE_PADO:
                    if (conf->code == PPPoE_PADI && pppoe->session == 0) {
                        result = ParseTags(conf, pppoe);
                        if (result == 0) {
                            conf->code = PPPoE_PADR;
                            memmove(conf->mac, eh->src, 6);
                            PPPoEOut(interface, conf);
                        } else {
                            IPSetConfigError(conf->interface, result);
                            PPPoEQuit(conf, 0xFFFF);
                        }
                    }
                    break;
                case PPPoE_PADS:
                    if (conf->code == PPPoE_PADR && memcmp(conf->mac, eh->src, 6) == 0) {
                        result = ParseTags(conf, pppoe);
                        if (result == 0 && pppoe->session != 0xFFFF) {
                            conf->code = 0;
                            conf->session = pppoe->session;
                            OSCancelAlarm(&conf->alarm);
                            PPPOpen((PPPConf*)interface->ppp.next);
                            PPPUp((PPPConf*)interface->ppp.next);
                        } else {
                            IPSetConfigError(conf->interface, result);
                            PPPoEQuit(conf, 0xFFFF);
                        }
                    }
                    break;
                case PPPoE_PADT:
                    if (pppoe->session == 0xFFFF) {
                        break;
                    }
                    if (pppoe->session == conf->session && memcmp(conf->mac, eh->src, 6) == 0) {
                        if (conf->code == PPPoE_PADT) {
                            PPPoEQuit(conf, 0xFFFF);
                            break;
                        }
                        if (conf->code == 0) {
                            PPPDown((PPPConf*)interface->ppp.next);
                            PPPoETerminate(interface);
                            IPSetConfigError(conf->interface, -0x6E);
                            PPPoEQuit(conf, conf->session);
                            break;
                        }
                    }
                    if (pppoe->session == conf->last && memcmp(conf->lastmac, eh->src, 6) == 0) {
                        OutPADT(interface, eh->src, pppoe->session);
                    }
                    break;
            }
            break;
        case ETH_PPPoE_SESSION:
            if (pppoe->session != 0xFFFF && conf->code == 0 && pppoe->code == 0 && memcmp(conf->mac, eh->src, 6) == 0 &&
                pppoe->session == conf->session) {
                PPPIn(interface, (u8*)(pppoe + 1), pppoe->len, flag);
            }
            break;
    }
}

