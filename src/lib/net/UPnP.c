/* UPnP.c: dolphin/upnp/UPnP.c (UPnPGetHostAddr, UPnPGetNetmask) */
#include "types.h"
#include "dolphin/socket.h"
#include "dolphin/upnp.h"


void UPnPGetHostAddr(u32* addr) {
    IPGetAddr(NULL, (u8*)addr);
    if (*addr == 0) {
        IPGetAlias(NULL, (u8*)addr);
    }
}


void UPnPGetNetmask(u32* out) {
    u8 addr[4];

    IPGetAddr(NULL, addr);
    if (*(u32*)addr == 0) {
        IPGetAlias(NULL, addr);
        if (*(u32*)addr != 0) {
            *out = 0xFFFF0000;
            return;
        }
    }
    IPGetNetmask(NULL, (u8*)out);
}
