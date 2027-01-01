#ifndef MSL_SCANF_H
#define MSL_SCANF_H

/* The string source of sscanf / vsscanf (MSL scanf.h; scanf.c's __StringRead reads through it). */
typedef struct {
    char* NextChar;
    int NullCharDetected;
} __InStrCtrl;

#endif
