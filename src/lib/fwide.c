#include "msl/ansi_files.h"
#include "types.h"
#include "msl/stdio.h"

int fwide(FILE* stream, int mode) {
    int orientation;

    if (stream == NULL || stream->mode.file_kind == 0) {
        return 0;
    }

    orientation = stream->mode.file_orientation;
    switch (orientation) {
    case 0:
        if (mode > 0) {
            stream->mode.file_orientation = 2;
        } else if (mode < 0) {
            stream->mode.file_orientation = 1;
        }
        return mode;
    case 2:
        return 1;
    case 1:
        return -1;
    }
}
