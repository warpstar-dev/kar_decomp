#include "types.h"
#include "dolphin/base/PPCArch.h"

asm u32 PPCMfmsr(void) {
    nofralloc
    mfmsr r3
    blr
}

asm void PPCMtmsr(register u32 value) {
    nofralloc
    mtmsr value
    blr
}

asm u32 PPCMfhid0(void) {
    nofralloc
    mfspr r3, HID0
    blr
}

asm void PPCMthid0(register u32 value) {
    nofralloc
    mtspr HID0, value
    blr
}

asm u32 PPCMfl2cr(void) {
    nofralloc
    mfspr r3, L2CR
    blr
}

asm void PPCMtl2cr(register u32 value) {
    nofralloc
    mtspr L2CR, value
    blr
}

__declspec(weak) asm void PPCMtdec(register u32 value) {
    nofralloc
    mtdec value
    blr
}

asm void PPCSync(void) {
    nofralloc
    sc
    blr
}

__declspec(weak) asm void PPCHalt(void) {
    nofralloc
    sync
loop:
    nop
    li r3, 0
    nop
    b loop
}

asm void PPCMtmmcr0(register u32 value) {
    nofralloc
    mtspr MMCR0, value
    blr
}

asm void PPCMtmmcr1(register u32 value) {
    nofralloc
    mtspr MMCR1, value
    blr
}

asm void PPCMtpmc1(register u32 value) {
    nofralloc
    mtspr PMC1, value
    blr
}

asm void PPCMtpmc2(register u32 value) {
    nofralloc
    mtspr PMC2, value
    blr
}

asm void PPCMtpmc3(register u32 value) {
    nofralloc
    mtspr PMC3, value
    blr
}

asm void PPCMtpmc4(register u32 value) {
    nofralloc
    mtspr PMC4, value
    blr
}

asm u32 PPCMffpscr(void) {
    nofralloc
    stwu r1, -0x18(r1)
    stfd f31, 0x10(r1)
    mffs f31
    stfd f31, 0x8(r1)
    lwz r3, 0xc(r1)
    lfd f31, 0x10(r1)
    addi r1, r1, 0x18
    blr
}

asm void PPCMtfpscr(register u32 newFPSCR) {
    nofralloc
    stwu r1, -0x20(r1)
    stfd f31, 0x18(r1)
    li r4, 0
    stw r4, 0x10(r1)
    stw newFPSCR, 0x14(r1)
    lfd f31, 0x10(r1)
    mtfsf 0xff, f31
    lfd f31, 0x18(r1)
    addi r1, r1, 0x20
    blr
}

asm u32 PPCMfhid2(void) {
    nofralloc
    mfspr r3, 920
    blr
}

asm void PPCMthid2(register u32 value) {
    nofralloc
    mtspr 920, value
    blr
}

asm void PPCMtwpar(register u32 value) {
    nofralloc
    mtspr WPAR, value
    blr
}

void PPCDisableSpeculation(void) {
    PPCMthid0(PPCMfhid0() | 0x200);
}

asm void PPCSetFpNonIEEEMode(void) {
    nofralloc
    mtfsb1 29
    blr
}
