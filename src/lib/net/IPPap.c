/* PAP for the 2003 Dolphin SDK IP library (Kirby Air Ride): one static control
 * block, no PPPConf; credentials come from the LCP PPPConf. */
#include <dolphin/ip.h>
#include <dolphin/private/ip.h>

#ifdef NULL
#undef NULL
#endif
#define NULL 0

typedef struct PAPControl {
    u8 id; // 0x0
    OSAlarm alarm; // 0x8
    s32 count; // 0x30
    IPInterface* interface; // 0x34
} PAPControl;

static PAPControl Control;


static void PAPOut(IPInterface* interface, PAPControl* ctrl);

static void TimeoutHandler(OSAlarm* alarm, OSContext* context) {
    PAPControl* ctrl;

    ctrl = (PAPControl*)((u8*)alarm - 8);
    if (++ctrl->count < 5) {
        PAPOut(ctrl->interface, ctrl);
    } else {
        PPPClose((PPPConf*)ctrl->interface->ppp.next);
    }
}

static void PAPOut(IPInterface* interface, PAPControl* ctrl) {
    BOOL enabled;
    PPPConf* conf;
    s32 peerIdLen;
    s32 passwordLen;
    s32 len;
    IFDatagram* datagram;
    LCPHeader* pap;
    u8* p;

    conf = (PPPConf*)interface->ppp.next;
    enabled = OSDisableInterrupts();
    peerIdLen = strlen(conf->peerId);
    passwordLen = strlen(conf->password);
    len = peerIdLen + 1 + passwordLen + 1;
    OSCancelAlarm(&ctrl->alarm);
    OSSetAlarm(&ctrl->alarm, OSSecondsToTicks((OSTime)(3 << ctrl->count)), TimeoutHandler);
    datagram = (IFDatagram*)interface->alloc(interface, sizeof(IFDatagram) + sizeof(u16) + sizeof(LCPHeader) + len);
    if (datagram != NULL) {
        *(u16*)((u8*)datagram + sizeof(IFDatagram)) = PPP_PAP;
        pap = (LCPHeader*)((u8*)datagram + sizeof(IFDatagram) + sizeof(u16));
        pap->code = 1;
        pap->id = ctrl->id;
        pap->len = len + 4;
        p = (u8*)datagram + sizeof(IFDatagram) + sizeof(u16) + sizeof(LCPHeader);
        *p++ = peerIdLen;
        memmove(p, conf->peerId, peerIdLen);
        p += peerIdLen;
        *p++ = passwordLen;
        memmove(p, conf->password, passwordLen);
        datagram->nVec = 1;
        datagram->vec[0].data = (u8*)datagram + sizeof(IFDatagram);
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

void PAPIn(IPInterface* interface, LCPHeader* pap, s32 len) {
    PAPControl* ctrl;

    ctrl = &Control;
    if (len < 4 || len < pap->len || pap->len < 4) {
        return;
    }
    if (pap->id != ctrl->id) {
        return;
    }
    switch (pap->code) {
        case 2:
            OSCancelAlarm(&ctrl->alarm);
            PPPUp((PPPConf*)interface->ppp.prev);
            break;
        case 3:
            IPSetConfigError(NULL, -108);
            OSCancelAlarm(&ctrl->alarm);
            PPPClose((PPPConf*)interface->ppp.next);
            break;
    }
}

void PAPStart(IPInterface* interface) {
    PAPControl* ctrl;

    ctrl = &Control;
    ctrl->interface = interface;
    OSCancelAlarm(&ctrl->alarm);
    ctrl->id++;
    ctrl->count = 0;
    PAPOut(interface, ctrl);
}
