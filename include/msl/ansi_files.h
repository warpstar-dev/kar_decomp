#ifndef _KAR_MSL_ANSI_FILES_H_
#define _KAR_MSL_ANSI_FILES_H_

/*
 * MSL_C stdio FILE (ansi_files.h).  Layout as refs/marioparty4 MSL_Common/ansi_files.h (same MSL generation): idle_proc at 0x48 and
 * next_file_struct at 0x4C, size 0x50 (__files 0x804F8848 is 0x140 = 4 FILEs).  Member names: the units' (CodeWarrior
 * libc stdio.h, refs/mwcc include/libc/stdio.h).  Seven copies also had a `void* ref_con` before next_file_struct, which no
 * unit named.  Kept apart from src/lib/net/include/MSL_C (the vendored net-library headers, other member names).
 */

#include "msl/stddef.h"

typedef unsigned long __file_handle;
typedef unsigned long fpos_t;

typedef struct {
    unsigned int open_mode : 2;
    unsigned int io_mode : 3;
    unsigned int buffer_mode : 2;
    unsigned int file_kind : 3;
    unsigned int file_orientation : 2;
    unsigned int binary_io : 1;
} __file_modes;

typedef struct {
    unsigned int io_state : 3;
    unsigned int free_buffer : 1;
    unsigned char eof;
    unsigned char error;
} __file_state;

typedef void (*__idle_proc)(void);
typedef int (*__pos_proc)(__file_handle file, fpos_t* position, int mode, __idle_proc idle_proc);
typedef int (*__io_proc)(__file_handle file, unsigned char* buff, size_t* count, __idle_proc idle_proc);
typedef int (*__close_proc)(__file_handle file);

typedef struct _FILE {
    /* 0x00 */ __file_handle handle;
    /* 0x04 */ __file_modes mode;
    /* 0x08 */ __file_state state;
    /* 0x0C */ unsigned char is_dynamically_allocated;
    /* 0x0D */ unsigned char char_buffer;
    /* 0x0E */ unsigned char char_buffer_overflow;
    /* 0x0F */ unsigned char ungetc_buffer[2];
    /* 0x12 */ wchar_t ungetwc_buffer[2];
    /* 0x18 */ unsigned long position;
    /* 0x1C */ unsigned char* buffer;
    /* 0x20 */ unsigned long buffer_size;
    /* 0x24 */ unsigned char* buffer_ptr;
    /* 0x28 */ unsigned long buffer_len;
    /* 0x2C */ unsigned long buffer_alignment;
    /* 0x30 */ unsigned long saved_buffer_len;
    /* 0x34 */ unsigned long buffer_pos;
    /* 0x38 */ __pos_proc position_proc;
    /* 0x3C */ __io_proc read_proc;
    /* 0x40 */ __io_proc write_proc;
    /* 0x44 */ __close_proc close_proc;
    /* 0x48 */ __idle_proc idle_proc;
    /* 0x4C */ struct _FILE* next_file_struct;
} FILE; /* size 0x50 */

extern FILE __files[];

int fclose(FILE* file);
int fflush(FILE* file);
int fseek(FILE* file, long offset, int file_mode);
long ftell(FILE* stream);
int _fseek(FILE* file, fpos_t offset, int file_mode);
size_t fwrite(const void* buffer, size_t size, size_t count, FILE* file);
void __close_all(void);
void __stdio_atexit__sinit_AILoader_cpp(void);
int __flush_all(void);
size_t __fwrite(const void* buffer, size_t size, size_t count, FILE* file);
#endif
