/* CHAP (MD5) for the 2003 Dolphin SDK IP library (Kirby Air Ride): one static
 * control block; credentials come from the LCP PPPConf. */
#include <dolphin/ip.h>
#include <dolphin/private/ip.h>
#include <dolphin/md5.h>

#ifdef NULL
#undef NULL
#endif
#define NULL 0

typedef struct CHAPControl {
    s32 state; // 0x0
    u8 id; // 0x4
    MD5Context context; // 0x8
    IPInterface* interface; // 0x60
    u32 reserved; // 0x64
} CHAPControl;

static CHAPControl Control;

static void CHAPOut(IPInterface* interface, LCPHeader* chap) {
    BOOL enabled;
    IFDatagram* datagram;

    enabled = OSDisableInterrupts();

    datagram = (IFDatagram*)interface->alloc(interface, sizeof(IFDatagram) + sizeof(u16) + chap->len);
    if (datagram != NULL) {
        *(u16*)((u8*)datagram + sizeof(IFDatagram)) = 0xC223;
        memmove((u8*)datagram + sizeof(IFDatagram) + 2, chap, chap->len);
        datagram->nVec = 1;
        datagram->vec[0].data = (u8*)datagram + sizeof(IFDatagram);
        datagram->vec[0].len = chap->len + 2;
        datagram->callback = NULL;
        datagram->param = NULL;
        datagram->type = 0x8864;
        datagram->flag = 0;
        datagram->queue = NULL;
        interface->out(interface, datagram);
    }

    OSRestoreInterrupts(enabled);
}

void CHAPIn(IPInterface* interface, LCPHeader* chap, s32 len) {
    CHAPControl* ctrl;
    PPPConf* conf;
    u32 challengelen;
    s32 peerIdLen;
    s32 passwordLen;

    ctrl = &Control;
    conf = (PPPConf*)interface->ppp.next;
    if (len < 4 || len < chap->len || chap->len < 4) {
        return;
    }

    switch (chap->code) {
        case 1:
            ctrl->id = chap->id;
            ctrl->state = 1;
            challengelen = *((u8*)chap + 4);
            if (chap->len < sizeof(LCPHeader) + 1 + challengelen) {
                break;
            }
            peerIdLen = strlen(conf->peerId);
            passwordLen = strlen(conf->password);
            chap->code = 2;
            chap->len = sizeof(LCPHeader) + 1 + 16 + peerIdLen;
            *((u8*)chap + 4) = 16;
            MD5Init(&ctrl->context);
            MD5Update(&ctrl->context, &chap->id, 1);
            MD5Update(&ctrl->context, (u8*)conf->password, passwordLen);
            MD5Update(&ctrl->context, (u8*)chap + 5, challengelen);
            MD5Final((u8*)chap + 5, &ctrl->context);
            memmove((u8*)chap + 5 + 16, conf->peerId, peerIdLen);
            CHAPOut(interface, chap);
            break;
        case 3:
            if (ctrl->state && ctrl->id == chap->id) {
                PPPUp((PPPConf*)interface->ppp.prev);
            }
            break;
        case 4:
            if (ctrl->state && ctrl->id == chap->id) {
                IPSetConfigError(interface, -108);
                PPPClose((PPPConf*)interface->ppp.next);
            }
            break;
    }
}

void CHAPStart(IPInterface* interface) {
    CHAPControl* ctrl;

    ctrl = &Control;
    ctrl->interface = interface;
    ctrl->state = 0;
}
