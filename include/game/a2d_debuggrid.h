#ifndef GAME_A2D_DEBUGGRID_H
#define GAME_A2D_DEBUGGRID_H

/*
 * The debug grid DebugGrid::Draw draws over the 640x480 screen: three line spacings and their colours. The default ctor
 * sets 10 / 50 / 100 pixel steps, magenta at rising opacity.
 */

#include "types.h"
#include "dolphin/gxcolor.h"

typedef struct DebugGridStep {
    u16 x;
    u16 y;
} DebugGridStep;

typedef struct DebugGrid {
    DebugGridStep step[3];
    GXColor col[3];
    DebugGrid();
    void Draw();

} DebugGrid;


#endif
