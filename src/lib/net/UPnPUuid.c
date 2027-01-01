/* UPnPUuid.c: dolphin/upnp/UPnPUuid.c (UPnPGetUuidString, UPnPScanUuid, UPnPCreateUuidFromName; KAR also keeps UPnPCompareUuid, as IPUuid.c keeps IPCompareUuid) */
#include <dolphin/ip/IPUuid.h>
#include <dolphin/md5.h>

u8 UPnPUdnNameSpace[0x10] = { 0x53, 0xE6, 0x87, 0x2A, 0x8D, 0xD7, 0x11, 0xC4, 0x9C, 0x55, 0x00, 0x09, 0xBF, 0x00, 0x01, 0x3F };

char* UPnPGetUuidString(const IPUuid* u, char* str) {
    return IPGetUuidString(u, str);
}

int UPnPScanUuid(const char* str, IPUuid* u) {
    return IPScanUuid(str, u);
}

void UPnPCreateUuidFromName(u8* out, u8* src, u8* buf, u32 len) {
    MD5_CTX ctx;
    MD5Init(&ctx);
    MD5Update(&ctx, src, 0x10);
    MD5Update(&ctx, buf, len);
    MD5Final(out, &ctx);
    *(u16*)(out + 6) &= ~0xF000;
    *(u16*)(out + 6) |= 0x3000;
    *(u8*)(out + 8) &= ~0xC0;
    *(u8*)(out + 8) |= 0x80;
}

int UPnPCompareUuid(const IPUuid* u1, const IPUuid* u2) {
    return IPCompareUuid(u1, u2);
}
