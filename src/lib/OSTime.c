#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os.h"

asm s64 OSGetTime(void)
{
    nofralloc
jump:
    mftbu r3
    mftb r4
    mftbu r5
    cmpw r3, r5
    bne jump
    blr
}

asm u32 OSGetTick(void)
{
    nofralloc
    mftb r3
    blr
}


s64 __OSGetSystemTime(void)
{
    int enabled;
    s64* timeAdjustAddr;
    s64 result;

    timeAdjustAddr = (s64*) 0x800030D8;
    enabled = OSDisableInterrupts();

    result = OSGetTime() + *timeAdjustAddr;
    OSRestoreInterrupts(enabled);
    return result;
}


s64 __OSTimeToSystemTime(s64 time)
{
    int enabled;
    s64* timeAdjustAddr;
    s64 sysTime;
    u8 _[4];

    timeAdjustAddr = (s64*) 0x800030D8;
    enabled = OSDisableInterrupts();
    sysTime = *timeAdjustAddr + time;
    OSRestoreInterrupts(enabled);
    return sysTime;
}


u32 __OSBusClock : 0x800000F8;

#define OS_BUS_CLOCK __OSBusClock
#define OS_TIME_SPEED (OS_BUS_CLOCK / 4)
#define OS_TICKS_TO_SEC(x) ((x) / (OS_TIME_SPEED))
#define ASSERTLINE(line, cond) (void) 0

#define OS_TICKS_TO_MSEC(x) ((x) / (OS_TIME_SPEED / 1000))
#define OS_TICKS_TO_USEC(x) (((x) * 8) / (OS_TIME_SPEED / 125000))
#define OS_SEC_TO_TICKS(x) ((x) * (OS_TIME_SPEED))
#define USEC_MAX 1000
#define MSEC_MAX 1000
#define MONTH_MAX 12
#define WEEK_DAY_MAX 7
#define YEAR_DAY_MAX 365
#define SECS_IN_MIN 60
#define SECS_IN_HOUR (SECS_IN_MIN * 60)
#define SECS_IN_DAY (SECS_IN_HOUR * 24)
#define BIAS 0xB2575

static int YearDays[MONTH_MAX] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
static int LeapYearDays[MONTH_MAX] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };

static inline int IsLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static inline int GetLeapDays(int year)
{
    ASSERTLINE(260, 0 <= year);

    if (year < 1) {
        return 0;
    }
    return (year + 3) / 4 - (year - 1) / 100 + (year - 1) / 400;
}

static void GetDates(int days, OSCalendarTime* td)
{
    int year;
    int n;
    int month;
    int* md;

    ASSERTLINE(285, 0 <= days);

    td->wday = (days + 6) % WEEK_DAY_MAX;

    for (year = days / YEAR_DAY_MAX;
         days < (n = year * YEAR_DAY_MAX + GetLeapDays(year)); year--)
    {
        ;
    }

    days -= n;
    td->year = year;
    td->yday = days;

    md = IsLeapYear(year) ? LeapYearDays : YearDays;
    for (month = MONTH_MAX; days < md[--month];) {
        ;
    }
    td->mon = month;
    td->mday = days - md[month] + 1;
}


void OSTicksToCalendarTime(s64 ticks, OSCalendarTime* td)
{
    int days;
    int secs;
    s64 d;

    d = ticks % OS_SEC_TO_TICKS(1);
    if (d < 0) {
        d += OS_SEC_TO_TICKS(1);
        ASSERTLINE(330, 0 <= d);
    }

    td->usec = OS_TICKS_TO_USEC(d) % USEC_MAX;
    td->msec = OS_TICKS_TO_MSEC(d) % MSEC_MAX;

    ASSERTLINE(334, 0 <= td->usec);
    ASSERTLINE(335, 0 <= td->msec);

    ticks -= d;

    days = (OS_TICKS_TO_SEC(ticks) / SECS_IN_DAY) + BIAS;
    secs = OS_TICKS_TO_SEC(ticks) % SECS_IN_DAY;
    if (secs < 0) {
        days -= 1;
        secs += SECS_IN_DAY;
        ASSERTLINE(349, 0 <= secs);
    }

    GetDates(days, td);
    td->hour = secs / 60 / 60;
    td->min = secs / 60 % 60;
    td->sec = secs % 60;
}
