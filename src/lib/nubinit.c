#include "types.h"
#include "dolphin/trk.h"

BOOL gTRKBigEndian;

static inline int TRKInitializeEndian(void) {
    u8 bendian[4];
    int result = FALSE;

    gTRKBigEndian = TRUE;

    bendian[0] = 0x12;
    bendian[1] = 0x34;
    bendian[2] = 0x56;
    bendian[3] = 0x78;

    if (*(u32*)bendian == 0x12345678) {
        gTRKBigEndian = TRUE;
    } else if (*(u32*)bendian == 0x78563412) {
        gTRKBigEndian = FALSE;
    } else {
        result = TRUE;
    }
    return result;
}

int TRKInitializeNub(void) {
    int result;
    int resultTemp;

    result = TRKInitializeEndian();
    MWTRACE(1, "Initialize NUB\n");

    if (result == 0) {
        usr_put_initialize();
    }
    if (result == 0) {
        result = TRKInitializeEventQueue();
    }
    if (result == 0) {
        result = TRKInitializeMessageBuffers();
    }
    if (result == 0) {
        result = TRKInitializeDispatcher();
    }
    InitializeProgramEndTrap();
    if (result == 0) {
        result = TRKInitializeSerialHandler();
    }
    if (result == 0) {
        result = TRKInitializeTarget();
    }
    if (result == 0) {
        resultTemp = TRKInitializeIntDrivenUART(0xE100, 1, 0, &gTRKInputPendingPtr);
        TRKTargetSetInputPendingPtr(gTRKInputPendingPtr);
        if (resultTemp != 0) {
            result = resultTemp;
        }
    }
    return result;
}

int TRKTerminateNub(void) {
    TRKTerminateSerialHandler();
    return 0;
}

void TRKNubWelcome(void) {
    TRK_board_display("MetroTRK for GAMECUBE v2.0");
}
