#include "types.h"
#include "msl/string.h"
#include "msl/ctype.h"
#include "msl/extras.h"
#include "dolphin/upnp.h"
#include "msl/stdio.h"

/* The SIP / HTTP message parser of the UPnP library. The header-end search of HTTPAddHeader and the request-URI token of
 * HTTPCreateRequest are plain static helpers: their literals take their slots where they are defined; both are inlined and
 * the linker strips their out-of-line copies. */

static inline int IsSpaceOrTab(char c)
{
    int r = 1;
    if (c != ' ' && c != '\t') {
        r = 0;
    }
    return r;
}

static inline char* skipBlanks(const char* p)
{
    while (IsSpaceOrTab(*p)) {
        p++;
    }
    return (char*) p;
}

static inline char* skipws(char* p, char** endp)
{
    p = skipBlanks(p);
    if (p[0] == 0xD && p[1] == 0xA) {
        if (!IsSpaceOrTab(p[2])) {
            *endp = NULL;
            return p + 2;
        }
        p += 2;
        p = skipBlanks(p);
    }
    *endp = p;
    return p;
}

#pragma push
#pragma auto_inline off
char* HTTPSkipSpaces(char* p, char** endp)
{
    return skipws(p, endp);
}
#pragma pop

#pragma push
#pragma auto_inline off
char *HTTPReadToken(char *s, char **start, s32 *len)
{
    *start = NULL;
    *len = 0;
    while (*s != 0 && (isalpha(*s) || isdigit(*s) || strchr("-.!%*_+`'~", *s))) {
        if (*start == NULL) {
            *start = s;
        }
        s++;
        *len += 1;
    }
    return s;
}
#pragma pop

char* HTTPSkipHeaderField(char* p) {
    for (;;) {
        char c = p[0];
        if (c == 0xd && p[1] == 0xa) {
            s8 d = p[2];
            BOOL ws = TRUE;
            if (d != 0x20 && d != 0x9) ws = FALSE;
            if (!ws) return p + 2;
        } else {
            if ((s8)c == 0) return p;
        }
        p++;
    }
}

/* Ported from the recovered C in refs/kar_wj (identical DOL); attribution: that project's authors. */

static inline s32 isProto(char* tok, s32 len) {
    if (len == 4 && (s32)strncmp(tok, "HTTP", 4) == 0) {
        return 1;
    }
    if (len == 3 && (s32)strncmp(tok, "SIP", 3) == 0) {
        return 1;
    }
    return 0;
}

char *__HTTPGetVersion(char *s, char **start, s32 *arg2) {
    char *major;
    char *p = s;
    char *word;
    char *tok;
    char *next;
    s32 len;
    BOOL flag;

    *start = NULL;
    *arg2 = 0;
    tok = NULL;
    len = 0;
    while (*p != 0 && (isalpha(*p) || isdigit(*p) || strchr("-.!%*_+`'~", *p))) {
        if (tok == NULL) {
            tok = p;
        }
        len++;
        p++;
    }
    if (tok == NULL) {
        return p;
    }
    word = tok;
    if (len == 4 && strncmp(word, "HTTP", 4) == 0) {
        flag = TRUE;
    } else if (len == 3 && strncmp(word, "SIP", 3) == 0) {
        flag = TRUE;
    } else {
        flag = FALSE;
    }
    if (!flag) {
        return NULL;
    }
    next = p + 1;
    if (*p != '/') {
        return NULL;
    }
    major = next;
    tok = NULL;
    while (isdigit(*major)) {
        if (tok == NULL) {
            tok = major;
        }
        major++;
    }
    if (tok == NULL) {
        return major;
    }
    if (*major != '.') {
        return major;
    }
    next = major + 1;
    tok = NULL;
    while (isdigit(*next)) {
        if (tok == NULL) {
            tok = next;
        }
        next++;
    }
    if (tok == NULL) {
        return next;
    }
    *start = s;
    *arg2 = next - s;
    return next;
}

#pragma push
#pragma auto_inline off
char* HTTPReadUntil(char* p, char* set, char** out, s32* len) {
    char* q;
    *out = 0;
    *len = 0;
    for (q = p; *q != 0 && strchr(set, *q) == 0; q++) {
    }
    *out = p;
    *len = q - p;
    return q;
}
#pragma pop

static inline s32 cmpn(char* a, char* b, u32 n)
{
    u32 i;
    s8 ca;
    s8 cb;

    for (i = 0; i < n; i++) {
        ca = tolower((s8) *a++);
        cb = tolower((s8) *b++);
        if (ca < cb) {
            return -1;
        } else if (ca > cb) {
            return 1;
        } else if (ca == 0) {
            return 0;
        }
    }
    return 0;
}
static inline void readToken(char** pp, char** tok, s32* len) {
    char* p = *pp;
    *tok = NULL;
    *len = 0;
    while ((s8) *p != 0 && (isalpha((s8) *p) != 0 || isdigit((s8) *p) != 0 || strchr("-.!%*_+`'~", (s8) *p) != NULL)) {
        if (*tok == NULL) {
            *tok = p;
        }
        (*len)++;
        p++;
    }
    *pp = p;
}
static inline void nextParam(char** pp, char** tok) {
    char* p = HTTPSkipSpaces(*pp, tok);
    if (*tok == NULL) {
        *pp = p;
        return;
    }
    if (**tok != 0x3B) {
        *tok = NULL;
        *pp = p;
        return;
    }
    *pp = HTTPSkipSpaces(p + 1, tok);
}
#pragma push
#pragma opt_dead_assignments off
/* Header parameter lookup: walks the ";"-separated tokens of line and returns the text after the token that
   matches key (case-insensitive), or NULL. */
char* __HTTPGetParameter(u8* line, char* key)
{
    char* tok;
    char* p;
    s32 len;
    char* end;
    char* r; /* unused, but GC/1.2.5n still gives it the stack slot above tok */
    char c;

    do {
        p = (char*) line;
        readToken(&p, &tok, &len);
        line = (u8*) p;
        if (len > 0 && cmpn(tok, key, len) == 0 && (s8) key[len] == 0) {
            p = skipws((char*) line, &end);
            if (end == NULL) {
                return tok + len;
            }
            return p;
        }
        while ((c = *p) != 0x3B) {
            if ((s8) c == 0) {
                p = NULL;
                break;
            }
            if ((s8) c == 0xD && p[1] == 0xA) {
                if (!IsSpaceOrTab(p[2])) {
                    p = NULL;
                    break;
                }
                p += 2;
            }
            p += 1;
        }
        if (p == NULL) {
            return NULL;
        }
        nextParam(&p, &tok);
        line = (u8*) p;
    } while (tok != NULL);
    return NULL;
}
#pragma pop

static inline s32 isWS(char c) {
    return c == ' ' || c == '\t';
}

s32 HTTPReadStatus(char* s) {
    char* tok = NULL;
    s32 len = 0;
    char* p = s;
    s32 n;

    while (*p != 0 && (isalpha(*p) || isdigit(*p) || strchr("-.!%*_+`'~", *p))) {
        if (tok == NULL) {
            tok = p;
        }
        p++;
        len++;
    }
    if (tok == NULL) {
        return -1;
    }
    if (!isProto(tok, len)) {
        return -1;
    }
    p = __HTTPGetVersion(s, &tok, &len);
    if (tok == NULL) {
        return -1;
    }
    if (!isWS(*p)) {
        return -1;
    }
    tok = NULL;
    p++;
    len = 0;
    while (isdigit(*p)) {
        if (tok == NULL) {
            tok = p;
        }
        p++;
        len++;
    }
    if (tok == NULL || len != 3) {
        return -1;
    }
    if (!isWS(*p)) {
        return -1;
    }
    n = 0;
    while (len > 0) {
        n *= 10;
        n += *tok - '0';
        len--;
        tok++;
    }
    return n;
}

static void findHeaderEnd(char* s, char** end) {
    *end = strstr(s, "\r\n\r\n");
}

/* SIP start-line parser: copies the protocol token or the request URI into out (at most 15 chars).
   Returns its length, 0 when the line does not parse, -1 on error. */
s32 HTTPGetProtocol(char* msg, char* out) {
    char* p;
    char* tok;
    s32 len;
    char* q;
    s32 l;

    p = msg;
    readToken(&p, &tok, &len);
    if (tok == NULL) {
        return -1;
    }
    if (isProto(tok, l = len)) {
        __HTTPGetVersion(tok, &tok, &len);
        if (tok == NULL) {
            return -1;
        }
    } else {
        if (!isWS(*p)) {
            return 0;
        }
        tok = NULL;
        q = p + 1;
        len = 0;
        while (*q != 0 && strchr(" ", *q) == NULL) {
            q++;
        }
        tok = p + 1;
        len = q - (p + 1);
        if (tok == NULL) {
            return -1;
        }
        if (!isWS(*q)) {
            return 0;
        }
        q = __HTTPGetVersion(q + 1, &tok, &len);
        if (q == NULL) {
            return -1;
        }
        if (*q == 0) {
            return 0;
        }
        if (tok == NULL) {
            return -1;
        }
    }
    if (len >= 16) {
        return -1;
    }
    memcpy(out, tok, len);
    out[len] = 0;
    return len;
}

s32 HTTPGetMethod(char *msg, char *out)
{
    char *p = msg;
    BOOL flag;
    char *word;
    char *start = NULL;
    s32 len = 0;
    s32 dummy;

    while (*p != 0 && (isalpha(*p) || isdigit(*p) || strchr("-.!%*_+`'~", *p))) {
        if (start == NULL) {
            start = p;
        }
        len++;
        p++;
    }
    if (start == NULL) {
        return -1;
    }
    word = start;
    if (len == 4 && (s32)strncmp(word, "HTTP", 4) == 0) {
        flag = TRUE;
    }
    else if (len == 3 && (s32)strncmp(word, "SIP", 3) == 0) {
        flag = TRUE;
    }
    else {
        flag = FALSE;
    }
    if (flag) {
        return -1;
    }
    if (len >= 0x10) {
        return -1;
    }
    memcpy(out, start, len);
    out[len] = 0;
    if (*p == 0) {
        return 0;
    }
    if (*p != ' ') {
        return -1;
    }
    return len;
}

static inline void skipTo(char** pp) {
    char* p = *pp;
    while (*p != 0 && strchr(" ", *p) == NULL) {
        p++;
    }
    *pp = p;
}
/* Request-line parser: rejects a status line (first token is the protocol name), then copies the request URI
   after the method into out (at most max chars). Returns the URI length, 0 when the line ends first, -1 on error. */
s32 HTTPGetRequestURI(char* msg, char* out, s32 max) {
    char* p;
    char* tok;
    s32 len;
    char* q;
    s32 n;
    p = msg;
    readToken(&p, &tok, &len);
    if (isProto(tok, len)) {
        return -1;
    }
    if (!isWS(*p)) {
        return -1;
    }
    q = p + 1;
    skipTo(&q);
    tok = p + 1;
    len = q - (p + 1);
    if (tok == NULL) {
        return -1;
    }
    if (*q == 0) {
        return 0;
    }
    n = len < max ? len : max;
    max = n;
    memmove(out, tok, max);
    out[n] = 0;
    return len;
}

static inline char* GetValue(char* p, char** value)
{
    if (*(s8*)p != ':') {
        *value = NULL;
        return NULL;
    }
    return HTTPSkipSpaces(p + 1, value);
}

static inline void SkipLine(char** pp)
{
    for (;;) {
        char c = (*pp)[0];
        if (c == '\r' && (*pp)[1] == '\n') {
            if (!IsSpaceOrTab((*pp)[2])) {
                *pp += 2;
                return;
            }
        } else if ((s8)c == 0) {
            *pp = (char*)(u32)*pp;
            return;
        }
        (*pp)++;
    }
}

s32 HTTPGetHeader(char* msg, char* nm, char* out, s32 size)
{
    s32 t;
    char* name = nm;
    char* buf = msg;
    char* value;
    s32 len;
    char* key;
    s32 n;
    char* e;
    char* p;

    if (size < 1) {
        return -1;
    }
    {
        char* nl = strchr(buf, '\n');
        s32 l;

        if (nl != NULL) {
            value = buf;
            l = nl - buf - 1;
            buf = nl + 1;
        } else {
            value = NULL;
            l = 0;
        }
        if (l <= 0) {
            return -1;
        }
    }
    value = NULL;
    while (buf != NULL) {
        p = HTTPReadToken(buf, &key, &len);
        if (key == NULL) {
            buf = NULL;
            break;
        }
        if (strnicmp(key, name, len) == 0 && name[len] == 0) {
            while (IsSpaceOrTab(*p)) {
                p++;
            }
            buf = GetValue(p, &value);
            if (buf == NULL) {
                buf = NULL;
            }
            break;
        }
        buf = HTTPSkipHeaderField(p);
    }
    if (buf == NULL) {
        return -1;
    }
    if (value != NULL) {
        SkipLine(&buf);
        n = t = buf - value;
        n -= 2;
        for (e = value + n; n > 0 && IsSpaceOrTab(e[-1]); e--, n--) {
        }
        size = n < size ? n : size;
        memcpy(out, value, size);
    } else {
        n = 0;
        size = 0;
    }
    out[size] = 0;
    return n;
}

static void getURI(char* b, char** tok, s32* len) {
    *tok = strchr(b, '<');
    if (*tok != NULL) {
        HTTPReadUntil(*tok + 1, " >", tok, len);
    } else {
        HTTPReadUntil(b, " ;", tok, len);
    }
}

s32 HTTPGetParameter(char *value, char *name, s8 *out)
{
    char *end;
    char *p;
    s32 n = 0;
    s32 dummy;

    p = __HTTPGetParameter((u8*)value, name);
    if (p != NULL && *p == '=') {
        p = HTTPSkipSpaces(p, &end);
        if (end != NULL) {
            if (*end != '=') {
                end = NULL;
            } else {
                HTTPSkipSpaces(p + 1, &end);
            }
        }
        if (end != NULL) {
            while (strchr(" ;\t\r\n", *end) == NULL && *end != 0) {
                out[n++] = *end++;
            }
        }
    }
    out[n] = 0;
    return n;
}

s32 HTTPGetStatus(char* msg) {
    return HTTPReadStatus(msg);
}

s32 HTTPAddHeader(char* buf, char* name, char* value) {
    char* p;
    s32 n;
    findHeaderEnd(buf, &p);
    if (p == 0) {
        return -1;
    }
    n = (s32)sprintf(p, "\r\n%s: %s\r\n\r\n", name, value);
    return n + (p - buf);
}

s32 HTTPCreateRequest(char *dst, char *method, char *uri, char *version)
{
  s32 pad[2];
  s32 len;
  char *new_var;
  char *start;
  char *tok;
  start = dst;
  strcpy(dst, method);
  new_var = uri;
  dst += strlen(method);
  *(dst++) = ' ';
  getURI(new_var, &tok, &len);
  memmove(dst, tok, len);
  dst[len] = 0;
  if (len <= 0)
  {
    return -1;
  }
  dst += len;
  *(dst++) = ' ';
  strcpy(dst, version);
  dst += strlen(version);
  strcpy(dst, "\r\n");
  strcpy(dst + 2, "\r\n");
  return (dst + 4) - start;
}

s32 HTTPCreateResponse(char* dst, s32 code, char* reason, char* version) {
    char* start = dst;
    s32 n = (s32)sprintf(dst, "%s %d %s\r\n", version, code, reason);
    dst += n;
    strcpy(dst, "\r\n");
    return (dst + 2) - start;
}
