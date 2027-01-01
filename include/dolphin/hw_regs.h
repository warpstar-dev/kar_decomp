#ifndef _DOLPHIN_HW_REGS_H_
#define _DOLPHIN_HW_REGS_H_

/* Dolphin SDK hardware registers (SDK private hw_regs.h): the VI register block and the
 * indices of its 16-bit registers. Names as in the SDK header (refs: mkdd, tp
 * include/dolphin/hw_regs.h). Indices 0x39 / 0x3A (CCIR656 horizontal blanking, written by
 * __VIInit) have no name there. */

#include "types.h"

volatile u16 __VIRegs[59] : 0xCC002000;

/* offsets for __VIRegs[i] */
#define VI_VERT_TIMING        (0)
#define VI_DISP_CONFIG        (1)
#define VI_HORIZ_TIMING_0L    (2)
#define VI_HORIZ_TIMING_0U    (3)
#define VI_HORIZ_TIMING_1L    (4)
#define VI_HORIZ_TIMING_1U    (5)
#define VI_VERT_TIMING_ODD    (6)
#define VI_VERT_TIMING_ODD_U  (7)
#define VI_VERT_TIMING_EVEN   (8)
#define VI_VERT_TIMING_EVEN_U (9)

#define VI_BBI_ODD    (10) /* burst blanking interval */
#define VI_BBI_ODD_U  (11)
#define VI_BBI_EVEN   (12)
#define VI_BBI_EVEN_U (13)

#define VI_TOP_FIELD_BASE_LEFT    (14) /* top in 2d, top of left pic in 3d */
#define VI_TOP_FIELD_BASE_LEFT_U  (15)
#define VI_TOP_FIELD_BASE_RIGHT   (16) /* top of right pic in 3d */
#define VI_TOP_FIELD_BASE_RIGHT_U (17)
#define VI_BTTM_FIELD_BASE_LEFT    (18) /* bottom in 2d, bottom of left pic in 3d */
#define VI_BTTM_FIELD_BASE_LEFT_U  (19)
#define VI_BTTM_FIELD_BASE_RIGHT   (20) /* bottom of right pic in 3d */
#define VI_BTTM_FIELD_BASE_RIGHT_U (21)

#define VI_VERT_COUNT  (22) /* vertical display position */
#define VI_HORIZ_COUNT (23) /* horizontal display position */

#define VI_DISP_INT_0  (24) /* display interrupt 0L */
#define VI_DISP_INT_0U (25)
#define VI_DISP_INT_1  (26)
#define VI_DISP_INT_1U (27)
#define VI_DISP_INT_2  (28)
#define VI_DISP_INT_2U (29)
#define VI_DISP_INT_3  (30)
#define VI_DISP_INT_3U (31)

#define VI_HSW (36) /* horizontal scaling width */
#define VI_HSR (37) /* horizontal scaling register */

#define VI_FCT_0  (38) /* filter coefficient table 0L */
#define VI_FCT_0U (39)
#define VI_FCT_1  (40)
#define VI_FCT_1U (41)
#define VI_FCT_2  (42)
#define VI_FCT_2U (43)
#define VI_FCT_3  (44)
#define VI_FCT_3U (45)
#define VI_FCT_4  (46)
#define VI_FCT_4U (47)
#define VI_FCT_5  (48)
#define VI_FCT_5U (49)
#define VI_FCT_6  (50)
#define VI_FCT_6U (51)

#define VI_CLOCK_SEL (54) /* clock select */
#define VI_DTV_STAT  (55) /* DTV status */

#define VI_WIDTH (56)

#endif
