#include "types.h"
#include "msl/stdio.h"
#include "dolphin/upnp.h"
#include "msl/ctype.h"
#include "msl/string.h"

#define IS_XDIGIT(c) (__ctype_map[(u8)(c)] & 0x20)

s32 UPnPReplaceEscaped(char* s)
{
    char* dst = s;
    char* start = s;
    s32 v;

    while (*s) {
        if (*s == '%' && IS_XDIGIT(s[1]) && IS_XDIGIT(s[2])) {
            if (sscanf(s + 1, "%2x", &v) == 1) {
                s += 3;
                *dst++ = (char)v;
            }
        } else {
            *dst++ = *s++;
        }
    }
    *dst = 0;
    return dst - start;
}

s32 UPnPRemoveSemicolon(char* s) {
    char* out = s;
    char* base = s;
    char c;
    s32 len;

    while ((c = *s) != 0) {
        if (c == ';') {
            while (*++s != 0) {
                if (*s == '/') {
                    *out = *s;
                    s++;
                    out++;
                    break;
                }
            }
        } else {
            *out++ = *s++;
        }
    }
    *out = 0;
    len = out - base;
    return len;
}

char* GoUpper(char* path, int c) {
    char* p = strrchr(path, c);
    if (p == NULL) {
        return NULL;
    } else if (p == path) {
        *++p = 0;
        return p;
    } else {
        *p = 0;
        p = strrchr(path, c);
        if (p == NULL) {
            *path = 0;
            return path;
        } else {
            *++p = 0;
            return p;
        }
    }
}

s32 UPnPRemoveDots(char* src)
{
    char* dst = src;
    char* start = src;
    s32 slash = 0;

    while (*src != 0 && *src != '?' && *src != '#') {
        if (*src == '/') {
            while (*++src == '/') {
            }
            if (!slash) {
                *dst++ = '/';
            }
            slash = 1;
            continue;
        }
        if ((slash || start == src) && *src == '.') {
            if (src[1] == '.' && (src[2] == '/' || src[2] == 0)) {
                *dst = 0;
                src += 2;
                dst = GoUpper(start, '/');
                if (dst == NULL) {
                    return -1;
                }
                slash = 1;
                continue;
            }
            if (src[1] == '/' || src[1] == 0) {
                slash = 1;
                src++;
                continue;
            }
        } else {
            slash = 0;
        }
        *dst++ = *src++;
    }
    *dst = 0;
    return dst - start;
}
