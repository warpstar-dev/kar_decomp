#include "types.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/pad.h"
#include "dolphin/os/OSInterrupt.h"
#include "msl/string.h"
#include "dolphin/os.h"
#include "dolphin/si.h"


#define PAD_CHAN0_BIT 0x80000000

#define PAD_CHAN1_BIT 0x40000000

#define PAD_CHAN2_BIT 0x20000000

#define PAD_CHAN3_BIT 0x10000000

#define SI_MAX_CHAN 4

#define SI_ERROR_UNDER_RUN 0x0001

#define SI_ERROR_OVER_RUN 0x0002

#define SI_ERROR_COLLISION 0x0004

#define SI_ERROR_NO_RESPONSE 0x0008

#define SI_ERROR_WRST 0x0010

#define SI_ERROR_RDST 0x0020

#define SI_ERROR_BUSY 0x0080

#define SI_TYPE_MASK 0x18000000u

#define SI_TYPE_N64 0x00000000u

#define SI_TYPE_GC 0x08000000u

#define SI_GC_WIRELESS 0x80000000

#define SI_GC_NOMOTOR 0x20000000

#define SI_GC_STANDARD 0x01000000

#define SI_WIRELESS_RECEIVED 0x40000000

#define SI_WIRELESS_IR 0x04000000

#define SI_WIRELESS_STATE 0x02000000

#define SI_WIRELESS_ORIGIN 0x00200000

#define SI_WIRELESS_FIX_ID 0x00100000

#define SI_WIRELESS_TYPE 0x000f0000

#define SI_WIRELESS_LITE_MASK 0x000c0000

#define SI_WIRELESS_LITE 0x00040000

#define SI_WIRELESS_CONT_MASK 0x00080000

#define SI_WIRELESS_CONT 0x00000000

#define SI_WIRELESS_ID 0x00c0ff00

#define SI_WIRELESS_TYPE_ID (SI_WIRELESS_TYPE | SI_WIRELESS_ID)

#define SI_GC_CONTROLLER (SI_TYPE_GC | SI_GC_STANDARD)

#define SI_GC_RECEIVER (SI_TYPE_GC | SI_GC_WIRELESS)

#define SI_GC_WAVEBIRD (SI_TYPE_GC | SI_GC_WIRELESS | SI_GC_STANDARD | SI_WIRELESS_STATE | SI_WIRELESS_FIX_ID)

#define PAD_SPEC_0 0

#define PAD_SPEC_1 1

#define PAD_SPEC_2 2

#define PAD_SPEC_3 3

#define PAD_SPEC_4 4

#define PAD_SPEC_5 5

#define PAD_ERR_NONE 0

#define PAD_ERR_NO_CONTROLLER -1

#define PAD_ERR_NOT_READY -2

#define PAD_ERR_TRANSFER -3

#define PAD_MOTOR_STOP 0

#define PAD_MOTOR_RUMBLE 1

#define PAD_MOTOR_STOP_HARD 2



































const char* __PADVersion = "<< Dolphin SDK - PAD\trelease build: Sep  5 2002 05:34:02 (0x2301) >>";


s32 ResettingChan = 32;
u32 XPatchBits = PAD_CHAN0_BIT | PAD_CHAN1_BIT | PAD_CHAN2_BIT | PAD_CHAN3_BIT;
u32 AnalogMode = 0x300;
u32 Spec = 5;
void (*MakeStatus)(s32, PADStatus*, u32*) = SPEC2_MakeStatus;
u32 CmdReadOrigin = 0x41000000;
u32 CmdCalibrate = 0x42000000;








static BOOL Initialized;
static u32 EnabledBits;
static u32 ResettingBits;
static u32 RecalibrateBits;
static u32 WaitingBits;
static u32 CheckingBits;
static u32 PendingBits;
static PADSamplingCallback SamplingCallback;
static BOOL recalibrated;
u32 __PADSpec;










static u32 Type[4];
static PADStatus Origin[4];
static u32 CmdProbeDevice[4];

u16 __OSWirelessPadFixMode : 0x800030E0;

static void PADTypeAndStatusCallback(s32 chan, u32 type);
static inline void DoReset(void)
{
    u32 chanBit;

    ResettingChan = __cntlzw(ResettingBits);
    if (ResettingChan != 32) {
        chanBit = PAD_CHAN0_BIT >> ResettingChan;
        ResettingBits &= ~chanBit;
        memset(&Origin[ResettingChan], 0, sizeof(PADStatus));
        SIGetTypeAsync(ResettingChan, PADTypeAndStatusCallback);
    }
}

static inline void PADEnable(s32 chan)
{
    u32 cmd;
    u32 chanBit;
    u32 data[2];

    chanBit = PAD_CHAN0_BIT >> chan;
    EnabledBits |= chanBit;
    SIGetResponse(chan, &data);
    cmd = (AnalogMode | 0x400000);
    SISetCommand(chan, cmd);
    SIEnablePolling(EnabledBits);
}

static inline void PADDisable(s32 chan)
{
    BOOL enabled;
    u32 chanBit;

    enabled = OSDisableInterrupts();
    chanBit = PAD_CHAN0_BIT >> chan;
    SIDisablePolling(chanBit);
    EnabledBits &= ~chanBit;
    WaitingBits &= ~chanBit;
    CheckingBits &= ~chanBit;
    PendingBits &= ~chanBit;
    OSSetWirelessID(chan, 0);
    OSRestoreInterrupts(enabled);
}

#define PAD_BUTTON_LEFT 0x0001

#define PAD_BUTTON_RIGHT 0x0002

#define PAD_BUTTON_DOWN 0x0004

#define PAD_BUTTON_UP 0x0008

#define PAD_TRIGGER_Z 0x0010

#define PAD_TRIGGER_R 0x0020

#define PAD_TRIGGER_L 0x0040

#define PAD_BUTTON_A 0x0100

#define PAD_BUTTON_B 0x0200

#define PAD_BUTTON_X 0x0400

#define PAD_BUTTON_Y 0x0800

#define PAD_BUTTON_MENU 0x1000

#define PAD_BUTTON_START 0x1000

#define PAD_ALL                                                               \
    (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_DOWN | PAD_BUTTON_UP |   \
     PAD_TRIGGER_Z | PAD_TRIGGER_R | PAD_TRIGGER_L | PAD_BUTTON_A |           \
     PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_BUTTON_MENU | 0x2000 |  \
     0x0080)

static void UpdateOrigin(s32 chan)
{
    PADStatus* origin;
    u32 mode;
    u32 bit;

    origin = &Origin[chan];
    mode = AnalogMode & 0x00000700u;
    bit = PAD_CHAN0_BIT >> chan;
    switch (mode) {
    case 0x00000000u:
    case 0x00000500u:
    case 0x00000600u:
    case 0x00000700u:
        origin->triggerLeft &= ~15;
        origin->triggerRight &= ~15;
        origin->analogA &= ~15;
        origin->analogB &= ~15;
        break;
    case 0x00000100u:
        origin->substickX &= ~15;
        origin->substickY &= ~15;
        origin->analogA &= ~15;
        origin->analogB &= ~15;
        break;
    case 0x00000200u:
        origin->substickX &= ~15;
        origin->substickY &= ~15;
        origin->triggerLeft &= ~15;
        origin->triggerRight &= ~15;
        break;
    case 0x00000300u:
        break;
    case 0x00000400u:
        break;
    }

    origin->stickX -= 128;
    origin->stickY -= 128;
    origin->substickX -= 128;
    origin->substickY -= 128;
    if ((XPatchBits & bit) && origin->stickX > 0x40 &&
        (SIGetType(chan) & 0xFFFF0000) == 0x9000000)
    {
        origin->stickX = 0U;
    }
}

static void PADOriginCallback(s32 chan, u32 error, OSContext* context)
{
    if (!(error & (SI_ERROR_UNDER_RUN | SI_ERROR_OVER_RUN |
                   SI_ERROR_NO_RESPONSE | SI_ERROR_COLLISION)))
    {
        UpdateOrigin(ResettingChan);
        PADEnable(ResettingChan);
    }
    DoReset();
}

static void PADOriginUpdateCallback(s32 chan, u32 error, OSContext* context)
{
    if (!(EnabledBits & (PAD_CHAN0_BIT >> chan))) {
        return;
    }

    if (!(error & (SI_ERROR_UNDER_RUN | SI_ERROR_OVER_RUN |
                   SI_ERROR_NO_RESPONSE | SI_ERROR_COLLISION)))
    {
        UpdateOrigin(chan);
    }

    if (error & SI_ERROR_NO_RESPONSE) {
        PADDisable(chan);
    }
}

static void PADProbeCallback(s32 chan, u32 error, OSContext* context)
{
    if (!(error & (SI_ERROR_UNDER_RUN | SI_ERROR_OVER_RUN |
                   SI_ERROR_NO_RESPONSE | SI_ERROR_COLLISION)))
    {
        PADEnable(ResettingChan);
        WaitingBits |= PAD_CHAN0_BIT >> ResettingChan;
    }
    DoReset();
}

static void PADTypeAndStatusCallback(s32 chan, u32 type)
{
    u32 chanBit;
    u32 recalibrate;
    BOOL rc = TRUE;
    u32 error;

    chanBit = PAD_CHAN0_BIT >> ResettingChan;
    error = type & 0xFF;
    recalibrate = RecalibrateBits & chanBit;
    RecalibrateBits &= ~chanBit;

    if (error & (SI_ERROR_UNDER_RUN | SI_ERROR_OVER_RUN | SI_ERROR_NO_RESPONSE | SI_ERROR_COLLISION)) {
        DoReset();
        return;
    }

    type &= ~0xFF;
    Type[ResettingChan] = type;

    if ((type & SI_TYPE_MASK) != SI_TYPE_GC || !(type & SI_GC_STANDARD)) {
        DoReset();
        return;
    }

    if (Spec < PAD_SPEC_2) {
        PADEnable(ResettingChan);
        DoReset();
        return;
    }

    if (!(type & SI_GC_WIRELESS) || (type & SI_WIRELESS_IR)) {
        if (recalibrate) {
            rc = SITransfer(ResettingChan, &CmdCalibrate, 3, &Origin[ResettingChan], 10,
                            PADOriginCallback, 0);
        } else {
            rc = SITransfer(ResettingChan, &CmdReadOrigin, 1, &Origin[ResettingChan], 10,
                            PADOriginCallback, 0);
        }
    } else if ((type & SI_WIRELESS_FIX_ID) && (type & SI_WIRELESS_CONT_MASK) == SI_WIRELESS_CONT &&
               !(type & SI_WIRELESS_LITE)) {
        if (type & SI_WIRELESS_RECEIVED) {
            rc = SITransfer(ResettingChan, &CmdReadOrigin, 1, &Origin[ResettingChan], 10,
                            PADOriginCallback, 0);
        } else {
            rc = SITransfer(ResettingChan, &CmdProbeDevice[ResettingChan], 3,
                            &Origin[ResettingChan], 8, PADProbeCallback, 0);
        }
    }
    if (!rc) {
        PendingBits |= chanBit;
        DoReset();
        return;
    }
}

static void PADReceiveCheckCallback(s32 chan, u32 error)
{
    u32 type;
    u32 chanBit;

    chanBit = PAD_CHAN0_BIT >> chan;
    if (EnabledBits & chanBit) {
        WaitingBits &= ~chanBit;
        CheckingBits &= ~chanBit;
        type = error & ~0xFF;
        if (!(error & (SI_ERROR_UNDER_RUN | SI_ERROR_OVER_RUN | SI_ERROR_NO_RESPONSE | SI_ERROR_COLLISION)) &&
            (type & SI_GC_WIRELESS) && (type & SI_WIRELESS_FIX_ID) && (type & SI_WIRELESS_RECEIVED) &&
            !(type & SI_WIRELESS_IR) && (type & SI_WIRELESS_CONT_MASK) == SI_WIRELESS_CONT &&
            !(type & SI_WIRELESS_LITE))
        {
            SITransfer(chan, &CmdReadOrigin, 1, &Origin[chan], 10, PADOriginUpdateCallback, 0);
        } else {
            PADDisable(chan);
        }
    }
}

BOOL PADReset(u32 mask)
{
    BOOL enabled;
    u32 disableBits;

    enabled = OSDisableInterrupts();
    mask |= PendingBits;
    PendingBits = 0;
    mask &= ~(WaitingBits | CheckingBits);
    ResettingBits |= mask;
    disableBits = ResettingBits & EnabledBits;
    EnabledBits &= ~mask;

    if (Spec == PAD_SPEC_4) {
        RecalibrateBits |= mask;
    }

    SIDisablePolling(disableBits);

    if (ResettingChan == 32) {
        DoReset();
    }

    OSRestoreInterrupts(enabled);
    return TRUE;
}

u8 GameChoice : 0x800030E3;

BOOL PADRecalibrate(u32 mask)
{
    BOOL enabled;
    u32 disableBits;

    enabled = OSDisableInterrupts();
    mask |= PendingBits;
    PendingBits = 0;
    mask &= ~(WaitingBits | CheckingBits);
    ResettingBits |= mask;
    disableBits = ResettingBits & EnabledBits;
    EnabledBits &= ~mask;

    if (!(GameChoice & 0x40)) {
        RecalibrateBits |= mask;
    }

    SIDisablePolling(disableBits);

    if (ResettingChan == 32) {
        DoReset();
    }

    OSRestoreInterrupts(enabled);
    return TRUE;
}





static BOOL OnReset(BOOL final);
static OSResetFunctionInfo ResetFunctionInfo = { OnReset, 127, NULL, NULL };



BOOL PADInit(void)
{
    s32 chan;

    if (Initialized) {
        return TRUE;
    }

    OSRegisterVersion(__PADVersion);

    if (__PADSpec) {
        PADSetSpec(__PADSpec);
    }

    Initialized = TRUE;

    if (__PADFixBits != 0) {
        s64 time = OSGetTime();
        __OSWirelessPadFixMode = (u16)((((time) & 0xffff) + ((time >> 16) & 0xffff) +
                                        ((time >> 32) & 0xffff) + ((time >> 48) & 0xffff)) & 0x3fffu);
        RecalibrateBits = PAD_CHAN0_BIT | PAD_CHAN1_BIT | PAD_CHAN2_BIT | PAD_CHAN3_BIT;
    }

    for (chan = 0; chan < SI_MAX_CHAN; ++chan) {
        CmdProbeDevice[chan] = (0x4D << 24) | (chan << 22) | ((__OSWirelessPadFixMode & 0x3fffu) << 8);
    }

    SIRefreshSamplingRate();
    OSRegisterResetFunction(&ResetFunctionInfo);

    return PADReset(PAD_CHAN0_BIT | PAD_CHAN1_BIT | PAD_CHAN2_BIT | PAD_CHAN3_BIT);
}

u32 PADRead(struct PADStatus* status)
{
    unsigned long data[2];
    int enabled = OSDisableInterrupts();
    unsigned long chanBit;
    long chan;
    u8 _[4];

    u32 result = 0;

    for (chan = 0; chan < 4; chan++, status++) {
        chanBit = 0x80000000 >> chan;

        if (PendingBits & chanBit) {
            PADReset(0);
            status->err = -2;
            memset(status, 0, 0xA);
        } else if ((ResettingBits & chanBit) || (ResettingChan == chan)) {
            status->err = -2;
            memset(status, 0, 0xA);
        } else if (!(EnabledBits & chanBit)) {
            status->err = -1;
            memset(status, 0, 0xA);
        } else if (SIIsChanBusy(chan)) {
            status->err = -3;
            memset(status, 0, 0xA);
        } else {
            if (SIGetStatus(chan) & 8) {
                SIGetResponse(chan, &data);
                if (WaitingBits & chanBit) {
                    status->err = 0;
                    memset(status, 0, 0xA);
                    if (!(CheckingBits & chanBit)) {
                        CheckingBits |= chanBit;
                        SIGetTypeAsync(chan, PADReceiveCheckCallback);
                    }
                } else {
                    PADDisable(chan);
                    status->err = -1;
                    memset(status, 0, 0xA);
                }
            } else {
                int tmp = (SIGetType(chan) & 0x20000000);
                if (!tmp) {
                    result |= chanBit;
                }
                if (!SIGetResponse(chan, &data)) {
                    status->err = -3;
                    memset(status, 0, 0xA);
                } else {
                    if (data[0] & 0x80000000) {
                        status->err = -3;
                        memset(status, 0, 0xA);
                    } else {
                        MakeStatus(chan, status, data);
                        if (status->button & 0x2000) {
                            status->err = -3;
                            memset(status, 0, 0xA);
                            SITransfer(chan, &CmdReadOrigin, 1, &Origin[chan],
                                       0xA, PADOriginUpdateCallback, 0);
                        } else {
                            status->err = 0;
                            status->button &= 0xFFFFFF7F;
                        }
                    }
                }
            }
        }
    }

    OSRestoreInterrupts(enabled);
    return result;
}


void PADSetSamplingRate(u32 msec)
{
    SISetSamplingRate(msec);
}

void PADControlMotor(s32 chan, u32 command)
{
    BOOL enabled;
    u32 chanBit;

    enabled = OSDisableInterrupts();
    chanBit = PAD_CHAN0_BIT >> chan;
    if ((EnabledBits & chanBit) && !(SIGetType(chan) & 0x20000000)) {
        if (Spec < PAD_SPEC_2 && command == PAD_MOTOR_STOP_HARD) {
            command = PAD_MOTOR_STOP;
        }
        SISetCommand(chan, (0x40 << 16) | AnalogMode | (command & (0x00000001 | 0x00000002)));
        SITransferCommands();
    }
    OSRestoreInterrupts(enabled);
}

static void SPEC0_MakeStatus(s32 chan, PADStatus* status, u32 data[2]);
static void SPEC1_MakeStatus(s32 chan, PADStatus* status, u32 data[2]);
void PADSetSpec(u32 spec)
{
    __PADSpec = 0;
    switch (spec) {
    case PAD_SPEC_0:
        MakeStatus = SPEC0_MakeStatus;
        break;
    case PAD_SPEC_1:
        MakeStatus = SPEC1_MakeStatus;
        break;
    case PAD_SPEC_2:
    case PAD_SPEC_3:
    case PAD_SPEC_4:
    case PAD_SPEC_5:
        MakeStatus = SPEC2_MakeStatus;
        break;
    }
    Spec = spec;
}

static void SPEC0_MakeStatus(s32 chan, PADStatus* status, u32 data[2])
{
    status->button = 0;
    status->button |= ((data[0] >> 16) & 0x0008) ? PAD_BUTTON_A : 0;
    status->button |= ((data[0] >> 16) & 0x0020) ? PAD_BUTTON_B : 0;
    status->button |= ((data[0] >> 16) & 0x0100) ? PAD_BUTTON_X : 0;
    status->button |= ((data[0] >> 16) & 0x0001) ? PAD_BUTTON_Y : 0;
    status->button |= ((data[0] >> 16) & 0x0010) ? PAD_BUTTON_START : 0;
    status->stickX = (s8) (data[1] >> 16);
    status->stickY = (s8) (data[1] >> 24);
    status->substickX = (s8) (data[1]);
    status->substickY = (s8) (data[1] >> 8);
    status->triggerLeft = (u8) (data[0] >> 8);
    status->triggerRight = (u8) data[0];
    status->analogA = 0;
    status->analogB = 0;
    if (170 <= status->triggerLeft) {
        status->button |= PAD_TRIGGER_L;
    }
    if (170 <= status->triggerRight) {
        status->button |= PAD_TRIGGER_R;
    }
    status->stickX -= 128;
    status->stickY -= 128;
    status->substickX -= 128;
    status->substickY -= 128;
}

static void SPEC1_MakeStatus(s32 chan, PADStatus* status, u32 data[2])
{
    status->button = 0;
    status->button |= ((data[0] >> 16) & 0x0080) ? PAD_BUTTON_A : 0;
    status->button |= ((data[0] >> 16) & 0x0100) ? PAD_BUTTON_B : 0;
    status->button |= ((data[0] >> 16) & 0x0020) ? PAD_BUTTON_X : 0;
    status->button |= ((data[0] >> 16) & 0x0010) ? PAD_BUTTON_Y : 0;
    status->button |= ((data[0] >> 16) & 0x0200) ? PAD_BUTTON_START : 0;

    status->stickX = (s8) (data[1] >> 16);
    status->stickY = (s8) (data[1] >> 24);
    status->substickX = (s8) (data[1]);
    status->substickY = (s8) (data[1] >> 8);

    status->triggerLeft = (u8) (data[0] >> 8);
    status->triggerRight = (u8) data[0];

    status->analogA = 0;
    status->analogB = 0;

    if (170 <= status->triggerLeft) {
        status->button |= PAD_TRIGGER_L;
    }
    if (170 <= status->triggerRight) {
        status->button |= PAD_TRIGGER_R;
    }

    status->stickX -= 128;
    status->stickY -= 128;
    status->substickX -= 128;
    status->substickY -= 128;
}

static inline s8 ClampS8(s8 var, s8 org)
{
    if (0 < org) {
        s8 min = (s8) (-128 + org);
        if (var < min) {
            var = min;
        }
    } else if (org < 0) {
        s8 max = (s8) (127 + org);
        if (max < var) {
            var = max;
        }
    }
    return var -= org;
}

static inline u8 ClampU8(u8 var, u8 org)
{
    if (var < org) {
        var = org;
    }
    return var -= org;
}

void SPEC2_MakeStatus(s32 chan, PADStatus* status, u32 data[2])
{
    PADStatus* origin;

    status->button = (u16) ((data[0] >> 16) & PAD_ALL);
    status->stickX = (s8) (data[0] >> 8);
    status->stickY = (s8) (data[0]);

    switch (AnalogMode & 0x00000700) {
    case 0x00000000:
    case 0x00000500:
    case 0x00000600:
    case 0x00000700:
        status->substickX = (s8) (data[1] >> 24);
        status->substickY = (s8) (data[1] >> 16);
        status->triggerLeft = (u8) (((data[1] >> 12) & 0x0f) << 4);
        status->triggerRight = (u8) (((data[1] >> 8) & 0x0f) << 4);
        status->analogA = (u8) (((data[1] >> 4) & 0x0f) << 4);
        status->analogB = (u8) (((data[1] >> 0) & 0x0f) << 4);
        break;
    case 0x00000100:
        status->substickX = (s8) (((data[1] >> 28) & 0x0f) << 4);
        status->substickY = (s8) (((data[1] >> 24) & 0x0f) << 4);
        status->triggerLeft = (u8) (data[1] >> 16);
        status->triggerRight = (u8) (data[1] >> 8);
        status->analogA = (u8) (((data[1] >> 4) & 0x0f) << 4);
        status->analogB = (u8) (((data[1] >> 0) & 0x0f) << 4);
        break;
    case 0x00000200:
        status->substickX = (s8) (((data[1] >> 28) & 0x0f) << 4);
        status->substickY = (s8) (((data[1] >> 24) & 0x0f) << 4);
        status->triggerLeft = (u8) (((data[1] >> 20) & 0x0f) << 4);
        status->triggerRight = (u8) (((data[1] >> 16) & 0x0f) << 4);
        status->analogA = (u8) (data[1] >> 8);
        status->analogB = (u8) (data[1] >> 0);
        break;
    case 0x00000300:
        status->substickX = (s8) (data[1] >> 24);
        status->substickY = (s8) (data[1] >> 16);
        status->triggerLeft = (u8) (data[1] >> 8);
        status->triggerRight = (u8) (data[1] >> 0);
        status->analogA = 0;
        status->analogB = 0;
        break;
    case 0x00000400:
        status->substickX = (s8) (data[1] >> 24);
        status->substickY = (s8) (data[1] >> 16);
        status->triggerLeft = 0;
        status->triggerRight = 0;
        status->analogA = (u8) (data[1] >> 8);
        status->analogB = (u8) (data[1] >> 0);
        break;
    }

    status->stickX -= 128;
    status->stickY -= 128;
    status->substickX -= 128;
    status->substickY -= 128;

    origin = &Origin[chan];
    status->stickX = ClampS8(status->stickX, origin->stickX);
    status->stickY = ClampS8(status->stickY, origin->stickY);
    status->substickX = ClampS8(status->substickX, origin->substickX);
    status->substickY = ClampS8(status->substickY, origin->substickY);
    status->triggerLeft = ClampU8(status->triggerLeft, origin->triggerLeft);
    status->triggerRight = ClampU8(status->triggerRight, origin->triggerRight);
}


static inline BOOL PADSync(void)
{
    return ResettingBits == 0 && ResettingChan == 32 && !SIBusy();
}

static BOOL OnReset(BOOL final)
{
    BOOL sync;

    if (SamplingCallback) {
        PADSetSamplingCallback(NULL);
    }

    if (!final) {
        sync = PADSync();
        if (!recalibrated && sync) {
            recalibrated = PADRecalibrate(PAD_CHAN0_BIT | PAD_CHAN1_BIT | PAD_CHAN2_BIT | PAD_CHAN3_BIT);
            return FALSE;
        }
        return sync;
    } else {
        recalibrated = FALSE;
    }

    return TRUE;
}

static void SamplingHandler(s16 interrupt, OSContext* context)
{
    OSContext exceptionContext;

    if (SamplingCallback) {
        OSClearContext(&exceptionContext);
        OSSetCurrentContext(&exceptionContext);
        SamplingCallback();
        OSClearContext(&exceptionContext);
        OSSetCurrentContext(context);
    }
}

PADSamplingCallback PADSetSamplingCallback(PADSamplingCallback callback)
{
    PADSamplingCallback prev;

    prev = SamplingCallback;
    SamplingCallback = callback;
    if (callback) {
        SIRegisterPollingHandler(SamplingHandler);
    } else {
        SIUnregisterPollingHandler(SamplingHandler);
    }
    return prev;
}

BOOL __PADDisableRecalibration(BOOL disable)
{
    BOOL enabled;
    BOOL prev;

    enabled = OSDisableInterrupts();
    prev = (GameChoice & 0x40) ? TRUE : FALSE;
    GameChoice &= 0xBF;
    if (disable) {
        GameChoice |= 0x40;
    }
    OSRestoreInterrupts(enabled);
    return prev;
}
