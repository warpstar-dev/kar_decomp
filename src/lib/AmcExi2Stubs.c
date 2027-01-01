#include "types.h"
#include "dolphin/exi.h"

void EXI2_Init(volatile u8** inputPendingPtrRef, EXICallback monitorCallback) {}

void EXI2_EnableInterrupts(void) {}

int EXI2_Poll(void) { return 0; }

int EXI2_ReadN(u8* buf, int n) { return 0; }

int EXI2_WriteN(const u8* bytes, int length) { return 0; }

void EXI2_Reserve(void) {}

void EXI2_Unreserve(void) {}

int AMC_IsStub(void) { return 1; }
