#ifndef __IP_PRIVATE_H__
#define __IP_PRIVATE_H__

#include <dolphin/ip.h>
#include <dolphin/private/sdk.h>

#ifdef __cplusplus
extern "C" {
#endif

extern IPInterface __IFDefault;
extern SOResolver __SOResolver;
/* KAR 2003 SDK: LCP and IPCP confs are one object (IPPPPoE.c), no auth conf */
extern PPPConf __PPPConf[2];
#define PPPLcpConf (__PPPConf[0])
#define PPPIpcpConf (__PPPConf[1])
extern const u8 IPLimited[8]; /* 255.255.255.255; IP.c's object is 8 bytes (4 zero bytes to the end of its .sdata2) */
extern IFQueue TCPInfoQueue;
extern TCPStatistics TCPStat;
extern int __TCPMaxPersist;
extern PPPAuth __PPPAuth;

#ifdef __cplusplus
}
#endif

#endif
