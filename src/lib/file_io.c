/* file_io.c: MSL_C/MSL_Common/file_io.c (__msl_strnicmp, fflush, fclose in this order) */
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "msl/buffer_io.h"
#include "msl/ctype.h"
#include "msl/extras.h"


extern inline int tolower(int c) {
    if (c == -1)
        return -1;
    return __lower_map[c & 0xFF];
}

int __msl_strnicmp(const char* s1, const char* s2, int n) {
    int i;
    char c1, c2;

    for (i = 0; i < n; i++) {
        c1 = tolower(*s1++);
        c2 = tolower(*s2++);
        if (c1 < c2)
            return -1;
        if (c1 > c2)
            return 1;
        if (c1 == '\0')
            return 0;
    }
    return 0;
}

int fflush(FILE* file)
{
    fpos_t position;
    if (file == 0)
        return __flush_all();
    if (file->state.error || file->mode.file_kind == 0)
        return -1;
    if (file->mode.io_mode == 1)
        return 0;
    if (file->state.io_state >= 3)
        file->state.io_state = 2;
    if (file->state.io_state == 2)
        file->buffer_len = 0;
    if (file->state.io_state != 1) {
        file->state.io_state = 0;
        return 0;
    }
    if (file->mode.file_kind != 1)
        position = 0;
    else
        position = ftell(file);
    if (__flush_buffer(file, 0)) {
        file->state.error = 1;
        file->buffer_len = 0;
        return -1;
    }
    file->state.io_state = 0;
    file->position = position;
    file->buffer_len = 0;
    return 0;
}

int fclose(FILE* file) {
    int flush_result, close_result;
    if (file == 0)
        return -1;
    if (file->mode.file_kind == 0)
        return 0;
    flush_result = fflush(file);
    close_result = (*file->close_proc)(file->handle);
    file->mode.file_kind = 0;
    file->handle = 0;
    if (file->state.free_buffer)
        free(file->buffer);
    return ((flush_result || close_result) ? -1 : 0);
}
