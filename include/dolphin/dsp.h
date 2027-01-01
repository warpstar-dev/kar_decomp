#ifndef _DOLPHIN_DSP_H_
#define _DOLPHIN_DSP_H_

/* Dolphin SDK DSP task descriptor (dsp.h). */

#include "types.h"
#include "dolphin/os.h"

typedef void (*DSPCallback)(void* task);
typedef struct DSPTaskInfo DSPTaskInfo;
struct DSPTaskInfo {
    volatile u32 state;
    volatile u32 priority;
    volatile u32 flags;
    u16* iram_mmem_addr;
    u32 iram_length;
    u32 iram_addr;
    u16* dram_mmem_addr;
    u32 dram_length;
    u32 dram_addr;
    u16 dsp_init_vector;
    u16 dsp_resume_vector;
    void (*init_cb)(void* task);
    void (*res_cb)(void* task);
    void (*done_cb)(void* task);
    void (*req_cb)(void* task);
    DSPTaskInfo* next;
    DSPTaskInfo* prev;
    OSTime t_context;
    OSTime t_task;
};

/* SDK dsp.h prototypes */
#ifdef __cplusplus
extern "C" {
#endif
u32 DSPCheckMailToDSP(void);
void DSPSendMailToDSP(u32 mail);
#ifdef __cplusplus
}
#endif

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

DSPTaskInfo* DSPAssertTask(DSPTaskInfo* task);
BOOL DSPCheckInit(void);
u32 DSPCheckMailFromDSP(void);
void DSPInit(void);
u32 DSPReadMailFromDSP(void);
void __DSPHandler(s16 intr, OSContext* context);
void __DSP_boot_task(DSPTaskInfo* task);
void __DSP_debug_printf(const char* fmt, ...);
void __DSP_exec_task(DSPTaskInfo* curr, DSPTaskInfo* next);
void __DSP_insert_task(DSPTaskInfo* task);
void __DSP_add_task(DSPTaskInfo* task);
void __DSP_remove_task(DSPTaskInfo* task);
/* SDK __dsp.h: the task list of dsp.c / dsp_task.c */
extern DSPTaskInfo* __DSP_tmp_task;
extern DSPTaskInfo* __DSP_last_task;
extern DSPTaskInfo* __DSP_first_task;
extern DSPTaskInfo* __DSP_curr_task;
extern DSPTaskInfo* __DSP_rude_task;
extern int __DSP_rude_task_pending;
DSPTaskInfo* DSPAddTask(DSPTaskInfo* task);

#ifdef __cplusplus
}
#endif

#endif
