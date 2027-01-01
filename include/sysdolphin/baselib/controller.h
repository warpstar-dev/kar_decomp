#ifndef _KAR_HSD_CONTROLLER_H_
#define _KAR_HSD_CONTROLLER_H_

/*
 * HSD controller (pad) status, sysdolphin controller.c.
 * Layout and names: refs/kar_wj src/sysdolphin/controller.c (struct HSD_PadStatus, 0x44 bytes), the
 * same as the ~120 local 0x44-byte Input/PadStatus/InputEntry views of the game code:
 * u32 button/last_button/trigger/repeat/release, f32 at 0x20..0x3C, s8 err at 0x43.
 *
 * Two tables of 20 entries follow each other in .bss: HSD_PadMasterStatus (0x8058B0E4, 0x550 bytes) and
 * HSD_PadCopyStatus (0x8058B634; refs/kar_wj name).  Entries 0..3 are the four ports; the pad library views the 16 after
 * them as [4][4] (src/lib HSD_PadStatusSet).  Game code reads HSD_PadCopyStatus[port].
 */

#include "types.h"
#include "dolphin/pad.h"

/*
 * the pad library's own types.
 * Names: refs/kar_wj src/sysdolphin/controller.c + include/sysdolphin/rumble.h, refs/melee baselib/controller.h.
 * Why not melee's HSD_PadMasterStatus[4] / HSD_PadGameStatus[4] / HSD_PadCopyStatus[4]: KAR's .bss has two
 * 20-entry tables (0x550 bytes; HSD_PadCopyStatus is 0x554 in symbols.txt) and no game-status table.  Entries 0..3 are
 * the four ports; 4..19 are the raw per-queue status rows, indexed (port.a + 1) * 4 + port.b, initialised in rows of 4.
 */
typedef enum HSD_FlushType {
    HSD_PAD_FLUSH_QUEUE_MERGE,
    HSD_PAD_FLUSH_QUEUE_THROWAWAY,
    HSD_PAD_FLUSH_QUEUE_LEAVE1,
} HSD_FlushType;

#include "sysdolphin/baselib/controllertypes.h"

typedef struct HSD_PadQueue {
    u8 qnum;
    u8 qread;
    u8 qwrite;
    u8 qcount;
    HSD_PadData* queue;
} HSD_PadQueue;

typedef struct HSD_PadResetTimer {
    s32 state;
    u32 tick;
} HSD_PadResetTimer;

typedef struct HSD_PadPortMap {
    s8 a;
    s8 b;
} HSD_PadPortMap;

typedef struct HSD_PadRumbleListData HSD_PadRumbleListData;

typedef struct RumbleCommand {
    u16 op : 3;
    u16 frame : 13;
} RumbleCommand;

typedef union HSD_Rumble {
    u16 def;
    RumbleCommand command;
} HSD_Rumble;

struct HSD_PadRumbleListData {
    /*0x00*/ HSD_PadRumbleListData* next;
    /*0x04*/ u32 id;
    /*0x08*/ u8 pause;
    /*0x09*/ u8 pri;
    /*0x0A*/ u8 status;
    /*0x0C*/ u16 loop_count;
    /*0x0E*/ u16 wait;
    /*0x10*/ s32 frame;
    /*0x14*/ HSD_Rumble* stack;
    /*0x18*/ HSD_Rumble* listp;
    /*0x1C*/ HSD_Rumble* headp;
};

/* melee's RumbleInfo; with the library's prefix here, because the game has a class RumbleInfo (game/a2d_rumbleinfo.h) and
 * two of its files see both */
typedef struct HSD_RumbleInfo {
    u16 max_list;
    u8 unk2;
    HSD_PadRumbleListData* listdatap;
} HSD_RumbleInfo;

typedef struct HSD_RumbleData {
    u8 last_status;
    u8 status;
    u8 direct_status;
    u16 nb_list;
    HSD_PadRumbleListData* listdatap;
} HSD_RumbleData;

typedef struct PadLibData {
    /*0x00*/ HSD_PadQueue q[2];
    /*0x10*/ u8 qtype;
    /*0x11*/ u8 local_gc_index;
    /*0x12*/ HSD_PadPortMap port[4];
    /*0x1C*/ HSD_PadResetTimer reset[4];
    /*0x3C*/ s32 repeat_start;
    /*0x40*/ s32 repeat_interval;
    /*0x44*/ s8 adc_type;
    /*0x45*/ s8 adc_th;
    /*0x48*/ f32 adc_angle;
    /*0x4C*/ u8 clamp_stickType;
    /*0x4D*/ u8 clamp_stickShift;
    /*0x4E*/ s8 clamp_stickMax;
    /*0x4F*/ s8 clamp_stickMin;
    /*0x50*/ u8 clamp_analogLRShift;
    /*0x51*/ u8 clamp_analogLRMax;
    /*0x52*/ u8 clamp_analogLRMin;
    /*0x53*/ u8 clamp_analogABShift;
    /*0x54*/ u8 clamp_analogABMax;
    /*0x55*/ u8 clamp_analogABMin;
    /*0x56*/ s8 scale_stick;
    /*0x57*/ u8 scale_analogLR;
    /*0x58*/ u8 scale_analogAB;
    /*0x59*/ u8 cross_dir;
    /*0x5A*/ u8 reset_switch_status;
    /*0x5B*/ u8 reset_switch;
    /*0x5C*/ HSD_RumbleInfo rumble_info;
} PadLibData; /* size 0x64 */

typedef struct HSD_PadStatus {
    /* 0x00 */ u32 button;
    /* 0x04 */ u32 last_button;
    /* 0x08 */ u32 trigger;
    /* 0x0C */ u32 repeat;
    /* 0x10 */ u32 release;
    /* 0x14 */ s32 repeat_count;
    /* 0x18 */ s8 stickX;
    /* 0x19 */ s8 stickY;
    /* 0x1A */ s8 subStickX;
    /* 0x1B */ s8 subStickY;
    /* 0x1C */ u8 analogL;
    /* 0x1D */ u8 analogR;
    /* 0x1E */ u8 analogA;
    /* 0x1F */ u8 analogB;
    /* 0x20 */ f32 nml_stickX;
    /* 0x24 */ f32 nml_stickY;
    /* 0x28 */ f32 nml_subStickX;
    /* 0x2C */ f32 nml_subStickY;
    /* 0x30 */ f32 nml_analogL;
    /* 0x34 */ f32 nml_analogR;
    /* 0x38 */ f32 nml_analogA;
    /* 0x3C */ f32 nml_analogB;
    /* 0x40 */ u8 cross_dir;
    /* 0x41 */ u8 reset_hit;
    /* 0x42 */ s8 assigned_port; /* KAR addition: -1 at every reset (controller.c HSD_PadStatusInitN, ..); the port remap
                                * (assign_ports, HSD_PadRenewMappedCopyStatus) stores the port this extra entry was
                                * mapped to; cmreplay.c tests != -1 */
    /* 0x43 */ s8 err;
} HSD_PadStatus; /* size 0x44 */

#ifdef __cplusplus
extern "C" {
#endif
struct HSD_PadData;

extern PadLibData HSD_PadState;               /* melee: HSD_PadLibData */
extern HSD_PadStatus HSD_PadMasterStatus[20];
extern HSD_PadStatus HSD_PadCopyStatus[20];
/* the game indexes the copy table in rows of 4: [0][port] = the four ports, [port.a + 1][port.b] = the queue rows
 * (CSS_airRide_RaceUpdate / CitySelect_FreeJoinInput / the CSS input grabbers) */
#define HSD_PadCopyStatusRows ((HSD_PadStatus(*)[4])HSD_PadCopyStatus)
/* the 16 queue rows alone, [port.a][port.b] (CitySelect_StadiumJoinInput's availability test: the +0x110 folds into
 * the load displacement, where HSD_PadCopyStatusRows[port.a + 1] adds it to the row) */
#define HSD_PadQueueStatus ((HSD_PadStatus(*)[4])&HSD_PadCopyStatus[4])
extern HSD_RumbleData HSD_PadRumbleData[4];    /* melee: HSD_RumbleDataTbl */

void HSD_PadRumblePauseAll(void);
void HSD_PadRumbleUnpauseAll(void);
int HSD_PadRumbleInterpret1(HSD_PadRumbleListData* a, u8* b);
void HSD_PadRumbleInterpret(void);
void HSD_PadRumbleRemoveAll(void);
void HSD_PadRumbleOffN(u8 no);
void HSD_PadRumbleInit(u16 max_list, void* listdatap);

void HSD_PadPollResetSwitch(void);
void HSD_PadReadStatus(HSD_PadData* now);
void HSD_PadPushRawQueue(int n, HSD_PadQueue* q, struct HSD_PadData* queue, struct HSD_PadData* now, int err_check);
void HSD_PadResetRawErrorChannels(HSD_PadData* now);
void HSD_PadPushPrimaryRawQueue(HSD_PadData* now, int err_check);
void HSD_PadInit(u8 qnum, HSD_PadData* queue0, HSD_PadData* queue1, u16 nb_list, void* listdatap);
void HSD_PadFlushMappedQueue(s32 ftype);
void HSD_PadRenewMasterStatusFromQueue(int count, HSD_PadQueue* p, struct HSD_PadData* queue, HSD_PadStatus* mp);
void HSD_PadRenewMasterStatus(void);
void HSD_PadRenewMappedMasterStatus(void);
void HSD_PadCopyStatusWithRepeat(int n, HSD_PadStatus* mp, HSD_PadStatus* cp);

struct HSD_PadData;
u8 HSD_PadGetRawQueueCount(void);
u8 HSD_PadGetMappedRawQueueCount(void);
BOOL HSD_PadGetResetSwitch(void);
void HSD_PadPushMappedRawQueue(struct HSD_PadData* now, int err_check);
void HSD_PadFlushQueue(int ftype);

void HSD_PadReset(void);
void HSD_PadClearMasterStatus(void);
void HSD_PadClearMappedMasterStatus(void);
void HSD_PadClearCopyStatus(void);
void HSD_PadClearMappedCopyStatus(void);
void HSD_PadRumbleRemove(u8 no);
void HSD_PadRumbleOffH(u8 no);
void HSD_PadRumbleOn(u8 no);
void HSD_PadRenewCopyStatus(void);
void HSD_PadRenewMappedCopyStatus(void);
int HSD_PadRumbleAdd(u8 no, int id, int frame, u8 pri, void* listp);
void HSD_PadRumbleRemoveId(u8 no, u32 id);
#ifdef __cplusplus
}
#endif

#endif
