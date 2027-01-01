#include "types.h"
#include "game/grglobal.h"
#include "game/lbfade.h"
#include "game/grairglider.h"

void grInitFade(GrGlobal* g)
{
    g->fade = lbfade_Create(3);
    lbfade_SetGXLink(g->fade, 1);
    lbfade_SetPass(g->fade, 0);
}

void grStartFade(GrGlobal* g, struct GXColor* to, s32 frames)
{
    GXColor v;
    lbfade_GetCurrentColor(g->fade, &v);
    lbfade_StartColorRamp(g->fade, &v, to, frames);
}

void grDestroyFade(GrGlobal* g)
{
    lbfade_Destroy(g->fade);
}
