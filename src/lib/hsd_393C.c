/* HSD report console ring buffer (Melee sysdolphin baselib hsd_393C.c). */
#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "msl/string.h"
#include "msl/stddef.h"
#include "sysdolphin/baselib/hsd_393C.h"
#include "sysdolphin/baselib/debug.h"

#define PAD_STACK(bytes) do { unsigned char _[(bytes)]; } while (0)



struct ParticleConsoleState {
    /* 00 */ u8 initialized : 1; /* ReportConsole_Init (buffer set up); every reader returns early without it */
    /* 00 */ u8 enabled : 1;     /* ReportConsole_SetEnabled: the report callback (ReportConsole_Write) is installed */
    /* 04 */ u8* out_buf;
    /* 08 */ u32 buf_size;
    /* 0C */ int write_pos;  /* Melee's fn_80393C14 local names: the ring write position */
    /* 10 */ u8 x10;
    /* 11 */ u8 line_len;   /* the length of the line being written */
    /* 12 */ u8 x12;
    /* 13 */ u8 x13;
    /* 14 */ int col;       /* the read cursor (hsd_80393E34's col_out / row_out) */
    /* 18 */ int row;
    /* 1C */ int row_offset; /* the cursor row's start, in bytes back from write_pos (ReportConsole_SetPos walks the line lengths) */
    /* 20 */ int row_len;    /* that row's length (the column clamp) */
    /* 24 */ void* x24;
};

static struct ParticleConsoleState reportConsole;

static void ReportConsole_Write(const u8* buf, size_t size)
{
    int i;
    int write_pos;
    u8* out_buf;
    u32 out_size;
    u8 line_len;
    int intr;

    intr = (int)OSDisableInterrupts();
    write_pos = reportConsole.write_pos;
    out_buf = reportConsole.out_buf;
    out_size = reportConsole.buf_size;
    line_len = reportConsole.line_len;

    for (i = 0; i < size; i++) {
        switch (buf[i]) {
        case '\r':
            break;
        case '\n':
            if (line_len != 0 || out_buf[(write_pos + out_size - 1) % out_size] != '\0') {
                out_buf[write_pos] = line_len;
                write_pos = (write_pos + 1) % out_size;
                reportConsole.row_offset++;
                reportConsole.row++;
                line_len = 0;
            }
            break;
        default:
            out_buf[write_pos] = buf[i];
            if (++line_len == 0x36) {
                write_pos = (write_pos + 1) % out_size;
                out_buf[write_pos] = line_len;
                reportConsole.row_offset++;
                reportConsole.row++;
                line_len = 0;
            }
            write_pos = (write_pos + 1) % out_size;
            reportConsole.row_offset++;
            break;
        }
    }
    reportConsole.write_pos = write_pos;
    reportConsole.line_len = line_len;
    (int)OSRestoreInterrupts(intr);
}

s32 ReportConsole_SetEnabled(s32 enable)
{
    struct ParticleConsoleState* sp = &reportConsole;
    s32 old = sp->enabled;

    if (enable != 0) {
        sp->enabled = 1;
        HSD_SetReportCallback(ReportConsole_Write);
    } else {
        sp->enabled = 0;
        HSD_SetReportCallback(NULL);
    }
    return old;
}

void ReportConsole_Init(u8* buf, u32 size)
{
    PAD_STACK(4);
    memset(&reportConsole, 0, sizeof(reportConsole) - sizeof(reportConsole.x24));
    reportConsole.out_buf = buf;
    reportConsole.buf_size = size;
    memset(buf, 0, size);
    reportConsole.initialized = 1;
    reportConsole.enabled = 1;
    HSD_SetReportCallback(ReportConsole_Write);
}

void ReportConsole_GetPos(s32* col_out, s32* row_out)
{
    if (col_out != NULL) {
        *col_out = reportConsole.col;
    }
    if (row_out != NULL) {
        *row_out = reportConsole.row;
    }
}

void ReportConsole_SetPos(u32 col, u32 row)
{
    u8* out_buf;
    u32 byte_val;
    u32 sum;
    u32 buf_size;
    u32 pos;
    u32 counter;

    if (!reportConsole.initialized) {
        return;
    }

    byte_val = reportConsole.line_len;
    counter = 0;
    buf_size = reportConsole.buf_size;
    out_buf = reportConsole.out_buf;
    sum = reportConsole.write_pos + buf_size;
    pos = byte_val;

    while (counter < row && pos < buf_size) {
        pos++;
        byte_val = out_buf[(sum - pos) % buf_size];
        counter++;
        pos += byte_val;
    }

    reportConsole.row = counter;
    reportConsole.row_offset = pos;
    reportConsole.row_len = byte_val;

    if (col < byte_val) {
        reportConsole.col = col;
    } else {
        reportConsole.col = byte_val;
    }
}

static void ReportConsole_MovePos(int col_delta, int row_delta)
{
    u32 byte_val;
    u32 buf_size;
    int* pos_ptr;
    u32 counter;
    u32 pos;
    u32 sum;
    u8* out_buf;

    if (!reportConsole.initialized) {
        return;
    }

    if ((u32) * (pos_ptr = &reportConsole.row_offset) >= (buf_size = reportConsole.buf_size)) {
        ReportConsole_SetPos(reportConsole.col + col_delta, reportConsole.row + row_delta);
        return;
    }

    out_buf = reportConsole.out_buf;
    pos = *pos_ptr;
    byte_val = reportConsole.row_len;
    sum = reportConsole.write_pos + buf_size;

    if (row_delta > 0) {
        counter = 0;

        while (counter < (u32) row_delta && pos < buf_size) {
            pos++;
            byte_val = out_buf[(sum - pos) % buf_size];
            counter++;
            pos += byte_val;
        }

        reportConsole.row += counter;
        *pos_ptr = pos;

        if (col_delta >= 0) {
            int* col_ptr = &reportConsole.col;
            *col_ptr += col_delta;
            if ((u32) *col_ptr > byte_val) {
                *col_ptr = byte_val;
            }
        } else {
            int* col_ptr;
            u32 col = *(col_ptr = &reportConsole.col);
            col_delta = -col_delta;
            if (col > (u32) col_delta) {
                *col_ptr = col - (u32) col_delta;
            } else {
                *col_ptr = 0;
            }
        }
    } else if (row_delta < 0) {
        if (col_delta < 0 && (u32) reportConsole.col < (u32) -col_delta) {
            col_delta = 0;
        } else {
            col_delta = reportConsole.col + col_delta;
        }

        if (row_delta < 0 && (u32) reportConsole.row < (u32) -row_delta) {
            row_delta = 0;
        } else {
            row_delta = reportConsole.row + row_delta;
        }

        ReportConsole_SetPos(col_delta, row_delta);
    }
}

u8 ReportConsole_ReadChar(void)
{
    u8 result;

    if (!reportConsole.initialized) {
        return 0;
    }
    if ((u32) reportConsole.row_offset > reportConsole.buf_size) {
        return 0;
    }
    if ((u32) reportConsole.col < (u32) reportConsole.row_len) {
        result =
            reportConsole.out_buf[(reportConsole.col +
                                  (reportConsole.write_pos + reportConsole.buf_size -
                                   reportConsole.row_offset)) %
                                 reportConsole.buf_size];
        reportConsole.col++;
    } else {
        result = 0;
        ReportConsole_MovePos(0, -1);
        reportConsole.col = 0;
    }
    return result;
}

u8 ReportConsole_ReadCharAt(s32 col, s32 row)
{
    u8 result;

    ReportConsole_SetPos(col, row);
    if (!(result = reportConsole.initialized)) {
        result = 0;
    } else if (reportConsole.row_offset > reportConsole.buf_size) {
        result = 0;
    } else {
        if (reportConsole.col < (u32) reportConsole.row_len) {
            result = reportConsole
                         .out_buf[(reportConsole.col +
                                   (reportConsole.write_pos + reportConsole.buf_size -
                                    reportConsole.row_offset)) %
                                  reportConsole.buf_size];
            reportConsole.col++;
        } else {
            result = 0;
            ReportConsole_MovePos(0, -1);
            reportConsole.col = result;
        }
    }
    return result;
}

