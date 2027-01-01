/* extras.c: MSL_C/MSL_Common/extras.c (strnicmp, stricmp/strcmpi) */
#include "types.h"
#include "msl/ctype.h"
#include "msl/extras.h"
#include "msl/string.h"

int strnicmp(const char* s1, const char* s2, int n) {
    return __msl_strnicmp(s1, s2, n);
}

extern inline int tolower(int c) {
    return (c == -1 ? -1 : (int)__lower_map[c & 0xff]);
}

int strcmpi(const char* s1, const char* s2) {
    char c1, c2;
    while (1) {
        c1 = tolower(*s1++);
        c2 = tolower(*s2++);
        if (c1 < c2) {
            return -1;
        }
        if (c1 > c2) {
            return 1;
        }
        if (c1 == 0) {
            return 0;
        }
    }
}
