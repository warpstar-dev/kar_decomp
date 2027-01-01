#ifndef _STRING_H_
#define _STRING_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t len);
void *memset(void *dst, int val, size_t n);
int memcmp(const void *str1, const void *str2, size_t len);

size_t strlen(const char *s);
long strtol(const char *str, char **end, int base);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
int strcmp(const char *str1, const char *str2);
int strncmp(const char *str1, const char *str2, size_t n);
char *strncat(char *dest, const char *src, size_t n);
char *strchr(const char *str, int chr);
char* strrchr( char* str, int chr );
char* strstr(const char* str, const char* pat);
char* strcat(char* dst, const char* src);

#ifdef __cplusplus
}
#endif

#endif
