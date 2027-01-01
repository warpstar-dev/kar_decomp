#ifndef _MSL_EXTRAS_H_
#define _MSL_EXTRAS_H_

/* MSL C <extras.h>: the case-insensitive compares (src/lib/extras.c; __msl_strnicmp is in file_io.c). strcmpi is in
 * msl/string.h. */

#ifdef __cplusplus
extern "C" {
#endif

int strnicmp(const char* s1, const char* s2, int n);
int __msl_strnicmp(const char* s1, const char* s2, int n);

#ifdef __cplusplus
}
#endif

#endif
