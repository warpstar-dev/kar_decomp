/* CheckLine (game/a2d_base.h): the course's check-line joint anim. CheckLine_Reset stops and hides it, Start requests it,
   CheckLine_Update (Course's per-frame update) starts a requested anim and resets once it has ended. */
#include "types.h"
#include "game/fl_jobj.h"
#include "game/a2d_base.h"
#include "game/a2d_grindrail.h"
#include "game/a2d_game_lib.h"
#include "sysdolphin/baselib/jobj.h"

CheckLine::CheckLine(FL_JObj* arc) : jobj(FL_JObj_FindJoint(arc, "*CHECKLINE_EF*"))
{
    CheckLine_Reset(this);
}

extern "C" void CheckLine_Reset(CheckLine* self)
{
    if (self->jobj != NULL) {
        FL_JObj_SetAllAObjOnceRangeByFlags(self->jobj, 0xFFFF, 1.0f, 16.0f);
        FL_JObj_SetAllAObjRateByFlags(self->jobj, 0xFFFF, 0.0f);
        HSD_JObjSetFlagsAll(self->jobj, 0x10);
    }
    self->x8 = 0;
    self->playing = 0;
    self->start = 0;
}

void CheckLine::Start() { start = 1; }

extern "C" void CheckLine_Update(CheckLine* self)
{
    if (self->jobj != NULL) {
        if (self->start) {
            HSD_JObjClearFlagsAll(self->jobj, 0x10);
            FL_JObj_ReqAllAObjByFlags(self->jobj, 0xffff, 1.0f);
            FL_JObj_SetAllAObjRateByFlags(self->jobj, 0xffff, 1.0f);
            self->start = 0;
            self->playing = 1;
        }
        if (self->playing) {
            if (FL_JObj_IsAllAObjFinished(self->jobj) || FL_JObj_IsAnyAObjRewinded(self->jobj)) {
                self->playing = 0;
                if (self->jobj != NULL) {
                    FL_JObj_SetAllAObjOnceRangeByFlags(self->jobj, 0xffff, 1.0f, 16.0f);
                    FL_JObj_SetAllAObjRateByFlags(self->jobj, 0xffff, 0.0f);
                    HSD_JObjSetFlagsAll(self->jobj, 0x10);
                }
                self->x8 = 0;
                self->playing = 0;
                self->start = 0;
            }
        }
    }
}
