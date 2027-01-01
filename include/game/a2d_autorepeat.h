#ifndef _GAME_A2D_AUTOREPEAT_H_
#define _GAME_A2D_AUTOREPEAT_H_

/*
 * AutoRepeat : Singleton<AutoRepeat> (RTTI __vt__10AutoRepeat 804BE448, one slot: the dtor __dt__10AutoRepeatFv
 * AutoRepeat::~AutoRepeat): the game object's pad repeat state (GameModeOperate_Component +0xC, game/a2d_gameobj.h), 0x3D4 bytes. Its inline
 * ctor (expanded by the game object's ctor GameModeOperate_Component::GameModeOperate_Component) builds four per-pad entries with
 * __construct_array(pads, AutoRepeatPad ctor, AutoRepeatPad dtor, 0xF4, 4). An entry (no RTTI name) is one
 * AutoRepeatButton per pad button (0x14 of them) and the mask of the buttons that fired this frame;
 * Update steps them once a frame from the pads' HSD_PadCopyStatus (GameModeTuning::Update).
 * C++ only.
 */

#include "types.h"
#include "game/singleton.h"
#include "game/a2d_base.h"
#include "game/a2d_hermitcurve.h"

struct AutoRepeat : Singleton<AutoRepeat> {
    AutoRepeatPad pads[4];              /* 0x04 */
    AutoRepeat();                       /* inline in the game object's ctor unit (a2d_gamemodeoperate.cpp) */
    void Update() { for (s32 i = 0; i < 4; i++) pads[i].Update(i); }
    ~AutoRepeat();                      /* __dt__10AutoRepeatFv */
    /* HSD_PadCopyStatus[port]'s stick X / Y through a response curve (HermitCurve::Eval), sign kept */
    f32 GetStickX(u8 port);
    f32 GetStickY(u8 port);
    HermitCurveCP (&GetStickCurveX())[3]; /* the X curve's keys, for the menu's cursor and the curve editor */
};                                      /* 0x3D4 */

#endif
