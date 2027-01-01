#ifndef _MSL_CTYPE_H_
#define _MSL_CTYPE_H_

/* MSL_C <ctype.h> (src/lib/ctype.c: the __ctype_map class tests). */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

int isdigit(int c);
int isalpha(int c);
int isxdigit(int c);
int tolower(int c);
/* ctype.c's class and case tables */
extern unsigned char __ctype_map[];
extern unsigned char __lower_map[];
extern unsigned char __upper_map[];

#ifdef __cplusplus
}
#endif

#endif
