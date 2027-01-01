#include "types.h"
#include "game/a2d_sound.h"

KirbySoundTuningTable KirbySound_TuningTable = {
    { -2200.0f, 38.0f, 2200.0f, 72.0f, 0.0f, 2.6f, 1.0f, 0.008f, 0.5f, 0.08f },
    { 0.0f, 34.0f, 2200.0f, 23.0f, 100.0f, 3.1f, 0.0f, 0.0f, 0.3f, 1.1f },
    { 0.0f, 0.0f, 1200.0f, 0.0f, 100.0f, 3.0f, 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 30.0f, 200.0f, 0.0f, 4.0f, 1.1f, 7.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 30.0f, 200.0f, 0.0f, 2.0f, 2.2f, 5.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 30.0f, 1200.0f, 0.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 30.0f, 1200.0f, 0.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 0.0f },
    10.0f, 5.0f, 255.0f,
    { 255.0f, 255.0f, 255.0f },
    { 255.0f, 255.0f, 255.0f },
};

KirbySoundTuningTable* KirbySound_GetTuningTable(void)
{
    return &KirbySound_TuningTable;
}
