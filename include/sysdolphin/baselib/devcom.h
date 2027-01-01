#ifndef SYSDOLPHIN_BASELIB_DEVCOM_H
#define SYSDOLPHIN_BASELIB_DEVCOM_H

/*
 * HSD device command queue (sysdolphin baselib devcom.c; Melee's devcom.h): the request record and its callback,
 * moved out of devcom.c. HSD_DevComRequest in its definition's form.
 */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*HSD_DevComCallback)(int dcReq, u32 args, void* buf, int cancel);

typedef struct HSD_DevCom {
    struct HSD_DevCom* next;
    int dcReq;
    int file;
    u32 src;
    u32 dest;
    u32 size;
    u16 type;
    u16 cancelflag;
    HSD_DevComCallback callback;
    u32 args;
} HSD_DevCom;

int HSD_DevComRequest(int file, u32 src, u32 dest, u32 size, int type, int pri, HSD_DevComCallback cb, u32 args);

void HSD_DevComARAMWakeUp(void);
void HSD_DevComDVDWakeUp(void);
void dvdsche_ConfigureStreamScheduler(s32 a, s32 b);
/* devcom.c: the stream slot count dvdsche_ConfigureStreamScheduler sets and dvdsche.c checks ids against */
extern s32 hsd_DVDScheNStreamingMax;
extern s32 var_dvdscheMaxKey; /* the second argument: the highest slot key that is dispatched */

#ifdef __cplusplus
}
#endif

#endif
