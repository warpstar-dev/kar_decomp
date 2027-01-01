#include "msl/critical_regions.h"

#include "msl/ansi_files.h"
#include "msl/buffer_io.h"


#include "msl/errno.h"

static inline long _ftell(FILE* file) {
    int charsInUndoBuffer = 0;
    fpos_t position;
    unsigned char tmp_kind = file->mode.file_kind;

    if (!(tmp_kind == 1 || tmp_kind == 2) || file->state.error) {
        errno = EFPOS;
        return -1;
    }
    if (file->state.io_state == 0)
        return file->position;
    position = file->buffer_pos + (file->buffer_ptr - file->buffer);
    if (file->state.io_state >= 3) {
        charsInUndoBuffer = file->state.io_state - 3 + 1;
        position -= charsInUndoBuffer;
    }
    return position;
}

long ftell(FILE* stream) {
    long retval;
    __begin_critical_region(2);
    retval = (long)_ftell(stream);
    __end_critical_region(2);
    return retval;
}

int _fseek(FILE* file, fpos_t offset, int file_mode) {
    fpos_t position;
    __pos_proc pos_proc;

    if (!(file->mode.file_kind == 1) || file->state.error) {
        errno = EFPOS;
        return -1;
    }

    if (file->state.io_state == 1) {
        if (__flush_buffer(file, 0) != 0) {
            file->state.error = 1;
            file->buffer_len = 0;
            errno = EFPOS;
            return -1;
        }
    }

    if (file_mode == 1) {
        file_mode = 0;
        position = _ftell(file);
        offset += position;
    }

    if ((file_mode != 2) && (file->mode.io_mode != 3) &&
        ((file->state.io_state == 2) || (file->state.io_state == 3))) {
        if ((offset >= file->position) || (offset < file->buffer_pos)) {
            file->state.io_state = 0;
        } else {
            file->buffer_ptr = file->buffer + (offset - file->buffer_pos);
            file->buffer_len = file->position - offset;
            file->state.io_state = 2;
        }
    } else {
        file->state.io_state = 0;
    }

    if (file->state.io_state == 0) {
        if ((pos_proc = file->position_proc) != 0 && pos_proc(file->handle, &offset, file_mode, file->idle_proc)) {
            file->state.error = 1;
            file->buffer_len = 0;
            errno = EFPOS;
            return -1;
        }
        file->state.eof = 0;
        file->position = offset;
        file->buffer_len = 0;
    }
    return 0;
}

int fseek(FILE* file, long offset, int file_mode) {
    int retval;
    __begin_critical_region(2);
    retval = _fseek(file, offset, file_mode);
    __end_critical_region(2);
    return retval;
}
