#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"

static RepeatState padRepeatState;

u64 Pad_GetHeld(u8 port) {
    return padRepeatState.e[port].held;
}

u64 Pad_GetDown(u8 port) {
    return padRepeatState.e[port].trigger;
}

u64 Pad_GetRepeat(u8 port) {
    return padRepeatState.e[port].pad_repeat;
}

u64 Pad_GetRapidHeld(u8 port) {
    return padRepeatState.e[port].repeat;
}

static inline void grpAny(s32 i, u64 mask, u64 bit) {
    RepeatState* s = &padRepeatState;
    if (s->e[i].held & mask) { s->e[i].held |= bit; }
    if (s->e[i].pad_repeat & mask) { s->e[i].pad_repeat |= bit; }
    if (s->e[i].trigger & mask) { s->e[i].trigger |= bit; }
    if (s->e[i].release & mask) { s->e[i].release |= bit; }
}

static inline void grpAll(s32 i, u64 mask, u64 bit) {
    RepeatState* s = &padRepeatState;
    if ((mask & s->e[i].held) == mask) { s->e[i].held |= bit; }
    if ((s->e[i].pad_repeat & mask) == mask) { s->e[i].pad_repeat |= bit; }
    if ((s->e[i].held & mask) == mask && (s->e[i].trigger & mask)) { s->e[i].trigger |= bit; }
    if ((mask & s->e[i].held) == mask) {
        if (s->e[i].release & mask) { s->e[i].release |= bit; }
    }
}

void Pad_UpdateButtonGroups(s32 i) {
    grpAny(i, 0x1100, 0x100000000ULL);
    grpAny(i, 0x200, 0x200000000ULL);
    grpAll(i, 0x1060, 0x400000000ULL);
    grpAll(i, 0x1160, 0x800000000ULL);
    grpAny(i, 0x10008, 0x1000000000ULL);
    grpAny(i, 0x20004, 0x2000000000ULL);
    grpAny(i, 0x40001, 0x4000000000ULL);
    grpAny(i, 0x80002, 0x8000000000ULL);
}

void Pad_UpdateRapid(s32 i) {
    RepeatState* s = &padRepeatState;
    if (s->e[i].trigger != 0 || s->e[i].release != 0) {
        s->e[i].repeat = s->e[i].trigger;
        s->e[i].timer = s->delay0;
        s->e[i].count = 0;
        return;
    }
    if (s->e[i].count < s->count2) {
        s->e[i].count++;
    }
    if (s->e[i].timer != 0) {
        s->e[i].timer--;
        s->e[i].repeat = 0;
        return;
    }
    s->e[i].repeat = s->e[i].held;
    if (s->e[i].count >= s->count2) {
        s->e[i].timer = s->rate2;
    } else if (s->e[i].count >= s->count1) {
        s->e[i].timer = s->rate1;
    } else {
        s->e[i].timer = s->rate0;
    }
}

void Pad_Update(void) {
    RepeatState* s = &padRepeatState;
    HSD_PadStatus* in;
    s32 i;
    u32 j;

    for (i = 0; i < 20; i++) {
        in = &HSD_PadCopyStatus[(u8)i];
        s->e[i].held = in->button;
        s->e[i].trigger = in->trigger;
        s->e[i].pad_repeat = in->repeat;
        s->e[i].release = in->release;
        Pad_UpdateButtonGroups(i);
        s->func(i);
    }
    s->e[20].held = 0;
    s->e[20].trigger = 0;
    s->e[20].pad_repeat = 0;
    s->e[20].release = 0;
    s->e[20].repeat = 0;
    for (j = 0; j < 20; j++) {
        s->e[20].held |= s->e[j].held;
        s->e[20].trigger |= s->e[j].trigger;
        s->e[20].pad_repeat |= s->e[j].pad_repeat;
        s->e[20].release |= s->e[j].release;
        s->e[20].repeat |= s->e[j].repeat;
    }
}

/* the start state of the key repeat: no button held; the repeat starts after 0x27 frames, then every 7th; the counts at which it gets
 * faster and their steps follow */
RepeatState var_padRepeatStateInit = { { 0 }, NULL, 0x27, 7, 0, 0x4F, 3, 0, 0x77, 1, 0 };

void Pad_Init(void) {
    RepeatState* p;
    u32 i;

    padRepeatState = var_padRepeatStateInit;
    p = &padRepeatState;
    for (i = 0; i < 21; i++) {
        p->e[i].timer = p->delay0;
    }
    p->func = Pad_UpdateRapid;
}
