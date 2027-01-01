#ifndef GAME_VCDEVICE_H
#define GAME_VCDEVICE_H

/* vcdevice.c ("vcdevice.c" asserts, vcdevice.c:271 `damage <= vcGetParam(vp)->hp_max`; proven text
 * 0x801E5108..0x801E5628; the file starts in 0x801E45CC..0x801E5108 and ends in 0x801E5628..0x801E57A4). Prototypes,
 * address order. */

#include "types.h"

struct VcWork;

#ifdef __cplusplus
extern "C" {
#endif

s32 vcUpdateZoneContacts(struct VcWork* vp);

#ifdef __cplusplus
}
#endif

#endif
