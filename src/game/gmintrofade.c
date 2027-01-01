#include "types.h"
#include "game/gmglobal.h"

void gmSetIntroFade(void) {
    GmGlobal* p = gmGetGlobalP();
    p->options.intro_fade = 1;
}

void gmClearIntroFade(void) {
    GmGlobal* p = gmGetGlobalP();
    p->options.intro_fade = 0;
}
