/* The colour a KirbyColorAnim gives its KirbyDisplay and the start of its colour script */
#include "types.h"
#include "game/a2d_kirbydisp.h"

/* the file's data opens with the records of the first cast to GameScript */
inline GameScript* FirstGameScript() { return dynamic_cast<GameScript*>(ObjCollect<GameScript>::head); }

/* the colour scripts (GameScript commands: 2 loop start, 4 colour arg 0xRRGGBB00 to KirbyColorAnim, 1 wait arg
 * frames, 3 loop back arg times (-1: forever), 5 end), in KirbyColorAnim_Start's kind order 5, 3, 4, 0, 1, 2 */
static ScriptOpEntry var_kirbyColorScriptFlashLong[] = {
    { 2, 0 }, { 4, 0xF2F2F200 }, { 1, 2 }, { 4, 0 }, { 1, 2 }, { 3, 8 }, { 5, 0 },
};
static ScriptOpEntry var_kirbyColorScriptFlashShort[] = {
    { 2, 0 }, { 4, 0xF2F2F200 }, { 1, 2 }, { 4, 0 }, { 1, 2 }, { 3, 5 }, { 5, 0 },
};
static ScriptOpEntry var_kirbyColorScriptFlashOnce[] = {
    { 4, 0xF2F2F200 }, { 1, 3 }, { 4, 0 }, { 1, 3 }, { 5, 0 },
};
static ScriptOpEntry var_kirbyColorScriptBlinkGrey[] = {
    { 2, 0 }, { 4, 0xC0C0C000 }, { 1, 4 }, { 4, 0 }, { 1, 2 }, { 3, -1 }, { 5, 0 },
};
static ScriptOpEntry var_kirbyColorScriptBlinkWhite[] = {
    { 2, 0 }, { 4, 0xF2F2F200 }, { 1, 4 }, { 4, 0 }, { 1, 2 }, { 3, -1 }, { 5, 0 },
};
static ScriptOpEntry var_kirbyColorScriptBlinkRed[] = {
    { 2, 0 }, { 4, 0xFF401000 }, { 1, 3 }, { 4, 0 }, { 1, 1 }, { 3, -1 }, { 5, 0 },
};

/* the colour a KirbyColorAnim gives its KirbyDisplay (KirbyDisplay_SetupDrawAnimModel / KirbyDisplay_SetupDraw / KirbyDisplay_SetupDrawArrow, modes 1 / 4): r / g / b / a,
 * which the script's op-4 commands set, while a script runs, else black */
extern "C" T_805DDC84 KirbyColorAnim_GetColor(KirbyColorAnim* s)
{
    T_805DDC84 c;
    if (s->script != NULL) {
        return *(T_805DDC84*)&s->r;
    }
    c.c.r = 0;
    c.c.g = 0;
    c.c.b = 0;
    c.c.a = 0;
    return c;
}

/* starts colour script `kind` on a Kirby's KirbyColorAnim (KirbyDisplay::colorAnim, in KirbyWork.display): the
 * GameScript words are cleared as its ctor does, then script points at the script */
extern "C" void KirbyColorAnim_Start(KirbyColorAnim* s, s32 kind)
{
    ScriptOpEntry* p;
    switch (kind) {
    case 0:
        p = var_kirbyColorScriptBlinkGrey;
        break;
    case 1:
        p = var_kirbyColorScriptBlinkWhite;
        break;
    case 2:
        p = var_kirbyColorScriptBlinkRed;
        break;
    case 3:
        p = var_kirbyColorScriptFlashShort;
        break;
    case 4:
        p = var_kirbyColorScriptFlashOnce;
        break;
    case 5:
        p = var_kirbyColorScriptFlashLong;
        break;
    default:
        p = var_kirbyColorScriptFlashLong;
        break;
    }
    if (p != NULL) {
        s->script = 0;
        s->pos = 0;
        s->wait = 0;
        s->loopPos = 0;
        s->loopCount = 0;
        s->var_paused = 0;
        s->looping = 0;
        s->script = p;
    }
}
