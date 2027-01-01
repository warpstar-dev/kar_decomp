#include <string.h>

#include <dolphin/eth/eth.h>
#include <dolphin/exi.h>
#include <dolphin/hw_regs.h>
#include <dolphin/os.h>

#ifndef EXI_ETHER
#define EXI_ETHER 0x04020200
#endif

#ifdef DEBUG
#define ETH_VERSION_STR "<< Dolphin SDK - ETH\tdebug build: Jun  4 2003 12:03:45 (0x2301) >>"
#else
#define ETH_VERSION_STR "<< Dolphin SDK - ETH\trelease build: Jun  4 2003 12:03:45 (0x2301) >>"
#endif

/* The pooled version string as an object of its own; the pointer to it
 * lives in .sdata. */
__declspec(section ".data") char String__Dolphin_SDK_ETH_release_build_Jun_4_2003_12_03_45_0x2301[0x45] = ETH_VERSION_STR;
const char* __ETHVersion = String__Dolphin_SDK_ETH_release_build_Jun_4_2003_12_03_45_0x2301;

/* KAR links the older (Jun 2003) ETH library: no deferred lock/update
 * machinery, callers spin on EXILock() and release with EXIUnlock(). */
static u8 broadcastheader[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static u8 private_macaddr[6];
static u8 __revid = 0;
static u16 __devid = 0xD107;
static u8 __acstart = 0x4E;
static BOOL __ETHRegisterVersion = TRUE;
static OSThreadQueue threadQ;
static BOOL __sendbusy = FALSE;
static ETHStat ethstat;
static u16* protoarray = NULL;
static s32 protonum = 0;
static void* (*recvcallback0)(u16, s32, u8) = NULL;
static void (*recvcallback1)(u8*, s32) = NULL;
static void (*__sendcallback)(u8) = NULL;
static BOOL __recvpriorityflag = FALSE;
static u8* __sendadr = NULL;
static s32 __sendlen = 0;
static s32 __senddmalen = 0;
static s32 __sendimmlen = 0;

typedef struct Descriptor {
    u8 nextpacketL;
    u8 packetlengthL : 4;
    u8 nextpacketH : 4;
    u8 packetLengthH;
    u8 status;
} Descriptor;

typedef struct Descriptor2 {
    u16 nextpacket;
    u16 packetlength;
    u8 status;
} Descriptor2;

static volatile Descriptor2 d1;
static u8 tmppool0[1536] ATTRIBUTE_ALIGN(32);
static u8 tmppool1[1536] ATTRIBUTE_ALIGN(32);
static u32 recvlen0 = 0;
static u32 recvlen1 = 0;
static Descriptor2 d2;

static u8* recvaddr = NULL;
static u16 rwp = 0;
static u16 rrp = 0;
OSTime __ETHInterruptTime;

static void recvsub1(void);

static void sendsub0(s32 chan, OSContext* context);
static void sendsub1(s32 chan, OSContext* context);

static void readbuffer0(u16 cmd);
static void readbuffer1(s32 chan, OSContext* context);
static void readbuffersub(s32 chan, OSContext* context);

static void unlockcallback(s32 chan, OSContext* context) {
    OSWakeupThread(&threadQ);
}

static inline u16 swap16(u16 val) {
    u16 ret = __lhbrx(&val, 0);
    return ret;
}

static inline u8 higher(u16 val) {
    return (val >> 8) & 0xff;
}

static inline u8 lower(u16 val) {
    return val & 0xff;
}

static inline void waitexilock(void) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    while (TRUE) {
        if (EXILock(0, 2, &unlockcallback) == TRUE) {
            OSRestoreInterrupts(enabled);
            return;
        }

        OSSleepThread(&threadQ);
        OSRestoreInterrupts(enabled);
    }
}

static inline void unlock(void) {
    EXIUnlock(0);
}

static inline void waitmicro(s32 usec) {
    OSTick start;
    OSTick interval;

    start = OSGetTick();
    interval = OSMicrosecondsToTicks(usec);

    while (TRUE) {
        if (OSGetTick() - start >= interval) {
            break;
        }
    }
}

static inline u8 readEXIcmd(u8 cmd) {
    u16 ethcmd;
    u8 rdata;

    ethcmd = 0x0000 | (cmd << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &rdata, sizeof(rdata), EXI_READ, NULL);
    EXISync(0);
    EXIDeselect(0);
    return rdata;
}

static inline u8 readEXIcmdWait200Micro(u8 cmd) {
    u16 ethcmd;
    u8 rdata;

    ethcmd = 0x0000 | (cmd << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &rdata, sizeof(rdata), EXI_READ, NULL);
    EXISync(0);
    waitmicro(200);
    EXIDeselect(0);
    return rdata;
}

static inline void writeEXIcmd(u8 cmd, u8 imr) {
    BOOL ret;
    u16 ethcmd;

    ethcmd = 0x4000 | (cmd << 8);
    ret = EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &imr, sizeof(imr), EXI_WRITE, NULL);
    EXISync(0);
    EXIDeselect(0);
}

static inline void readEXIcmdLong(u8 cmd, void* address, s32 length) {
    u16 ethcmd;

    ethcmd = cmd << 8;
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, address, length, EXI_READ);
    EXIDeselect(0);
}

static inline void writeEXIcmdLong(u8 cmd, void* address, s32 length) {
    BOOL ret;
    u16 ethcmd;

    ethcmd = 0x4000 | (cmd << 8);
    ret = EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, address, length, EXI_WRITE);
    EXIDeselect(0);
}

static void readcmdLong(u16 cmd, void*  addr, s32 length) {
    u32 ethcmd;

    ethcmd = 0x80000000 | (cmd << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, addr, length, EXI_READ);
    EXIDeselect(0);
}

static inline void writecmdLong(u16 cmd, void* addr, s32 length) {
    u32 ethcmd = 0xC0000000 | (cmd << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, addr, length, EXI_WRITE);
    EXIDeselect(0);
}

static inline u8 readcmd(u16 cmd) {
    u8 val;

    readcmdLong(cmd, &val, sizeof(val));
    return val;
}

static inline void writecmd(u16 cmd, u8 val) {
    writecmdLong(cmd, &val, sizeof(val));
}

static inline void reset(void) {
    writecmd(0x0060, 0);
    waitmicro(10000);
    readEXIcmdWait200Micro(0x0F);
    waitmicro(10000);
    writecmd(0x0000, 1);
    writecmd(0x0000, 0);
}

static inline void recvinit(void) {
    u8 ncrb;
    u16 swapped;

    swapped = higher(0x0001) | (lower(0x0001) << 8);
    writecmdLong(0x000A, &swapped, sizeof(swapped));
    writecmdLong(0x0016, &swapped, sizeof(swapped));
    writecmdLong(0x0018, &swapped, sizeof(swapped));

    swapped = higher(0x000F) | (lower(0x000F) << 8);
    writecmdLong(0x001A, &swapped, sizeof(swapped));

    ncrb = readcmd(0x0001);
    ncrb &= ~0b00000011; // ~3
    ncrb |= 0b00010000; // | 0x10
    writecmd(0x0001, ncrb);
    writecmd(0x0000, 0x08);
    writecmd(0x0032, 0x08);
}

static inline Descriptor2 getdescriptor(u16 address) {
    Descriptor d;

    readcmdLong(address, &d, sizeof(d));
    d1.nextpacket = (d.nextpacketH << 8) | d.nextpacketL;
    d1.packetlength = (d.packetLengthH << 4) | d.packetlengthL;
    d1.status = d.status;
    return d1;
}

static inline u16 readcmd16(u8 cmd) {
    u16 tmp16;

    readcmdLong(cmd, &tmp16, sizeof(tmp16));
    
    return swap16(tmp16);
}

static inline void writecmd16(u8 cmd, u16 val) {
    u16 tmp16;

    tmp16 = swap16(val);
    writecmdLong(cmd, &tmp16, sizeof(tmp16));
}

static inline void recvsub0(void) {
    rwp = readcmd16(0x16);
    rrp = readcmd16(0x18);
    recvsub1();
}

static void recvsub1(void) {
    u16 packettype;
    s32 i;
    u8 lrps;
    u16 address;
    
    recvlen0 = recvlen1 = 0;
    do {
        while (rrp != rwp) {
            address = (rrp & 0xFF) << 8;
            d2 = getdescriptor(address);
            readcmdLong(address + 0x10U, &packettype, sizeof(packettype));
    
            if (protonum > 0) {
                for (i = 0; i < protonum; i++) {
                    if (packettype == protoarray[i]) {
                        break;
                    }
                }
                
                if (i == protonum) {
                    goto update_pointers;
                }
            }

            if (recvcallback0) {
                lrps = d2.status;
                recvaddr = (*recvcallback0)(packettype, d2.packetlength, lrps);

                if (recvaddr != NULL) {
                    if (address + 4U + d2.packetlength > 0x1000U) {
                        recvlen1 = address - 0x0FFCU + d2.packetlength;
                        recvlen0 = d2.packetlength - recvlen1;
                    } else {
                        recvlen0 = d2.packetlength;
                        recvlen1 = 0;
                    }

                    readbuffer0(address + 4U);
                    return;
                }
            }

update_pointers:
            rrp = d2.nextpacket;
            rwp = readcmd16(0x16);
        }
        
        writecmd16(0x18, rwp);
        writecmd(0x0009, 0x02);
        rwp = readcmd16(0x16);
        rrp = readcmd16(0x18);
    } while (rwp != rrp);

    writeEXIcmd(0x02, 0xF8);
    unlock();
}

static void readbuffer0(u16 cmd) {
    u32 etcmd;
    u32 length;

    length = OSRoundUp32B(recvlen0);
    etcmd = 0x80000000 | (cmd << 8);

    EXISelect(0, 2, 5);
    EXIImm(0, &etcmd, sizeof(etcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIDma(0, tmppool0, length, EXI_READ, recvlen1 != 0 ? &readbuffersub : &readbuffer1);
}

static void readbuffersub(s32 chan, OSContext* context) {
    u32 etcmd;
    u32 length;

    length = OSRoundUp32B(recvlen1);
    EXIDeselect(0);
    
    etcmd = 0x80000000 | (0x0100 << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &etcmd, sizeof(etcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIDma(0, tmppool1, length, EXI_READ, readbuffer1);
    __ETHInterruptTime = OSGetTime() - __OSLastInterruptTime;
}

static void readbuffer1(s32 chan, OSContext* context) {
    EXIDeselect(0);
    
    DCInvalidateRange(tmppool0, OSRoundUp32B(recvlen0));
    if (recvlen1 != 0) {
        DCInvalidateRange(tmppool1, OSRoundUp32B(recvlen1));
    }

    if (recvcallback1) {
        memcpy(recvaddr, tmppool0, recvlen0);
        if (recvlen1 != 0) {
            memcpy(recvaddr + recvlen0, tmppool1, recvlen1);
        }
        __ETHFilter(recvaddr, d2.packetlength);
        (*recvcallback1)(recvaddr, d2.packetlength);
    }

    rrp = d2.nextpacket;
    rwp = readcmd16(0x16);
    recvsub1();
    __ETHInterruptTime = OSGetTime() - __OSLastInterruptTime;
}

#include <dolphin/eth/hashfunc.c>

static inline void patchthru(void) {
    u32 rnda;
    u32 fa;

    writeEXIcmd(0x05, __acstart);
    readEXIcmdLong(0x08, &rnda, sizeof(rnda));
    fa = hashfunc(rnda);
    writeEXIcmdLong(0x09, &fa, sizeof(fa));
}

static void exiinthandler(s32 chan, OSContext* context) {
    u8 ir;
    u8 exiisr;
    BOOL ret;
    BOOL sendcbflag;
    u8 ltps;
    u8 lrps;
    u8 result;
    void (*callback)(u8);
    ETHStat* st = &ethstat;

    sendcbflag = FALSE;
    ret = EXILock(0, 2, &exiinthandler);
    if (ret != FALSE) {
        exiisr = readEXIcmd(0x03);
        writeEXIcmd(0x02, 0x00);

        switch (__cntlzw(exiisr)) {
            case 0x18: {
                writeEXIcmd(0x03, 0x80);
                break;
            }

            case 0x1A: {
                writeEXIcmd(0x03, 0x20);
                writeEXIcmd(0x02, 0xF8);
                unlock();
                #ifdef DEBUG
                OSPanic(__FILE__, 765, "exi cmderr\n");
                #endif
                return;
            }

            case 0x19: {
                writeEXIcmd(0x03, 0x40);
                writeEXIcmd(0x02, 0xF8);
                unlock();
                return;
            }

            case 0x1B: {
                patchthru();
                writeEXIcmd(0x03, 0x10);
                writeEXIcmd(0x02, 0xF8);
                unlock();
                return;
            }

            case 0x1C: {
                result = readEXIcmd(0x0B);
                writeEXIcmd(0x03, 0x08);
                writeEXIcmd(0x02, 0xF8);
                unlock();

                if (result != 1) {
                    #ifdef DEBUG
                    OSPanic(__FILE__, 785, "ETHLIB: hash func error\n");
                    #endif
                }

                return;
            }
        }

        ir = readcmd(0x0009);
        if (__recvpriorityflag == TRUE && (ir & 2) != 0) {
            st->rcvcount++;
            recvsub0();
            __ETHInterruptTime = OSGetTime() - __OSLastInterruptTime;
        } else {
            switch (__cntlzw(ir)) {
                case 0x18: {
                    st->rbf++;
                    writecmd(0x0009, 0x80);
                    break;
                }

                case 0x19: {
                    writecmd(0x0009, 0x40);
                    break;
                }

                case 0x1A: {
                    st->fifoe++;
                    writecmd(0x0009, 0x20);
                    break;
                }

                case 0x1B: {
                    st->te++;
                    //ASSERTLINE(816, __sendbusy);
                    __sendbusy = FALSE;
                    ltps = readcmd(0x0004);

                    if ((ltps & 0x10) != 0) {
                        st->tx_crs++;
                    }

                    if ((ltps & 0x20) != 0) {
                        st->tx_uf++;
                    }

                    if ((ltps & 0x40) != 0) {
                        st->tx_owc++;
                    }

                    sendcbflag = TRUE;
                    writecmd(0x0009, 0x10);
                    break;
                }
                
                case 0x1C: {
                    st->re++;

                    lrps = readcmd(0x0005);
                    if ((lrps & 1) != 0) {
                        st->rx_bf++;
                    }

                    if ((lrps & 2) != 0) {
                        st->rx_crc++;
                    }

                    if ((lrps & 4) != 0) {
                        st->rx_fae++;
                    }

                    if ((lrps & 8) != 0) {
                        st->rx_fo++;
                    }

                    if ((lrps & 0x10) != 0) {
                        st->rx_rw++;
                    }

                    if ((lrps & 0x40) != 0) {
                        st->rx_rf++;
                    }

                    writecmd(0x0009, 0x08);
                    break;
                }

                case 0x1D: {
                    //ASSERTLINE(868, __sendbusy);
                    st->sendcount++;
                    __sendbusy = FALSE;
                    sendcbflag = TRUE;
                    ltps = readcmd(0x0004);
                    writecmd(0x0009, 0x04);
                    break;
                }

                case 0x1E: {
                    st->rcvcount++;
                    recvsub0();
                    return;
                }

                case 0x1F: {
                    st->cntof++;
                    writecmd(0x0009, 0x01);
                    break;
                }
            }

            writeEXIcmd(0x02, 0xF8);
            unlock();
            
            if (sendcbflag) {
                callback = __sendcallback;
                __sendcallback = NULL;
                __ETHPostSend(ltps, callback, __sendadr);
            }

            __ETHInterruptTime = OSGetTime() - __OSLastInterruptTime;
        }
    }
}

static inline u32 getid(void) {
    /* `pad` reserves the 4-byte slot at 0x7c (it folds away, but shifts the
     * frame allocation so cmd/id land at the target's 0x84/0x80). */
    u32 pad;
    u32 id;
    u16 cmd;
    pad = 0;
    cmd = 0;
    EXISelect(0, 2, 0);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &id, sizeof(id), EXI_READ, NULL);
    EXISync(0);
    EXIDeselect(0);
    return id;
}

/* the pooled OSReport format string (lives in .data at +0x68). */

s32 ETHInit(s32 mode) {
        u32 cid;
    u8 fcsr;
    u8 phy0r;
    
    if (__ETHRegisterVersion) {
        OSRegisterVersion(__ETHVersion);
    }

    OSInitThreadQueue(&threadQ);
    __SIRegs[15] = __SIRegs[15] & ~0x80000000; // turn on 32MHz EXI clock setting allowance
    waitexilock();
    __sendbusy = FALSE;
    memset(&ethstat, 0, sizeof(ethstat));
    protoarray = NULL;
    protonum = 0;
    recvcallback0 = NULL;
    recvcallback1 = NULL;

    cid = getid();
    if (cid != EXI_ETHER) {
        unlock();
        OSReport("cid = %08x\n", cid);
        return -1;
    } else {
        reset();
        readcmdLong(0x0020, private_macaddr, sizeof(private_macaddr));
        __revid = readEXIcmd(0x01);
        writeEXIcmdLong(0x04, &__devid, sizeof(__devid));
        writeEXIcmd(0x05, __acstart);
    
        fcsr = readcmd(0x005B);
        fcsr &= ~0x80;
        writecmd(0x005B, fcsr);
        writecmd(0x005E, 0x01);
    
        phy0r = readcmd(0x005C);
        phy0r |= 0x04;
        writecmd(0x005C, phy0r);
        
        writecmd(0x0001, 0x00);
        writecmd(0x0003, 0x2E);
        writecmd(0x0050, 0x80);
        writecmd(0x0008, 0x00);
        writeEXIcmd(0x02, 0xF8);
        EXISetExiCallback(2, (EXICallback)&exiinthandler);
        unlock();
        
        return ETH_OK;
    }
}

void ETHSendAsync(void* addr, s32 length, void (*callback2)(u8)) {
    __sendadr = addr;
    __sendlen = length;
    __sendbusy = TRUE;
    __sendcallback = callback2;
    sendsub0(0, NULL);
}

static void sendsub0(s32 chan, OSContext* context) {
    u32 etcmd;

    if (EXILock(0, 2, &sendsub0)) {
        if (__sendlen < 60) {
            __sendlen = 60;
        }

        __senddmalen = OSRoundDown32B(__sendlen);
        __sendimmlen = __sendlen - __senddmalen;
        DCStoreRange(__sendadr, __senddmalen);

        etcmd = 0xC0000000 | (0x0048 << 8);
        EXISelect(0, 2, 5);
        EXIImm(0, &etcmd, sizeof(etcmd), EXI_WRITE, NULL);
        EXISync(0);
        EXIDma(0, __sendadr, __senddmalen, EXI_WRITE, &sendsub1);
    }
}

static void sendsub1(s32 chan, OSContext* context) {
    u8 ncra;

    if (__sendimmlen != 0) {
        EXIImmEx(0, __sendadr + __senddmalen, __sendimmlen, EXI_WRITE);
    }

    EXIDeselect(0);
    ncra = readcmd(0x0000);
    //ASSERTLINE(1033, (ncra & ME_NCRA_TXFIFO) == 0);
    ncra |= ME_NCRA_TXFIFO;
    writecmd(0x0000, ncra);
    unlock();
}

void ETHGetMACAddr(u8* macaddr) {
    memcpy(macaddr, private_macaddr, sizeof(private_macaddr));
}

void ETHSetRecvCallback(void* (*cb0)(u16, s32, u8), void (*cb1)(u8*, s32)) {
    waitexilock();
    recvcallback0 = cb0;
    recvcallback1 = cb1;

    if (cb0 == NULL) {
        writecmd(0x0000, 0x00);
        writecmd(0x0008, 0x00);
    } else {
        writecmd(0x0008, 0xFF);
        recvinit();
    }

    unlock();
}

static inline BOOL linkState(void) {
    u8 nways;

    nways = readcmd(0x0031);
    if ((nways & 1) != 0 || (nways & 2) != 0) {
        return TRUE;
    }

    return FALSE;
}

static inline BOOL linkStateAsyncMain(BOOL* linkstateptr) {
    if (EXILock(0, 2, NULL)) {
        *linkstateptr = linkState();
        unlock();
        return TRUE;
    }

    return FALSE;
}

BOOL ETHGetLinkStateAsync(BOOL* status) {
    //ASSERTLINE(1104, status);
    return linkStateAsyncMain(status);
}

void ETHSetProtoType(u16* array, s32 num) {
    BOOL flag;
    
    //ASSERTLINE(1139, (num != 0 && array != NULL) || (num == 0 && array == NULL));
    flag = OSDisableInterrupts();
    protoarray = array;
    protonum = num;
    OSRestoreInterrupts(flag);
}

static u16 HashIndex(const u8* address) {
    u32 crc;
    u16 index;
    u32 msb;
    u8 byte;
    s32 byteLen;
    s32 bit;
    s32 shift;

    crc = 0xFFFFFFFF;
    index = 0;

    for (byteLen = 0; byteLen < 6; byteLen++, address++) {
        byte = *address;
        bit = 0;
        for (bit = 0; bit < 8; bit++, byte >>= 1) {
            msb = (crc >> 31) & 1;
            crc = crc << 1;

            if (msb ^ (byte & 1)) {
                crc ^= 0x04C11DB6;
                crc |= 1;
            }
        }
    }

    bit = 31;
    for (shift = 5; shift >= 0; shift--, bit--) {
        index |= ((crc >> bit) & 1) << shift;
    }

    return index;
}

void ETHAddMulticastAddress(const u8* macaddr) {
    BOOL broadcast;
    u16 index;
    u8 marNo;
    u8 bitNo;
    u8 ncrb;
    u8 mar;

    broadcast = FALSE;
    if (memcmp(macaddr, broadcastheader, sizeof(broadcastheader)) == 0) {
        broadcast = TRUE;
    }

    waitexilock();
    if (broadcast) {
        ncrb = readcmd(0x0001);
        ncrb |= 4;
        writecmd(0x0001, ncrb);
    } else {
        index = HashIndex(macaddr);
        marNo = index / 8;
        bitNo = index % 8;
        mar = readcmd(0x0026 + marNo);
        mar |= 1 << bitNo;
        writecmd(0x0026 + marNo, mar);
    }
    unlock();
}

void ETHClearMulticastAddresses(void) {
    u8 mcastmap[8];

    memset(mcastmap, 0, sizeof(mcastmap));
    waitexilock();
    writecmdLong(0x0026, mcastmap, sizeof(mcastmap));
    unlock();
}

