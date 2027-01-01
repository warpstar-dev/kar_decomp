#include "msl/ansi_files.h"

#include "msl/string.h"

#include "msl/stdio.h"

#include "msl/critical_regions.h"
#include "msl/buffer_io.h"



size_t fwrite(const void* buffer, size_t size, size_t count, FILE* file) {
    size_t retval;
    __begin_critical_region(2);
    retval = __fwrite(buffer, size, count, file);
    __end_critical_region(2);
    return retval;
}

size_t __fwrite(const void* buffer, size_t size, size_t count, FILE* file) {
    unsigned char* write_ptr;
    size_t num_bytes, bytes_to_write, bytes_written;
    int ioflag, always_buffer;

    if (fwide(file, 0) == 0)
        fwide(file, -1);

    bytes_to_write = size * count;
    if (!bytes_to_write || file->state.error || file->mode.file_kind == 0)
        return 0;

    if (file->mode.file_kind == 2)
        __stdio_atexit__sinit_AILoader_cpp();

    always_buffer = !file->mode.binary_io || file->mode.buffer_mode == 2 || file->mode.buffer_mode == 1;

    if (file->state.io_state == 0) {
        if (file->mode.io_mode & 2) {
            if (file->mode.io_mode & 4) {
                if (fseek(file, 0, 2))
                    return 0;
            }
            file->state.io_state = 1;
            __prep_buffer(file);
        }
    }

    if (file->state.io_state != 1) {
        file->state.error = 1;
        file->buffer_len = 0;
        return 0;
    }

    write_ptr = (unsigned char*)buffer;
    bytes_written = 0;

    if (bytes_to_write && (file->buffer_ptr != file->buffer || always_buffer)) {
        file->buffer_len = file->buffer_size - (file->buffer_ptr - file->buffer);
        do {
            unsigned char* newline = 0;
            num_bytes = file->buffer_len;
            if (num_bytes > bytes_to_write)
                num_bytes = bytes_to_write;
            if (file->mode.buffer_mode == 1 && num_bytes)
                if ((newline = (unsigned char*)__memrchr(write_ptr, '\n', num_bytes)) != 0)
                    num_bytes = newline + 1 - write_ptr;
            if (num_bytes) {
                memcpy(file->buffer_ptr, write_ptr, num_bytes);
                write_ptr += num_bytes;
                bytes_written += num_bytes;
                bytes_to_write -= num_bytes;
                file->buffer_ptr += num_bytes;
                file->buffer_len -= num_bytes;
            }
            if (!file->buffer_len || newline != 0 || (file->mode.buffer_mode == 0)) {
                ioflag = __flush_buffer(file, 0);
                if (ioflag) {
                    file->state.error = 1;
                    file->buffer_len = 0;
                    bytes_to_write = 0;
                    break;
                }
            }
        } while (bytes_to_write && always_buffer);
    }

    if (bytes_to_write && !always_buffer) {
        unsigned char* save_buffer = file->buffer;
        size_t save_size = file->buffer_size;
        file->buffer = write_ptr;
        file->buffer_size = bytes_to_write;
        file->buffer_ptr = write_ptr + bytes_to_write;
        if (__flush_buffer(file, &num_bytes) != 0) {
            file->state.error = 1;
            file->buffer_len = 0;
        }
        bytes_written += num_bytes;
        file->buffer = save_buffer;
        file->buffer_size = save_size;
        __prep_buffer(file);
        file->buffer_len = 0;
    }

    if (file->mode.buffer_mode != 2)
        file->buffer_len = 0;

    return ((bytes_written + size - 1) / size);
}
