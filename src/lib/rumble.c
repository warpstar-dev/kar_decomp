#include "types.h"

#include "sysdolphin/baselib/controller.h"

#include "dolphin/os/OSInterrupt.h"

#include "dolphin/pad.h"
#include "sysdolphin/baselib/spline.h"

static HSD_RumbleData HSD_DefaultRumbleData = { 0, 0, 0, 0, NULL };

/* the port's console and its rumble slot there: both take the port signed */
static inline BOOL padIsLocal(s8 no)
{
    return HSD_PadState.local_gc_index == HSD_PadState.port[no].a;
}

static inline s32 padGetIndex(s8 no)
{
    return HSD_PadState.port[no].b;
}

void HSD_PadRumbleOn(u8 no)
{
    if (padIsLocal(no)) {
        BOOL intr = OSDisableInterrupts();
        HSD_RumbleData* rp = &HSD_PadRumbleData[padGetIndex(no)];

        rp->direct_status = 2;
        OSRestoreInterrupts(intr);
    }
}

void HSD_PadRumbleOffH(u8 no)
{
    if (padIsLocal(no)) {
        BOOL intr = OSDisableInterrupts();
        HSD_RumbleData* rp = &HSD_PadRumbleData[padGetIndex(no)];

        rp->direct_status = 1;
        OSRestoreInterrupts(intr);
    }
}

void HSD_PadRumbleOffN(u8 no)
{
    if (padIsLocal(no)) {
        BOOL intr = OSDisableInterrupts();
        HSD_RumbleData* rp = &HSD_PadRumbleData[padGetIndex(no)];

        rp->direct_status = 0;
        OSRestoreInterrupts(intr);
    }
}

static inline void HSD_PadRumbleFreeI(HSD_RumbleData* a, HSD_PadRumbleListData* listdatap)
{
    HSD_RumbleInfo* r6 = &HSD_PadState.rumble_info;
    HSD_PadRumbleListData** r5 = &a->listdatap;

    while ((*r5) != listdatap) {
        r5 = &(*r5)->next;
    }
    *r5 = listdatap->next;
    a->nb_list--;
    listdatap->next = r6->listdatap;
    r6->listdatap = listdatap;
}

void HSD_PadRumbleRemove(u8 no)
{
    if (padIsLocal(no)) {
        BOOL intr = OSDisableInterrupts();
        HSD_RumbleData* rp = &HSD_PadRumbleData[padGetIndex(no)];
        HSD_PadRumbleListData* lp = rp->listdatap;

        while (lp != NULL) {
            HSD_PadRumbleListData* next = lp->next;
            HSD_PadRumbleFreeI(rp, lp);
            lp = next;
        }
        OSRestoreInterrupts(intr);
    }
}

void HSD_PadRumbleRemoveAll(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        HSD_PadRumbleRemove(i);
    }
}

void HSD_PadRumbleRemoveId(u8 no, u32 id)
{
    if (padIsLocal(no)) {
        BOOL intr = OSDisableInterrupts();
        HSD_RumbleData* rp = &HSD_PadRumbleData[padGetIndex(no)];
        HSD_PadRumbleListData* lp = rp->listdatap;

        while (lp != NULL) {
            HSD_PadRumbleListData* next = lp->next;
            if (lp->id == id) {
                HSD_PadRumbleFreeI(rp, lp);
            }
            lp = next;
        }
        OSRestoreInterrupts(intr);
    }
}

static inline void HSD_PadRumblePauseI(u8 no, int status)
{
    if (padIsLocal(no)) {
        BOOL intr = OSDisableInterrupts();
        HSD_PadRumbleListData* lp = HSD_PadRumbleData[padGetIndex(no)].listdatap;

        while (lp != NULL) {
            HSD_PadRumbleListData* next = lp->next;
            lp->pause = status;
            lp = next;
        }
        OSRestoreInterrupts(intr);
    }
}

void HSD_PadRumblePauseAll(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        HSD_PadRumblePauseI(i, 1);
    }
}

void HSD_PadRumbleUnpauseAll(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        HSD_PadRumblePauseI(i, 0);
    }
}

int HSD_PadRumbleAdd(u8 no, int id, int frame, u8 pri, void* listp)
{
    int r29 = 0;
    BOOL intr;
    HSD_PadRumbleListData* r5;
    HSD_RumbleData* r30;
    HSD_PadRumbleListData** pp;
    HSD_PadRumbleListData* r7;
    HSD_RumbleInfo* r31 = &HSD_PadState.rumble_info;

    if (padIsLocal(no)) {
        intr = OSDisableInterrupts();
        r30 = &HSD_PadRumbleData[padGetIndex(no)];
        r7 = r31->listdatap;
        if (r7 != NULL && r30->nb_list < r31->max_list) {
            r31->listdatap = r7->next;
            r7->id = id;
            r7->pause = 0;
            r7->pri = pri;
            r7->status = 0;
            r7->loop_count = 0;
            r7->wait = 0;
            r7->frame = frame;
            r7->stack = NULL;
            r7->headp = listp;
            r7->listp = listp;
            pp = &r30->listdatap;
            while ((r5 = *pp) != NULL && r5->pri <= r7->pri) {
                pp = &r5->next;
            }
            r7->next = r5;
            *pp = r7;
            r30->nb_list++;
            r29 = 1;
        }
        OSRestoreInterrupts(intr);
    }
    return r29;
}

int HSD_PadRumbleInterpret1(HSD_PadRumbleListData* a, u8* b)
{
    if (a->pause == 1) {
        return 0;
    }
    while (a->wait == 0) {
        switch (a->listp->command.op) {
        case 0:
            if (a->frame == -2) {
                return 1;
            }
            a->listp = a->headp;
            break;
        case 1:
            a->status = 2;
            a->wait = a->listp->command.frame;
            a->listp++;
            break;
        case 2:
            a->status = 1;
            a->wait = a->listp->command.frame;
            a->listp++;
            break;
        case 3:
            a->status = 0;
            a->wait = a->listp->command.frame;
            a->listp++;
            break;
        case 4:
            a->loop_count = a->listp->command.frame;
            a->listp++;
            a->stack = a->listp;
            break;
        case 5:
            if (--a->loop_count != 0) {
                a->listp = a->stack;
            } else {
                a->listp++;
            }
            break;
        }
    }
    *b = a->status;
    a->wait--;
    if (a->frame != -1 && a->frame != -2) {
        if (--a->frame == 0) {
            return 1;
        }
    }
    return 0;
}

void HSD_PadRumbleInterpret(void)
{
    HSD_RumbleData* r30 = HSD_PadRumbleData;
    HSD_PadRumbleListData* r29;
    HSD_PadRumbleListData* r28;
    int i;

    for (i = 0; i < 4; i++, r30++) {
        r30->status = r30->direct_status;
        r29 = r30->listdatap;
        while (r29 != NULL) {
            r28 = r29->next;
            if (HSD_PadRumbleInterpret1(r29, &r30->status) != 0) {
                HSD_PadRumbleFreeI(r30, r29);
            }
            r29 = r28;
        }
        if (r30->status != r30->last_status) {
            switch (r30->status) {
            case 0:
                PADControlMotor(i, 2);
                break;
            case 1:
                PADControlMotor(i, 0);
                break;
            case 2:
                PADControlMotor(i, 1);
                break;
            }
            r30->last_status = r30->status;
        }
    }
}

void HSD_PadRumbleInit(u16 max_list, void* listdatap)
{
    HSD_RumbleInfo* r6 = &HSD_PadState.rumble_info;
    int i;

    r6->max_list = max_list;
    r6->listdatap = listdatap;
    if (max_list != 0) {
        for (i = 0; i < max_list - 1; i++) {
            r6->listdatap[i].next = &r6->listdatap[i + 1];
        }
        r6->listdatap[i].next = 0;
    }
    for (i = 0; i < 4; i++) {
        HSD_PadRumbleData[i] = HSD_DefaultRumbleData;
    }
}
