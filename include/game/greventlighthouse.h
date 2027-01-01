#ifndef GAME_GREVENTLIGHTHOUSE_H
#define GAME_GREVENTLIGHTHOUSE_H

/*
 * Prototypes of the greventlighthouse functions.
 */

#include "types.h"

/* the lighthouse event's param (kind 8). */
typedef struct GrEventLighthouseParam {
    s32 part_index;                     /* 0x00: partsAll.parts[] index: the event message points at it (grGetPartsTranslate) */
} GrEventLighthouseParam;
struct HSD_GObj;

struct IfWork;
struct IfWork* ifGetWork(void); /* 0x80112044: ifwork.h */

void grEventFormation_Check(void* gep);
struct EvState;
void grEventLighthouse_Start(struct EvState* gep);
void grEventLighthouse_Active(struct EvState* gep);
void grEventLighthouse_EnterFinishState(struct EvState* gep); /* lighthouseGObj = NULL, ifDestroyEventMessage(), then CityEvent_EnterFinishState(event) */

#endif
