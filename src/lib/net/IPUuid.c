#include <dolphin/ip.h>
#include <dolphin/ip/IPUuid.h>
#include <dolphin/private/ip.h>
#include <dolphin/md5.h>
#include <ctype.h>

#ifdef NULL
#undef NULL
#endif
#define NULL 0

extern unsigned char __ctype_map[];

#define __isdigit(c) (__ctype_map[(u8)(c)] & 0x10)


// Range: 0xBC -> 0x170
char* IPGetUuidString(const IPUuid* u /* r30 */, char* str /* r27 */) {
    // Local variables
    int i; // r28
    char* ptr; // r31

    ptr = str;
    ptr += sprintf(ptr, "%8.8x-%4.4x-%4.4x-%2.2x%2.2x-", u->timeLow, u->timeMid, u->timeHiAndVersion, u->clockSeqHiAndReserved, u->clockSeqLow);
    for (i = 0; i < 6; i++) {
        ptr += sprintf(ptr, "%2.2x", u->node[i]);
    }
    ASSERTLINE(113, ptr - str == IP_UUID_STR_LEN - 1);
    return str;
}

// Range: 0x170 -> 0x2B4
int IPScanUuid(const char* str /* r25 */, IPUuid* u /* r1+0xC */) {
    // Local variables
    int x; // r31
    int b; // r29
    u8* p; // r26
    int i; // r30
    int j; // r27

    // References
    // -> unsigned char __ctype_map[];

    p = (u8*)u;
    for (i = 0, j = 0; i < IP_UUID_STR_LEN - 1; i++) {
        switch (i) {
            case 8:
            case 13:
            case 18:
            case 23:
                if (str[i] != '-') {
                    return -1;
                }
                break;
            default:
                x = str[i];
                if (!isxdigit(x)) {
                    return -1;
                }
                if (__isdigit(x)) {
                    x -= '0';
                } else {
                    x = tolower(x);
                    x -= 'a';
                    x += 10;
                }
                if (j & 1) {
                    b = (b << 4) | x;
                    *p++ = (u8)b;
                } else {
                    b = x;
                }
                j++;
                ASSERTLINE(169, b < 256);
                break;
        }
    }
    ASSERTLINE(171, j == 32);
    return 0;
}

// Range: 0x520 -> 0x67C
int IPCompareUuid(const IPUuid* u1 /* r3 */, const IPUuid* u2 /* r4 */) {
    // Local variables
    int i; // r31

    if (u1->timeLow != u2->timeLow) {
        return (u1->timeLow < u2->timeLow) ? -1 : 1;
    }
    if (u1->timeMid != u2->timeMid) {
        return (u1->timeMid < u2->timeMid) ? -1 : 1;
    }
    if (u1->timeHiAndVersion != u2->timeHiAndVersion) {
        return (u1->timeHiAndVersion < u2->timeHiAndVersion) ? -1 : 1;
    }
    if (u1->clockSeqHiAndReserved != u2->clockSeqHiAndReserved) {
        return (u1->clockSeqHiAndReserved < u2->clockSeqHiAndReserved) ? -1 : 1;
    }
    if (u1->clockSeqLow != u2->clockSeqLow) {
        return (u1->clockSeqLow < u2->clockSeqLow) ? -1 : 1;
    }
    for (i = 0; i < 6; i++) {
        if (u1->node[i] < u2->node[i]) {
            return -1;
        }
        if (u1->node[i] > u2->node[i]) {
            return 1;
        }
    }
    return 0;
}
