#ifndef _MSL_STRING_H_
#define _MSL_STRING_H_

/* MSL C <string.h> (src/lib: mem.c / string.c / fn_str*.c). size_t is u32 (unsigned long)
 * here. */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void* memset(void* dst, int val, u32 n);
void* memcpy(void* dst, const void* src, u32 n);
void* memmove(void* dst, const void* src, u32 len);
int strcmpi(const char* s1, const char* s2);
int memcmp(const void* str1, const void* str2, u32 len);
u32 strlen(const char* s);
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, u32 n);
char* strcat(char* dst, const char* src);
int strcmp(const char* str1, const char* str2);
int strncmp(const char* str1, const char* str2, u32 n);
char* strchr(const char* str, int chr);
char* strrchr(const char* str, int chr);
void* memchr(const void* str, int c, u32 len); /* mem.c */
void* __memrchr(const void* src, int val, u32 n); /* mem.c */

/* find a substring */
char* strstr(const char* str, const char* pat);

#ifdef __cplusplus
}
#endif

#endif
