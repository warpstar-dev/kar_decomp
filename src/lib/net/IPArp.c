#include <dolphin/ip/IPArp.h>
#include <dolphin/private/ip.h>
#include <macros.h>
#include "dolphin/os.h"

/* ARP layer of the SDK "ip" stack (KAR's 2003 revision).
 * Body source: the dolsocketlibrary reconstruction (refs/dolsocketlibrary/
 * src/ip/IPArp.c), minus the debug asserts (KAR compiles with DEBUG off).
 * Two things are load-bearing for byte-exactness and easy to lose:
 *   - Lookup() must be `inline`, not `static`: mwcc otherwise emits a dead
 *     out-of-line copy and .text grows by 0x7C.
 *   - DiscardPendingPackets() must keep its (compiled-out) ASSERTLINEs; without
 *     them mwcc auto-inlines it into its 4 callers. */

static u8 HwBroadcastAddr[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static IFQueue Up;
static IFQueue Free;
static ARPCache Cache[64];
u8 lbl_805B8B18[0x40]; /* no reader found */
static void ARPCancel(ARPCache* cache);

#ifdef NULL
#undef NULL
#endif

#define NULL 0
#define ARP_CACHE_SIZE 64

// Range: 0x47C -> 0x560
static void DiscardPendingPackets(ARPCache* cache , s32 result) {
    IPInterface* interface;
    IFDatagram* datagram;

    interface = cache->interface;
    while (cache->queue.next) {
        IFQueueDequeueHead(IFDatagram*, &cache->queue, datagram);
        /* ASSERTLINEs are compiled out (DEBUG off) but must stay: without them
         * mwcc auto-inlines this function into its 4 callers and .text grows. */
        ASSERTLINE(239, datagram->queue == &cache->queue);
        ASSERTLINE(240, datagram->interface == interface);
        datagram->interface = NULL;
        datagram->queue = NULL;
        if (datagram->callback) {
            datagram->callback(datagram->param, result);
        }
    }

    (void)0;
}

// Range: 0x560 -> 0x6B8
static void Revalidate(ARPCache* cache) {
    IPInterface* interface;

    switch (cache->state) {
        case 0:
        default:
            break;
        case ARP_CACHE_RESOLVED:
            cache->state = ARP_CACHE_POLLING;
            cache->rxmit = 1;
        // fallthrough
        case 1:
        case ARP_CACHE_POLLING:
            interface = cache->interface;
            ARPCancel(cache);
            if (cache->rxmit < 32) {
                cache->rxmit <<= 1;
                ARPOut(interface, 1, cache->prAddr, cache->state == ARP_CACHE_POLLING ? cache->hwAddr : NULL, IPEQ(interface->addr, IPAddrAny) ? interface->alias : interface->addr, cache);
            } else {
                IPRecoverGateway(cache->prAddr);
                IFQueueDequeueEntry(ARPCache*, &Up, cache);
                OSCancelAlarm(&cache->alarm);
                cache->state = 0;
                IFQueueEnqueueHead(ARPCache*, &Free, cache);
                DiscardPendingPackets(cache, -2);
            }
            break;
    }
}

// // Range: 0x6B8 -> 0x6F0
static void TimeoutCallback(OSAlarm* alarm , OSContext* context) {
    ARPCache* cache;

    cache = (ARPCache*)((u8*)alarm - offsetof(ARPCache, alarm));
    Revalidate(cache);
}

// // Range: 0x6F0 -> 0x7CC
static void SendCallback(ARPCache* cache) {
    switch (cache->state) {
        case 1:
        case ARP_CACHE_POLLING:
            OSCancelAlarm(&cache->alarm);
            OSSetAlarm(&cache->alarm, OSSecondsToTicks((OSTime)cache->rxmit), TimeoutCallback);
            break;
    }
}

// // Range: 0x7CC -> 0x878
void ARPInit(void) {
    ARPCache* ent;

    memset(Cache, 0, ARP_CACHE_SIZE * sizeof(ARPCache));
    IFQueueInit(&Up);
    IFQueueInit(&Free);
    for (ent = &Cache[0]; ent < &Cache[ARP_CACHE_SIZE]; ent++) {
        OSCreateAlarm(&ent->alarm);
        IFQueueEnqueueTail(ARPCache*, &Free, ent);
    }
}

// // Range: 0x878 -> 0x8F8
inline ARPCache* Lookup(u8* prAddr) {
    ARPCache* ent;
    ARPCache* next;

    IFQueueIterator(ARPCache*, &Up, ent, next) {
        if (IPEQ(ent->prAddr, prAddr)) {
            if (ent->state == ARP_CACHE_RESOLVED || ent->state == ARP_CACHE_POLLING) {
                return ent;
            }
        }
    }

    return NULL;
}

// // Range: 0x8F8 -> 0xA68
s32 ARPLookup(IPInterface* interface , u8* prAddr , u8* hwAddr) {
    ARPCache* ent;

    if (IP_CLASSD(prAddr)) {
        hwAddr[0] = 1;
        hwAddr[1] = 0;
        hwAddr[2] = 94;
        hwAddr[3] = prAddr[1] & 0x7F;
        hwAddr[4] = prAddr[2];
        hwAddr[5] = prAddr[3];
        return ARP_MULTICAST;
    }

    if (IPIsBroadcastAddr(interface, prAddr)) {
        memset(hwAddr, 0xFF, 6);
        return ARP_BROADCAST;
    }

    if (IPIsLoopbackAddr(interface, prAddr)) {
        memmove(hwAddr, interface->mac, 6);
        return ARP_LOOPBACK;
    }

    ent = Lookup(prAddr);
    if (ent) {
        if (Up.next != &ent->link) {
            IFQueueDequeueEntry(ARPCache*, &Up, ent);
            IFQueueEnqueueHead(ARPCache*, &Up, ent);
        }

        memmove(hwAddr, ent->hwAddr, 6);
        return ARP_FOUND;
    }

    return ARP_NOTFOUND;
}

// // Range: 0xA68 -> 0xAAC
void ARPRevalidate(u8* prAddr) {
    ARPCache* ent;

    ent = Lookup(prAddr);
    if (ent) {
        Revalidate(ent);
    }
}

// // Range: 0xAAC -> 0xC60
static ARPCache* ARPAlloc(u8* prAddr , BOOL alloc) {
    ARPCache* ent;
    ARPCache* next;
    ARPCache* free;

    IFQueueIterator(ARPCache*, &Up, ent, next) {
        if (IPEQ(ent->prAddr, prAddr)) {
            return ent;
        }
    }

    if (!alloc) {
        return NULL;
    }

    if (Free.next != NULL) {
        IFQueueDequeueHead(ARPCache*, &Free, free);
    } else {
        IFQueueDequeueTail(ARPCache*, &Up, free);
        ARPCancel(free);
        OSCancelAlarm(&free->alarm);
        if (free->state == 1) {
            DiscardPendingPackets(free, -7);
        }
    }

    memset(free, 0, sizeof(ARPCache));
    IFQueueInit(&free->queue);
    OSCreateAlarm(&free->alarm);
    free->rxmit = 1;
    memmove(free->prAddr, prAddr, sizeof(free->prAddr));
    IFQueueEnqueueHead(ARPCache*, &Up, free);
    return free;
}

// // Range: 0xD40 -> 0xF5C
void ARPHold(IPInterface* interface , struct IFDatagram * datagram) {
    ARPCache* free;
    int state;
    void (* callback)(void *, long);
    void* param;
    int discard;
    s32 nVec;
    IFVec va[4];
    IFVec* vec;

    callback = datagram->callback;
    param = datagram->param;
    datagram->interface = NULL;
    datagram->queue = NULL;
    free = ARPAlloc(datagram->dst, TRUE);
    state = free->state;
    free->state = 1;
    free->interface = interface;
    nVec = datagram->nVec;
    memmove(va, datagram->vec, nVec * sizeof(IFVec));

    discard = 0;
    while (nVec-- > 0) {
        vec = &va[nVec];
        discard |= interface->free(interface, vec->data, vec->len);
    }

    discard |= interface->free(interface, datagram, sizeof(IFDatagram) + (datagram->nVec > 1 ? (datagram->nVec - 1) * sizeof(IFVec) : 0));

    if (discard == 0) {
        datagram->interface = interface;
        datagram->queue = &free->queue;
        IFQueueEnqueueTail(IFDatagram*, &free->queue, datagram);
    } else {
        if (callback) {
            (*callback)(param, -7);
        }
    }

    if (state == 0) {
        ARPOut(interface, 1, free->prAddr, NULL, IPEQ(interface->addr, IPAddrAny) ? interface->alias : interface->addr, free);
    }
}

// // Range: 0xF5C -> 0x11A4
static void ARPUpdate(IPInterface* interface , ARPHeader* arp) {
    ARPCache* cache;
    int state;
    u8* src;
    IFDatagram* datagram;

    src = ARPHeader2PrAddr(arp);
    if (IP_CLASSD(src) || IP_CLASSE(src) || IPEQ(src, IPAddrAny) || IPIsBroadcastAddr(interface, src)) {
        return;
    }

    cache = ARPAlloc(src, IPEQ(ARPHeader2Addr(arp), interface->addr) || IPEQ(ARPHeader2Addr(arp), interface->alias));
    if (cache != NULL) {
        ARPCancel(cache);
        OSCancelAlarm(&cache->alarm);
        cache->rxmit = 1200;
        OSSetAlarm(&cache->alarm, OSSecondsToTicks((OSTime)cache->rxmit), TimeoutCallback);
        state = cache->state;
        cache->state = ARP_CACHE_RESOLVED;
        memmove(cache->hwAddr, ARPHeader2MACAddr(arp), 6);
        if (cache->interface != interface) {
            DiscardPendingPackets(cache, -2);
            cache->interface = interface;
        }

        if (state == 1) {
            while (cache->queue.next) {
                IFQueueDequeueHead(IFDatagram*, &cache->queue, datagram);
                datagram->queue = NULL;
                interface->out(interface, datagram);
            }
        }
    }
}

// // Range: 0x11A4 -> 0x13C0
void ARPOut(IPInterface* interface , u16 opCode , const u8* dstPrAddr , const u8* dstHwAddr , const u8* srcPrAddr , ARPCache* cache) {
    BOOL enabled;
    IFDatagram* datagram;
    ARPHeader* arp;

    enabled = OSDisableInterrupts();
    if (interface->out != ETHOut) {
        OSRestoreInterrupts(enabled);
        return;
    }

    if (cache != NULL) {
        datagram = &cache->datagram;
        arp = (ARPHeader*)cache->arp;
    } else {
        datagram = (IFDatagram*)interface->alloc(interface, sizeof(IFDatagram) + sizeof(cache->arp));
        arp = (ARPHeader*)((s32)datagram + sizeof(IFDatagram));
    }

    if (datagram != NULL) {
        arp->hwType = 1;
        arp->prType = ETH_IP;
        arp->hwAddrLen = 6;
        arp->prAddrLen = 4;
        arp->opCode = opCode;
        memmove(ARPHeader2Addr(arp), dstPrAddr, 4);

        if (dstHwAddr) {
            memmove(ArpHeader2HwAddr(arp), dstHwAddr, 6);
        } else {
            memset(ArpHeader2HwAddr(arp), 0, 6);
        }

        memmove(ARPHeader2PrAddr(arp), srcPrAddr, 4);
        memmove(ARPHeader2MACAddr(arp), interface->mac, 6);
        /* IFInitDatagram(datagram, ETH_IP | 6, 1) */
        datagram->nVec = 1;
        datagram->vec[0].data = arp;
        datagram->vec[0].len = sizeof(cache->arp);
        datagram->callback = cache ? (void (*)(void *, s32))SendCallback : NULL;
        datagram->param = cache;
        datagram->type = ETH_IP | 6;
        datagram->flag = 0;

        if (dstHwAddr && (srcPrAddr[0] != 169 || srcPrAddr[1] != 254)) {
            memmove(datagram->hwAddr, dstHwAddr, 6);
        } else {
            memmove(datagram->hwAddr, HwBroadcastAddr, 6);
        }

        datagram->queue = NULL;
        interface->out(interface, datagram);
    }

    OSRestoreInterrupts(enabled);
}

// // Range: 0x13C0 -> 0x1410
static void ARPCancel(ARPCache* cache) {
    IFDatagram* datagram;
    IPInterface* interface;

    datagram = &cache->datagram;
    interface = datagram->interface;
    if (interface != NULL) {
        interface->cancel(interface, datagram);
    }
}

// // Range: 0x1410 -> 0x1498
static void GratuitousCallback(OSAlarm* alarm , OSContext* context) {
    IPInterface* interface;

    interface = (IPInterface*)((u8*)alarm - offsetof(IPInterface, gratuitousAlarm));
    if (IPNEQ(interface->addr, IPAddrAny)) {
        ARPOut(interface, 1, interface->addr, NULL, interface->addr, NULL);
    }

    if (IPNEQ(interface->alias, IPAddrAny)) {
        ARPOut(interface, 1, interface->alias, NULL, interface->alias, NULL);
    }
}

// // Range: 0x1498 -> 0x1544
void ARPGratuitous(IPInterface* interface) {
    OSCancelAlarm(&interface->gratuitousAlarm);
    OSSetAlarm(&interface->gratuitousAlarm, OSSecondsToTicks(3), GratuitousCallback);

    if (IPNEQ(interface->addr, IPAddrAny)) {
        ARPOut(interface, 1, interface->addr, NULL, interface->addr, NULL);
    }

    if (IPNEQ(interface->alias, IPAddrAny)) {
        ARPOut(interface, 1, interface->alias, NULL, interface->alias, NULL);
    }
}

// // Range: 0x1544 -> 0x1584
inline void ARPProbe(IPInterface* interface /* r1+0x8 */, u8* prAddr /* r1+0xC */) {

    ARPOut(interface, 1, prAddr, NULL, IPAddrAny, NULL);
    // References
    // -> unsigned char IPAddrAny[4];
}

// // Range: 0x1584 -> 0x1614
static void ClaimHandler(OSAlarm* alarm , OSContext* context) {
    IPInterfaceConf* conf;
    IPInterface* interface;

    conf = (IPInterfaceConf*)((u8*)alarm - offsetof(IPInterfaceConf, alarm));
    interface = conf->interface;

    conf->count++;
    if (conf->count <= 4) {
        /* ARPProbe(interface, conf->addr) */
        ARPOut(interface, 1, conf->addr, NULL, IPAddrAny, NULL);
        OSSetAlarm(&conf->alarm, OSSecondsToTicks(2), ClaimHandler);
    } else {
        conf->callback(conf, 0);
    }
}

// // Range: 0x1614 -> 0x17CC
void ARPClaim(IPInterface* interface , IPInterfaceConf* conf) {
    BOOL enabled;
    OSTime wait;
    OSTick r;

    enabled = OSDisableInterrupts();

    if (IPNEQ(conf->addr, IPAddrAny)) {
        if (conf->interface == NULL) {
            conf->interface = interface;
            IFQueueEnqueueTail(IPInterfaceConf*, &interface->queue, conf);
        }

        OSCancelAlarm(&conf->alarm);
        conf->count = 0;
        wait = OSMillisecondsToTicks(1200);
        r = OSGetTick();
        r %= OSMillisecondsToTicks(1600);
        wait = (wait + r) - OSMillisecondsToTicks(800);
        OSSetAlarm(&conf->alarm, wait, ClaimHandler);
    } else if (conf->interface == interface) {
        OSCancelAlarm(&conf->alarm);
        IFQueueDequeueEntry(IPInterfaceConf*, &interface->queue, conf);
        conf->interface = NULL;
    }

    OSRestoreInterrupts(enabled);
}

// // Range: 0x17CC -> 0x1978
static BOOL DetectCollision(IPInterface* interface , ARPHeader* arp) {
    IPInterfaceConf* conf;
    IPInterfaceConf* next;

    IFQueueIterator(IPInterfaceConf*, &interface->queue, conf, next) {
        if (
            IPNEQ(IPAddrAny, conf->addr) && (IPEQ(ARPHeader2PrAddr(arp), conf->addr) && memcmp(ARPHeader2MACAddr(arp), interface->mac, 6) != 0 ||
            (IPEQ(ARPHeader2Addr(arp), conf->addr) && IPEQ(ARPHeader2PrAddr(arp), IPAddrAny)))
        ) {
            OSCancelAlarm(&conf->alarm);

            if (conf->callback) {
                conf->callback(conf, -111);
            }
        }
    }

    if (IPNEQ(IPAddrAny, interface->addr) && IPEQ(ARPHeader2PrAddr(arp), interface->addr) && memcmp(ARPHeader2MACAddr(arp), interface->mac, 6) != 0) {
        IPSetConfigError(interface, -111);
        return TRUE;
    } else if (IPNEQ(IPAddrAny, interface->alias) && IPEQ(ARPHeader2PrAddr(arp), interface->alias) && memcmp(ARPHeader2MACAddr(arp), interface->mac, 6) != 0) {
        IPAutoConfig();
        return TRUE;
    }

    return FALSE;
}

// // Range: 0x1978 -> 0x1AEC
void ARPIn(IPInterface* interface , ETHHeader* eh , s32 len , u32) {
    ARPHeader* arp;

    arp = (ARPHeader*)(eh+1);
    if (interface->out != ETHOut || len < 22 || len < (2 * (arp->hwAddrLen + arp->prAddrLen) + 22)) {
        return;
    }

    if (arp->hwType != 1 || arp->prType != ETH_IP || arp->hwAddrLen != 6 || arp->prAddrLen != 4) {
        return;
    }

    DetectCollision(interface, arp);
    ARPUpdate(interface, arp);

    if (IPEQ(ARPHeader2Addr(arp), IPAddrAny) ||
        ((IPNEQ(ARPHeader2Addr(arp), interface->addr) && IPNEQ(ARPHeader2Addr(arp), interface->alias)))) {
        return;
    }

    if (arp->opCode == 1) {
        ARPOut(interface, 2, ARPHeader2PrAddr(arp), ARPHeader2MACAddr(arp), ARPHeader2Addr(arp), NULL);
    }
}

// // Range: 0x1AEC -> 0x1BAC
void ARPRefresh(void) {
    ARPCache* cache;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    while (Up.next) {
        IFQueueDequeueHead(ARPCache*, &Up, cache);
        ARPCancel(cache);
        OSCancelAlarm(&cache->alarm);
        cache->state = 0;
        IFQueueEnqueueHead(ARPCache*, &Free, cache);
        DiscardPendingPackets(cache, 0);
    }

    OSRestoreInterrupts(enabled);
}
