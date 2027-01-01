#include "types.h"
#include "game/a2d_rumble.h"
#include "sysdolphin/baselib/controller.h"
#include "game/a2d_bginfo.h"
#include "msl/MWRTTI.h"
#include "dolphin/os.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"

/* the curves for HermitCurve::Eval: game/a2d_hermitcurve.h HermitCurve, n (time, value, slope) keys */

/* The three rumble curves, named by their dumper ("/// On", "HermitCurveCP   RumbleHandle2::onCurve_[5] = {",
 * "/// Off" offCurve_, "/// OffH" offHCurve_): the kinds 0 / 1 / 2 the list items carry (RcOn / RcOffN / RcOffH). */

extern "C" HermitCurveCP RumbleHandle2_onCurve[5] = {
    { 0.0f, 0.074f, 0.002012f },
    { 0.2f, 0.07292f, -0.081445f },
    { 1.0f, 0.0f, -0.185602f },
    { 0.1f, 0.3125f, 0.005f },
    { 0.55f, 0.156812f, -0.522084f },
};
extern "C" HermitCurveCP RumbleHandle2_offCurve[5] = {
    { 0.0f, 0.0f, -0.132074f },
    { 1.0f, -0.058001f, -0.041887f },
    { 0.26f, -0.304998f, 0.020003f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
};
extern "C" HermitCurveCP RumbleHandle2_offHCurve[5] = {
    { 0.0f, -0.73f, 0.0f },
    { 1.0f, -0.73f, -0.020001f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
};

/* RumbleMgr's reset (its inline ctor calls it): every pad's rumble freed, its level 0 and its state 2 (Free) */
void RumbleMgr::reset()
{
    u32 i;
    for (i = 0; i < 4; i++) {
        HSD_PadRumbleOffN(i);
        level[i] = 0.0f;
        state[i] = 2;
    }
}

static inline f32* maxp(f32* a, f32* b)
{
    return (*a < *b) ? b : a;
}

/* RumbleMgr update: every live handle of an enabled pad updates (slot 10) and the pad's
 * target is the peak power; each enabled pad's level steps toward it and its rumble state is applied */
extern "C" void RumbleMgr_Update(RumbleMgr* r)
{
    f32 m[4];
    RumbleMgr::Handle* n;
    u32 i;

    if (r->enabled && r->var_ready) {
        m[3] = 0.0f;
        m[2] = 0.0f;
        m[1] = 0.0f;
        m[0] = 0.0f;
        for (n = dynamic_cast<RumbleMgr::Handle*>(ObjCollect<RumbleMgr::Handle>::head); n != NULL;
             n = n->nextT()) {
            if (r->padEnabled[n->port]) {
                n->update();
                m[n->port] = *maxp(&n->power, &m[n->port]);
            }
        }
        for (i = 0; i < 4; i++) {
            if (r->padEnabled[i]) {
                r->state[i] = RumbleMgr_StepLevel(&r->level[i], m[i]);
                switch (r->state[i]) {
                case 0:
                    HSD_PadRumbleOn(i);
                    break;
                case 1:
                    HSD_PadRumbleOffH(i);
                    break;
                case 2:
                    HSD_PadRumbleOffN(i);
                    break;
                }
            }
        }
    }
}

#include "game/a2d_base.h"
#include "game/heap.h"

static inline const f32& fmin_(const f32& a, const f32& b)
{
    return (b < a) ? b : a;
}

static inline const f32& fmax_(const f32& a, const f32& b)
{
    return (a < b) ? b : a;
}

static inline f32 fabsf_(f32 x)
{
    f64 d = __fabs(x);
    return d;
}

extern "C" s32 RumbleMgr_StepLevel(f32* level, f32 target)
{
    f32 d0;
    f32 d1;
    f32 d2;
    f32 a;
    f32 b;
    f32 c;
    s32 idx;

    HermitCurve r0(RumbleHandle2_onCurve, 5);
    a = r0.Eval(*level);
    HermitCurve r1(RumbleHandle2_offCurve, 5);
    b = r1.Eval(*level);
    HermitCurve r2(RumbleHandle2_offHCurve, 5);
    c = r2.Eval(*level);
    d0 = fabsf_(fmin_(*level + a, 1.0f) - target);
    d1 = fabsf_(fmax_(*level + b, 0.0f) - target);
    d2 = fabsf_(fmax_(*level + c, 0.0f) - target);
    if (d0 <= d1 && d0 <= d2) {
        idx = 0;
        *level += a;
    } else if (d1 <= d0 && d1 <= d2) {
        idx = 1;
        *level += b;
    } else if (d2 <= d0 && d2 <= d1) {
        idx = 2;
        *level += c;
    }
    *level = fmax_(*level, 0.0f);
    *level = fmin_(*level, 1.0f);
    return idx;
}

/* the dumper of the curves, unused and dropped by the link: only its texts are left, ahead of the list's */
static inline void dumpCurve(HermitCurveCP* cp)
{
    for (int i = 0; i < 5; i++) {
        OSReport("    %ff, %ff, %ff,\n", cp[i].x, cp[i].y, cp[i].z);
    }
}
void RumbleHandle2_dump()
{
    OSReport("/// On\x8E\x9E\x90U\x93\xAE\x93\xC1\x90\xAB\n");
    OSReport("HermitCurveCP   RumbleHandle2::onCurve_[5] = {\n");
    dumpCurve(RumbleHandle2_onCurve);
    OSReport("/// Off\x8E\x9E\x90U\x93\xAE\x93\xC1\x90\xAB\n");
    OSReport("HermitCurveCP   RumbleHandle2::offCurve_[5] = {\n");
    dumpCurve(RumbleHandle2_offCurve);
    OSReport("/// OffH\x8E\x9E\x90U\x93\xAE\x93\xC1\x90\xAB\n");
    OSReport("HermitCurveCP   RumbleHandle2::offHCurve_[5] = {\n");
    dumpCurve(RumbleHandle2_offHCurve);
    OSReport("static HSD_PadRumbleList test[] = {\n");
    OSReport("    RcEnd\n");
}

extern "C" void RumbleListFactory_Flush(RumbleListFactory* p);

#define SUBLEVEL(NAME, REC)                                                   \
    static inline void NAME(RumbleListFactory* p) {                                         \
        u32 n = p->count;                                                     \
        if (n >= 6) {                                                         \
            p->PutLoop(n >> 1);                                                    \
            p->PutCommand(&p->items[0]);                                              \
            p->PutCommand(&p->items[1]);                                              \
            p->PutPool();                                                          \
            p->count &= 1;                                                    \
            REC(p);                                                           \
        } else if (n != 0) {                                                  \
            for (u32 i = 0; i < p->count; i++) {                              \
                p->PutCommand(&p->items[i & 1]);                                      \
            }                                                                 \
            p->count = 0;                                                     \
        }                                                                     \
    }

SUBLEVEL(Sub4, RumbleListFactory_Flush)
SUBLEVEL(Sub3, Sub4)
SUBLEVEL(Sub2, Sub3)
SUBLEVEL(Sub1, Sub2)

extern "C" void RumbleListFactory_Flush(RumbleListFactory* p) {
    u32 n = p->count;
    if (n >= 6) {
        p->PutLoop(n >> 1);
        p->PutCommand(&p->items[0]);
        p->PutCommand(&p->items[1]);
        p->PutPool();
        p->count &= 1;
        Sub1(p);
    } else if (n != 0) {
        for (u32 i = 0; i < p->count; i++) {
            p->PutCommand(&p->items[i & 1]);
        }
        p->count = 0;
    }
}

void RumbleListFactory::PutPool() {
    OSReport("    RcPool,\n");
}

void RumbleListFactory::PutCommand(T_80395B04* item) {
    OSReport("    ");
    switch (item->kind) {
    case 0:
        OSReport("RcOn(%d),\n", item->frames);
        break;
    case 1:
        OSReport("RcOffN(%d),\n", item->frames);
        break;
    case 2:
        OSReport("RcOffH(%d),\n", item->frames);
        break;
    }
}

void RumbleListFactory::PutLoop(u32 n) {
    OSReport("    RcLoop(%d),\n");
}

extern "C" void RumbleListFactory_Add(RumbleListFactory* self, u32 kind, u32 frames);

/* a run of equal items being collected for the list (RumbleListFactory_AddToRun), flushed by RumbleListFactory_FlushRun */
struct Run {
    RumbleListCalc* list;
    u32 cur;
    u32 n;
    Run(RumbleListCalc* l) : list(l), n(0) {}
};

extern "C" void RumbleListFactory_FlushRun(Run* p) {
    RumbleListFactory_Add(p->list, p->cur, p->n);
}

inline bool operator==(const T_80395B04& l, const T_80395B04& r) {
    return (bool)(l.kind == r.kind && l.frames == r.frames);
}

inline bool operator!=(const T_80395B04& l, const T_80395B04& r) {
    return !(l == r);
}

extern "C" void RumbleListFactory_Add(RumbleListFactory* self, u32 kind, u32 frames) {
    u32 i;

    if (self->count < 2) {
        self->items[self->count].kind = kind;
        self->items[self->count].frames = frames;
        self->count++;
        return;
    }
    if (self->items[self->count & 1] != T_80395B04(kind, frames)) {
        if (self->count >= 6) {
            self->PutLoop(frames >> 1);
            self->PutCommand(&self->items[0]);
            self->PutCommand(&self->items[1]);
            self->PutPool();
            self->count &= 1;
        } else {
            for (i = 0; i < self->count; i++) {
                self->PutCommand(&self->items[i & 1]);
            }
            self->count = 0;
        }
        RumbleListFactory_Add(self, kind, frames);
    } else {
        self->count++;
    }
}

inline RumbleListFactory::RumbleListFactory() : count(0) {}

extern "C" {
void RumbleListFactory_AddToRun(Run* s, u32 x) {
    u32 n = s->n;
    if (n == 0) {
        s->cur = x;
        s->n = 1;
    } else if (x != s->cur) {
        RumbleListFactory_Add(s->list, s->cur, n);
        s->cur = x;
        s->n = 1;
    } else {
        s->n = n + 1;
    }
}
}

RumbleListFactory::~RumbleListFactory() {}

T_80395B04::T_80395B04()
{
    kind = 0;
    frames = 0;
}

/* the curve is const: the keys pointer is read once around the LinearCurve::GetKeyCount / LinearCurve::Eval calls */
extern "C" s32 RumbleCurve_GetListSize(const LinearCurve* track) {
    u32 i;
    RumbleListCalc list;
    f32 v;
    s32 sel;
    f32 acc;
    
    Run run(&list);
    acc = 0.0f;
    

    for (i = 0; i < (u32)track->curve[(u32)(track->GetKeyCount() - 1)].x; i++) {
        v = track->Eval((f32)i);
        sel = RumbleMgr_StepLevel(&acc, v);
        RumbleListFactory_AddToRun(&run, sel);
    }
    RumbleListFactory_FlushRun(&run);
    RumbleListFactory_Flush(&list);
    return list.total + 2;
}

inline CurveRumbleHandle::~CurveRumbleHandle() {}

static inline s32 g1C(CurveRumbleHandle* o){ return o->curve.n; }
/* the power is the curve at the frame; at the last key the frame wraps, and without loop the curve is dropped */
void CurveRumbleHandle::update() {
    LinearCurve tmp;
    s32 count;
    u32 old20;
    f32 lastX;
    f32 oldF;
    if (curve.curve == 0) {
        power = 0.0f;
        return;
    }
    { s32 b = g1C(this); tmp.curve = curve.curve; tmp.n = b; }
    setPower(scale * tmp.Eval((f32)frame));
    count = tmp.GetKeyCount();
    old20 = frame;
    lastX = tmp.curve[(u32)(count - 1)].x; /* the last key; the unsigned index keeps the -1 ahead of the scaling, as the target */
    oldF = (f32)old20;
    frame = old20 + 1;
    if (lastX <= oldF) {
        frame = 0;
        if (loop == 0) {
            curve.curve = 0;
            setPower(0.0f);
        }
    }
}
