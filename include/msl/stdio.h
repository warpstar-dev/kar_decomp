#ifndef _MSL_STDIO_H_
#define _MSL_STDIO_H_

/* MSL_C stdio formatted output (printf.c). FILE is struct _FILE (msl/ansi_files.h). */

#include "types.h"
#include "msl/stdarg.h"

#ifdef __cplusplus
extern "C" {
#endif

struct _FILE;

int fprintf(struct _FILE* file, const char* format, ...);
int sprintf(char* s, const char* format, ...);
int snprintf(char* s, u32 n, const char* format, ...);
int sscanf(const char* s, const char* pFormat, ...);
int fwide(struct _FILE* stream, int mode);
struct decimal;
void* __FileWrite(void* pFile, const char* pBuffer, u32 char_num);
int __StringRead(void* isc, int ch, int Action);

#ifdef __cplusplus
}
#endif

/* MSL printf string sink (printf.c pieces). */
typedef struct {
    char* CharStr;
    u32 MaxCharCount;
    u32 CharsWritten;
} __OutStrCtrl;


/* printf.c format spec (pformatter / *2str / parse_format pieces). */
typedef struct {
    unsigned char justification_options;
    unsigned char sign_options;
    unsigned char precision_specified;
    unsigned char alternate_form;
    unsigned char argument_options;
    unsigned char conversion_char;
    int field_width;
    int precision;
} print_format;


int vprintf(const char* format, va_list arg);
int vsnprintf(char* s, u32 n, const char* format, va_list arg);

#endif
