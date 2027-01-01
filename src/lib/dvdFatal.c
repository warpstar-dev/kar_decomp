/* Dolphin SDK dvdFatal.c (KAR keeps only __DVDPrintFatalMessage) */
#include "types.h"
#include "dolphin/dvd.h"

static void (*FatalFunc)(void) = NULL;

void __DVDPrintFatalMessage(void)
{
    if (FatalFunc) {
        FatalFunc();
    }
}
