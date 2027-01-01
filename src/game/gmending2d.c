#include "types.h"
#include "game/gmglobal.h"
#include "game/ending2d.h"
#include "game/gmscene.h"
#include "game/lbaudio.h"
#include "game/lbfade.h"
#include "game/effect.h"

void Ending2D_MinorThink(void) {
    if (Ending2D_IsDone() != 0) {
        gmSetNextMinor(-1);
        gmExitMinor();
    }
}

void Ending2D_MinorLoad(void) {
    efInitEnding2d();
    lbfade_Init();
    lbaudio_ResetForEnding();
    lbaudio_Load2dMainFGM();
    lbaudio_Load2dMainFGMSync();
    Ending2D_Init();
    Ending2D_Create();
    lbaudio_StopBGM();
    lbaudio_PlayPrimaryBGM(0xC);
}

void Ending2D_MinorExit(void) {
    Ending2D_Free();
    lbaudio_StopBGM();
    if (gmGetCurrentMajor() == 0xB) {
        gmSetNextMajor(0x10);
        gmExitMajor();
    }
}
