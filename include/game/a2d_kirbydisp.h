#ifndef _GAME_A2D_KIRBYDISP_H_
#define _GAME_A2D_KIRBYDISP_H_

/*
 * The Kirby display classes (RTTI; refs/kar_wj puts KirbyDisplayMgr's code in
 * a2d_kirbydisp.cpp):
 *   GameScript : ObjCollect<GameScript> (804BD870, dtor __dt__10GameScriptFv)
 *   KirbyColorAnim : GameScript (804BD8C0, dtor __dt__14KirbyColorAnimFv)
 *   KirbyDisplay : ObjCollect<KirbyDisplay> (804BD908, ctor __ct__12KirbyDisplayFv, dtor
 *     __dt__12KirbyDisplayFv); a Kirby's member at KirbyWork.display.
 * Layouts from KirbyDisplay's ctor, which expands the inline GameScript / KirbyColorAnim ctors for its member x14:
 * GameScript xC..x1C 0, x20 / x21 0 (0x24); KirbyColorAnim r / g / b / a 0 (stored a first; 0x28); KirbyDisplay
 * mode / color (not stored by the ctor), the KirbyColorAnim at x14 (0x3C, KirbyWork's next member is at +0x3C).
 */

#include "types.h"
#include "game/objcollect.h"
#include "dolphin/gxcolor.h"

struct HSD_PObjDesc;

extern "C" {

/* one GameScript command (GameScript::script; stepped by GameScript_Update, KirbyColorAnim_Start's colour scripts) */
typedef struct ScriptOpEntry {
    u8 op;
    s32 arg;
} ScriptOpEntry;
}

extern "C++" {
struct GameScript;
struct KirbyDisplay;

struct GameScript : ObjCollect<GameScript> {
    void* script;           /* 0x0C the running script, 8-byte {u8 op; s32 arg} commands (the stepper GameScript_Update:
                               1 wait arg frames, 2 loop start, 3 loop back, arg passes in all (<= 0: forever), 4 pass (op, arg) to
                               slot +0x28, 5 end: script = 0); KirbyColorAnim_Start points it at a colour script in .data */
    s32 pos;                /* 0x10 index of the next command */
    s32 wait;               /* 0x14 frames left before the next command */
    s32 loopPos;            /* 0x18 index of the loop-start command */
    s32 loopCount;          /* 0x1C loop passes left (< 0: forever) */
    u8 var_paused;                          /* 0x20: nonzero: the stepper does nothing */
    u8 looping;             /* 0x21 set while a loop command's count is live */
    GameScript() { script = 0; pos = 0; wait = 0; loopPos = 0; loopCount = 0; var_paused = 0; looping = 0; }
    virtual void run(s32 op, s32 arg) = 0;  /* +0x28 takes a script's op-4 commands (KirbyColorAnim: its colour) */
    ~GameScript();
};
/* GameScript::update (a2d_gamescript.cpp): runs the script's commands up to the next wait; the game modes call it for every
 * linked GameScript each frame */
extern "C" void GameScript_Update(GameScript* s);

struct KirbyColorAnim : GameScript {
    u8 r, g, b, a;
    KirbyColorAnim() { a = 0; b = 0; g = 0; r = 0; }
    ~KirbyColorAnim() {}
    virtual void run(s32 op, s32 arg)   /* arg: the colour */
    {
        GXColor c = (GXColor&)arg;
        r = c.r;
        g = c.g;
        b = c.b;
        a = c.a;
    }
};                          /* 0x28 */

struct KirbyDisplay : ObjCollect<KirbyDisplay> {
    s32 mode;               /* 0x0C 0 off; 1 / 4 colorAnim's colour, 2 / 3 the fixed colour (refract modes: KirbyDisplayMgr::CaptureScreen) */
    GXColor color;          /* 0x10 the fixed colour: copied byte by byte to the refract colour SkipAddress_59 for mode 2 / 3
                               (KirbyDisplay_SetupDrawAnimModel..KirbyDisplay_SetupDrawArrow; mode 1 / 4 take colorAnim's through KirbyColorAnim_GetColor) */
    KirbyColorAnim colorAnim; /* 0x14 */
    KirbyDisplay() { fn_InitMode(); }
    ~KirbyDisplay();
    virtual void fn_InitMode() { mode = 1; }
};                          /* 0x3C */

/* the refract colour SkipAddress_59 (0x805DDC84): a GXColor in a class with a copy ctor and member-wise assignments.
 * a2d_kirbydisp.cpp's tev setup (refractMObjSetup) passes its GXColor c by value; the KirbyDisplay copies (KirbyDisplay_SetupDrawAnimModel /
 * KirbyDisplay_SetupDraw / KirbyDisplay_SetupDrawArrow) assign KirbyDisplay::color or the colour KirbyColorAnim_GetColor returns (KirbyColorAnim
 * r / g / b / a) byte by byte. The copy ctor makes it come back through a hidden pointer (a plain GXColor comes back in r3);
 * KirbyColorAnim_GetColor's return copies one word. */
struct T_805DDC84 {
    GXColor c;
    T_805DDC84() {}
    T_805DDC84(const T_805DDC84& o) : c(o.c) {}
    T_805DDC84& operator=(const T_805DDC84& o)
    {
        c.r = o.c.r;
        c.g = o.c.g;
        c.b = o.c.b;
        c.a = o.c.a;
        return *this;
    }
    T_805DDC84& operator=(const GXColor& o)
    {
        c.r = o.r;
        c.g = o.g;
        c.b = o.b;
        c.a = o.a;
        return *this;
    }
};
extern "C" T_805DDC84 SkipAddress_59;
extern "C" T_805DDC84 KirbyColorAnim_GetColor(KirbyColorAnim*);
}


extern "C" {
/* functions defined in the a2d files of this header's classes */
void refractMObjInfoInit(void);
void refractDObjDisp(struct HSD_DObj* dobj, f32 (*vmtx)[4], f32 (*pmtx)[4], u32 rendermode); /* the refract dobj's disp */
void refractDObjInfoInit(void);
void refractPObjInfoInit(void);
void RefractDisplay_SetDefaultClass(void);
void RefractDisplay_RestoreDefaultClass(void);
void KirbyDisplayMgr_ResetRefract(void* mgr);  /* KirbyMgr::display_mgr (KirbyDisplayMgr); the body ignores it */
void RefractDObj_Disp(struct HSD_DObj* dobj, f32 (*vmtx)[4], f32 (*pmtx)[4], u32 rendermode);
int refractPObjLoad(struct HSD_PObj* pobj, struct HSD_PObjDesc* desc);
void KirbyColorAnim_Start(KirbyColorAnim* s, s32 kind);
/* definer prototypes (the draw passes of Draw__14GameModeNormalFv / Draw__14GameModeTuningFv / Draw__12GameModeDemoFv) */
void KirbyDisplay_SetupDrawAnimModel(KirbyDisplay* s);
void KirbyDisplay_SetupDraw(KirbyDisplay* s);
void KirbyDisplay_SetupDrawArrow(KirbyDisplay* s);
void refractJObjInfoInit(void);
}

#endif
