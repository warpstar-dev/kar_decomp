/* locale.c: the "C" locale. Nothing calls setlocale, so only its string is left in the binary, behind __lconv's. */
#include "msl/locale.h"
#include "msl/stddef.h"
#include "msl/string.h"

#define CHAR_MAX 0x7F

struct lconv __lconv = {
    ".", "", "", "", "", "", "", "", "",
    CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
    "",
    CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
};

char* setlocale(int category, const char* locale)
{
    if (locale == NULL || strcmp(locale, "") == 0 || strcmp(locale, "C") == 0) {
        return "C";
    }
    return NULL;
}
