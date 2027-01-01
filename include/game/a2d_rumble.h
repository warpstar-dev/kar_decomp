#ifndef _GAME_A2D_RUMBLE_H_
#define _GAME_A2D_RUMBLE_H_

/*
 * The pad rumble classes (names from the RTTI):
 *   RumbleMgr                     : Singleton<RumbleMgr>        the pad rumble owner
 *   RumbleMgr::Handle (804BD6A0)  : ObjCollect<RumbleMgr::Handle> (804BD658)
 *   CurveRumbleHandle (804F54B8)  : RumbleMgr::Handle           0x2C; a rumble power played along a key curve
 * Layout from the ctors (CurveRumbleHandle::CurveRumbleHandle(long), a2d_kirbyoperate.cpp) and the slot bodies:
 *   RumbleMgr::Handle slot 9  setPower(f32): power = v while enabled, else its pool constant
 *   CurveRumbleHandle slot 8  reset: no curve, frame 0, scale 1.0f, no loop (the ctor calls it)
 *                     slot 10 update: power = scale * curve(frame); frame++; at the curve's
 *                                          last key the frame wraps, and without loop the curve is dropped
 *                     slot 11 play(curve, loop): curve (by value), scale 1.0f, loop, frame 0
 *                     slot 12 setScale(f32)
 * The Kirby's three handles are KirbyWork.rumble / var_event_rumble / attack_rumble (the KirbyWork ctor's
 * __ct__17CurveRumbleHandleFl(&rumble, kirby->GetPlayer()): the port is the Kirby's pad).
 */

#include "types.h"
#include "game/objcollect.h"
#include "game/a2d_linearcurve.h"


/* the classes themselves, for a file that uses the manager or builds a handle */
#include "game/singleton.h"
extern "C" void HSD_PadRumbleOffN(u8 no);

struct RumbleMgr : Singleton<RumbleMgr> {
    class Handle;
    RumbleMgr()
    {
        enabled = 0;
        padEnabled[0] = 0;
        padEnabled[1] = 0;
        padEnabled[2] = 0;
        padEnabled[3] = 0;
        reset();
    }
    void reset();
    ~RumbleMgr();
    void setReady()
    {
        for (u32 i = 0; i < 4; i++)
            HSD_PadRumbleOffN(i);
        var_ready = 1;
    }
    void setEnabled(bool on)
    {
        enabled = on;
        if (!on)
            for (int i = 0; (u8)i < 4; i++)
                HSD_PadRumbleOffN(i);
    }

    f32 level[4];           /* 0x04 per pad: steps toward the handles' peak power */
    s32 state[4];           /* 0x14 per pad: the last step's result, 0 HSD_PadRumbleOn / 1 OffH / 2 OffN */
    bool enabled;           /* 0x24 the update runs the handles and drives the pads only while it and var_ready are set */
    u8 padEnabled[4];       /* 0x25 per pad: a human player whose rumble option is on */
    u8 var_ready;           /* 0x29 set once the four pads are off */
};

class RumbleMgr::Handle : public ObjCollect<RumbleMgr::Handle> {
public:
    Handle(s32 pad) : enabled(1), port(pad), power(0.0f) {}
    ~Handle() {}
    virtual void reset() { power = 0.0f; }
    virtual void setPower(f32 v)
    {
        if (enabled != 0) {
            power = v;
            return;
        }
        power = 0.0f;
    }
    virtual void update() {}

    u8 enabled;             /* 0x0C */
    s32 port;               /* 0x10 the pad */
    f32 power;              /* 0x14 */
};

/* a power played along a key curve; its slots are the views' further down */
struct CurveRumbleHandle : RumbleMgr::Handle {
    CurveRumbleHandle(s32 port);
    virtual void reset()
    {
        curve.curve = 0;
        frame = 0;
        scale = 1.0f;
        loop = 0;
    }
    virtual void update();  /* the only one out of line: the table stands with it (game/a2d_rumblemgr.cpp) */
    virtual void play(LinearCurve c, u8 b)
    {
        curve = c;
        scale = 1.0f;
        loop = b;
        frame = 0;
    }
    virtual void setScale(f32 s) { scale = s; }
    ~CurveRumbleHandle();

    LinearCurve curve;      /* 0x18 play's; keys NULL = idle */
    u32 frame;              /* 0x20 */
    f32 scale;              /* 0x24 reset 1.0f */
    u8 loop;                /* 0x28 */
};
extern "C" void RumbleMgr_Update(RumbleMgr* r);

/* ObjCollect<RumbleMgr::Handle>'s out-of-line slots (objcollect.h +0x0C .. +0x24), defined in the game-mode file
 * (game/a2d_gamemodeoperate.cpp); GetPrev / GetNext take the base by value, as their definitions do. */

/* vtable slots (definitions: a2d_kirby.cpp) */

/* RumbleMgr's level step (a2d_rumblemgr.cpp): moves *level toward target and returns the pad state it maps to (0 HSD_PadRumbleOn /
 * 1 OffH / 2 OffN, RumbleMgr::state); the rumble list and the rumble widget run it over a curve's values */
extern "C" s32 RumbleMgr_StepLevel(f32* level, f32 target);
/* the size in bytes of the HSD_PadRumbleList the curve compiles to (RumbleListCalc over the curve's frames: the
 * rumble widget prints it next to the curve's length; definition a2d_rumblemgr.cpp) */
extern "C" s32 RumbleCurve_GetListSize(const LinearCurve* track);


#endif
