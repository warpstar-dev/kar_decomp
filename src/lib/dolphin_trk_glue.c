#include "types.h"
#include "dolphin/trk.h"
#include "dolphin/os.h"
#include "dolphin/base/PPCArch.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/exi.h"

static u8 TRK_Use_BBA;
DBCommTable gDBCommTable = { NULL };

void TRKEXICallBack(s16 interrupt, OSContext* ctx) {
    OSEnableScheduler();
    TRKLoadContext(ctx, 0x500);
}

int InitMetroTRKCommTable(int hwId) {
    int result = 1;

    OSReport("Devkit set to : %ld\n", hwId);
    TRK_Use_BBA = 0;
    if (hwId == 2) {
        OSReport("MetroTRK : Set to BBA\n");
        TRK_Use_BBA = 1;
        gDBCommTable.initialize_func = udp_cc_initialize;
        gDBCommTable.open_func = udp_cc_open;
        gDBCommTable.close_func = udp_cc_close;
        gDBCommTable.read_func = udp_cc_read;
        gDBCommTable.write_func = udp_cc_write;
        gDBCommTable.shutdown_func = udp_cc_shutdown;
        gDBCommTable.peek_func = udp_cc_peek;
        gDBCommTable.pre_continue_func = udp_cc_pre_continue;
        gDBCommTable.post_stop_func = udp_cc_post_stop;
        gDBCommTable.initinterrupts_func = NULL;
        return 0;
    } else if (hwId == 1) {
        OSReport("MetroTRK : Set to GDEV hardware\n");
        result = Hu_IsStub();
        gDBCommTable.initialize_func = (DBCommInitFunc)gdev_cc_initialize;
        gDBCommTable.open_func = gdev_cc_open;
        gDBCommTable.close_func = gdev_cc_close;
        gDBCommTable.read_func = gdev_cc_read;
        gDBCommTable.write_func = gdev_cc_write;
        gDBCommTable.shutdown_func = gdev_cc_shutdown;
        gDBCommTable.peek_func = gdev_cc_peek;
        gDBCommTable.pre_continue_func = gdev_cc_pre_continue;
        gDBCommTable.post_stop_func = gdev_cc_post_stop;
        gDBCommTable.initinterrupts_func = gdev_cc_initinterrupts;
    } else if (hwId == 0) {
        OSReport("MetroTRK : Set to AMC DDH hardware\n");
        result = AMC_IsStub();
        gDBCommTable.initialize_func = (DBCommInitFunc)ddh_cc_initialize;
        gDBCommTable.open_func = ddh_cc_open;
        gDBCommTable.close_func = ddh_cc_close;
        gDBCommTable.read_func = ddh_cc_read;
        gDBCommTable.write_func = ddh_cc_write;
        gDBCommTable.shutdown_func = ddh_cc_shutdown;
        gDBCommTable.peek_func = ddh_cc_peek;
        gDBCommTable.pre_continue_func = ddh_cc_pre_continue;
        gDBCommTable.post_stop_func = ddh_cc_post_stop;
        gDBCommTable.initinterrupts_func = ddh_cc_initinterrupts;
    } else {
        OSReport("MetroTRK : Set to UNKNOWN hardware. (%ld)\n", hwId);
        OSReport("MetroTRK : Invalid hardware ID passed from OS\n");
        OSReport("MetroTRK : Defaulting to GDEV Hardware\n");
    }
    return result;
}

int TRKInitializeIntDrivenUART(u32 r3, u32 r4, u32 r5, void* r6)
{
    gDBCommTable.initialize_func(r6, TRKEXICallBack);
    gDBCommTable.open_func();
    return 0;
}

void EnableEXI2Interrupts(void)
{
    if (!TRK_Use_BBA) {
        if (gDBCommTable.initinterrupts_func != NULL) {
            gDBCommTable.initinterrupts_func();
        }
    }
}

int TRKPollUART(void)
{
    return gDBCommTable.peek_func();
}

int TRKReadUARTN(void* bytes, u32 limit)
{
    int r3 = gDBCommTable.read_func(bytes, limit);
    return !r3 ? 0 : -1;
}

int TRKWriteUARTN(const void* bytes, u32 length)
{
    int r3 = gDBCommTable.write_func(bytes, length);
    return !r3 ? 0 : -1;
}

void ReserveEXI2Port(void)
{
    gDBCommTable.post_stop_func();
}

void UnreserveEXI2Port(void)
{
    gDBCommTable.pre_continue_func();
}

void TRK_board_display(char* str)
{
    OSReport("%s\n", str);
}

void InitializeProgramEndTrap(void)
{
    static const u32 EndofProgramInstruction = 'END';
    u8* endOfProgramInstructionLocation = (u8*)PPCHalt;

    TRK_memcpy(endOfProgramInstructionLocation + 4, &EndofProgramInstruction, 4);
    ICInvalidateRange(endOfProgramInstructionLocation + 4, 4);
    DCFlushRange(endOfProgramInstructionLocation + 4, 4);
}

void TRKUARTInterruptHandler(void) {
}

asm void TRKLoadContext(void* ctx, register u32 val)
{
    nofralloc
    lwz r0, 0x0(r3)
    lwz r1, 0x4(r3)
    lwz r2, 0x8(r3)
    lhz r5, 0x1a2(r3)
    rlwinm. r6, r5, 0, 0x1E, 0x1E
    beq L_1
    rlwinm r5, r5, 0, 0x1F, 0x1D
    sth r5, 0x1a2(r3)
    lmw r5, 0x14(r3)
    b L_2
L_1:
    lmw r13, 0x34(r3)
L_2:
    mr r31, r3
    mr r3, r4
    lwz r4, 0x80(r31)
    mtcrf 0xFF, r4
    lwz r4, 0x84(r31)
    mtlr r4
    lwz r4, 0x88(r31)
    mtctr r4
    lwz r4, 0x8c(r31)
    mtxer r4
    mfmsr r4
    rlwinm r4, r4, 0, 0x11, 0xF
    rlwinm r4, r4, 0, 0x1F, 0x1D
    mtmsr r4
    mtsprg 1, r2
    lwz r4, 0xc(r31)
    mtsprg 2, r4
    lwz r4, 0x10(r31)
    mtsprg 3, r4
    lwz r2, 0x198(r31)
    lwz r4, 0x19c(r31)
    lwz r31, 0x7c(r31)
    b TRKInterruptHandler
}
