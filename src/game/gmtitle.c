#include "types.h"
#include "dolphin/os.h"
#include "game/gmglobal.h"

void TitleScreen_SetSkipOpMovieFlag(s8 skip_op_movie) {
    gmGetGlobalP()->auto_demo.skip_op_movie = skip_op_movie;
}

s32 TitleScreen_CheckToSkipOpMovie(void) {
    return gmGetGlobalP()->auto_demo.skip_op_movie;
}

void gmInitResetState(void) {
    ResetState* p = &gmResetState;
    p->reset_kind = (OSGetResetCode() == 0x80000000 ? TRUE : FALSE) != 0;
    p->reset_request = 0;
}

u8* gmGetTitleState(void) {
    return &gmGetGlobalP()->title_state;
}
