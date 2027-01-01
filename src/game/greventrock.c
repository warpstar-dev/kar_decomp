#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "game/gryakulib.h"
#include "game/ifwork.h"
#include "game/greventgenerator.h"
#include "game/greventrock.h"
#include "game/gryakubreakrock.h"
#include "game/grlib.h"
#include "game/plclearchecker.h"

static HSD_GObj* grEventRockGObj; /* the pillar */

void grEventRock_Start(struct EvState* gep)
{
    Vec3 a;
    Vec3 b;
    Vec3 c;
    GrEventRockParam* src;
    HSD_GObj* o;
    s32 loc;

    src = CityEvent_GetCurrentParam(gep);
    CityEvent_GetCurrentEventposCount(gep);
    loc = greventrock_ChooseEventpos(gep, &a, &b, &c);
    grEventRockGObj = NULL;
    for (o = plinklow_gobjs[8]; o != NULL; o = o->prev) {
        if (grYakuGetKind(o) == 0x28) {
            grEventRockGObj = o;
            break;
        }
    }
    if (grEventRockGObj != NULL) {
        grYakuBreakRock_Reset(o, gep, loc);
    } else {
        grEventRockGObj = grYakuBreakRock_Create(gep, src->data_kind, loc);
    }
    gryakulib_BreakNearbyCityTargets(&a, src->break_radius);
    ifCreateEventMessage(&a);
    CityEvent_ModifyItemFallDesc(3);
}

typedef struct Node {
    s32 val;
    struct Node* next;
} Node;

static Node greventrock_eventpos_candidate_linked_list[GrEventRock_PosNum];

s32 greventrock_ChooseEventpos(struct EvState* ev, Vec3* a, Vec3* b, Vec3* c)
{
    s32 eventPosStart;
    s32 r;
    GrEventRockParam* src;
    s32 k;
    Node* head;
    s32 i;
    s32 eventPosId;
    s32 eventPosNum;
    s32 ok;
    Node* p;

    src = CityEvent_GetCurrentParam(ev);
    eventPosStart = CityEvent_GetCurrentEventposStart(ev);
    eventPosNum = CityEvent_GetCurrentEventposCount(ev);
    p = greventrock_eventpos_candidate_linked_list;
    head = p;
    if (eventPosNum != GrEventRock_PosNum) {
        __assert("greventrock.c", 0x8a, "eventPosNum == GrEventRock_PosNum");
    }
    for (i = 0; i < eventPosNum; i++) {
        greventrock_eventpos_candidate_linked_list[i].val = eventPosStart + i;
        greventrock_eventpos_candidate_linked_list[i].next = (i < eventPosNum - 1) ? &greventrock_eventpos_candidate_linked_list[i + 1] : 0;
    }
    for (k = 0; k < eventPosNum - 1; k++) {
        r = HSD_Randi(eventPosNum - k);
        p = head;
        for (i = 0; i < r; i++) {
            p = p->next;
        }
        grGetEventpos(p->val, a, b, c);
        if (greventrock_IsPositionClearOfActivePlayers(a, src->clearance) != 0) {
            break;
        }
        if (r == 0) {
            head = head->next;
        } else {
            p = head;
            for (i = 0; i < r - 1; i++) {
                p = p->next;
            }
            p->next = p->next->next;
        }
    }
    if (k < eventPosNum - 1) {
        eventPosId = p->val;
    } else {
        eventPosId = head->val;
        grGetEventpos(eventPosId, a, b, c);
    }
    ok = eventPosStart <= eventPosId && eventPosId < eventPosStart + eventPosNum;
    if (!ok) {
        __assert("greventrock.c", 0xe2, "eventPosStart <= eventPosId && eventPosId < eventPosStart + eventPosNum");
    }
    return eventPosId;
}

s32 greventrock_IsPositionClearOfActivePlayers(Vec3* pos, f32 dist)
{
    Vec3 v;
    s32 i;
    s32 kind;

    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || kind == 1) {
            plGetPosition(i, &v);
            if (PSVECDistance(pos, &v) < dist) {
                return 0;
            }
        }
    }
    return 1;
}

void grEventRock_Active(struct EvState* gep)
{
    GrEventRockParam* src;
    u32 end;
    u32 left;

    if (grEventRockGObj != NULL) {
        src = CityEvent_GetCurrentParam(gep);
        end = CityEvent_GetCurrentKeyFrame(gep);
        left = end - CityEvent_GetStateElapsedFrames(gep);
        if (left != 0) {
            if (left <= src->fall_frames && grYakuGetState(grEventRockGObj) != 3) {
                grYakuBreakRock_StartPrefall(grEventRockGObj);
            }
        } else if (grYakuGetState(grEventRockGObj) == 3) {
            grYakuBreakRock_StartFall(grEventRockGObj);
            grEventRock_EnterFinishState(gep);
        }
    }
}

void fn_grEventRock_NotifyBroken(struct EvState* gep)
{
    grEventRock_EnterFinishState(gep);
}

void grEventRock_EnterFinishState(struct EvState* gep)
{
    grEventRockGObj = NULL;
    ifDestroyEventMessage();
    CityEvent_EnterFinishState(gep);
}

void grEventRock_End(struct EvState* gep)
{
    CityEvent_GetCurrentParam(gep);
    CityEvent_ResetItemFallDesc(3);
}
