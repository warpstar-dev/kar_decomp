#include "types.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "msl/stdlib.h"
#include "dolphin/socket.h"
#include "dolphin/upnp.h"

/* The HTTP server's response half: status texts, the MIME table and the response writers. The HTML error body
 * (SendResponseStatus) and the Content-Type text (SendResponseOK) are plain static helpers defined ahead of SendResponseOK:
 * their strings come before SendResponseOK's own; both are inlined and the linker strips their copies. */

typedef struct MimeEntry {
    char* ext;
    char* type;
    char* subtype;
} MimeEntry;

char* Status1xx[2] = {
    "Continue",
    "Switching Protocols",
};

static char* Status2xx[7] = {
    "OK",
    "Created",
    "Accepted",
    "Non-Authoratative Information",
    "No Content",
    "Reset Content",
    "Partial Content",
};

static char* Status3xx[8] = {
    "Multiple Choices",
    "Moved Permanently",
    "Found",
    "See Other",
    "Not Modified",
    "Use Proxy",
    "",
    "Temporary Redirect",
};

static char* Status4xx[18] = {
    "Bad Request",
    "Unauthorized",
    "Payment Required",
    "Forbidden",
    "Not Found",
    "Method Not Allowed",
    "Not Acceptable",
    "Proxy Authentication Required",
    "Request Timeout",
    "Conflict",
    "Gone",
    "Length Required",
    "Precondition Failed",
    "Request Entity Too Large",
    "Request-URI Too Long",
    "Unsupported Media Type",
    "Requested Range Not Satisfiable",
    "Expectation Failed",
};

static char* Status5xx[6] = {
    "Internal Server Error",
    "Not Implemented",
    "Bad Gateway",
    "Service Unavailable",
    "Gateway Timeout",
    "HTTP Version Not Supported",
};

const MimeEntry MediaType[0x45] = {
    { "aif", "audio", "aiff" },
    { "aifc", "audio", "aiff" },
    { "aiff", "audio", "aiff" },
    { "asf", "video", "x-ms-asf" },
    { "asx", "video", "x-ms-asf" },
    { "au", "audio", "basic" },
    { "avi", "video", "msvideo" },
    { "bmp", "image", "bmp" },
    { "dcr", "application", "x-director" },
    { "dib", "image", "bmp" },
    { "dir", "application", "x-director" },
    { "dxr", "application", "x-director" },
    { "gif", "image", "gif" },
    { "hta", "text", "hta" },
    { "htm", "text", "html" },
    { "html", "text", "html" },
    { "jar", "application", "java-archive" },
    { "jfif", "image", "pjpeg" },
    { "jpe", "image", "jpeg" },
    { "jpeg", "image", "jpeg" },
    { "jpg", "image", "jpeg" },
    { "js", "application", "x-javascript" },
    { "kar", "audio", "midi" },
    { "m3u", "audio", "mpegurl" },
    { "mid", "audio", "midi" },
    { "midi", "audio", "midi" },
    { "mov", "video", "quicktime" },
    { "mp2v", "video", "x-mpeg2" },
    { "mp3", "audio", "mpeg" },
    { "mpe", "video", "mpeg" },
    { "mpeg", "video", "mpeg" },
    { "mpg", "video", "mpeg" },
    { "mpv", "video", "mpeg" },
    { "mpv2", "video", "x-mpeg2" },
    { "pdf", "application", "pdf" },
    { "pjp", "image", "jpeg" },
    { "pjpeg", "image", "jpeg" },
    { "plg", "text", "html" },
    { "pls", "audio", "scpls" },
    { "png", "image", "png" },
    { "qt", "video", "quicktime" },
    { "ram", "audio", "x-pn-realaudio" },
    { "rmi", "audio", "mid" },
    { "rmm", "audio", "x-pn-realaudio" },
    { "rtf", "application", "rtf" },
    { "shtml", "text", "html" },
    { "smf", "audio", "midi" },
    { "snd", "audio", "basic" },
    { "spl", "application", "futuresplash" },
    { "ssm", "application", "streamingmedia" },
    { "swf", "application", "x-shockwave-flash" },
    { "tar", "application", "tar" },
    { "tcl", "application", "x-tcl" },
    { "text", "text", "plain" },
    { "tif", "image", "tiff" },
    { "tiff", "image", "tiff" },
    { "txt", "text", "plain" },
    { "ulw", "audio", "basic" },
    { "wav", "audio", "wav" },
    { "wax", "audio", "x-ms-wax" },
    { "wm", "video", "x-ms-wm" },
    { "wma", "audio", "x-ms-wma" },
    { "wmv", "video", "x-ms-wmv" },
    { "wvx", "video", "x-ms-wvx" },
    { "xbm", "image", "x-xbitmap" },
    { "xml", "text", "xml" },
    { "xsl", "text", "xml" },
    { "z", "application", "x-compress" },
    { "zip", "application", "zip" },
};

char* GetStatusString(s32 code) {
    s32 q;
    u32 r;

    if (code < 100) {
        if (code >= 600) {
            return 0;
        }
    }
    r = code % 100;
    q = code / 100;
    if (q == 1) {
        if (r < 2) {
            return Status1xx[r];
        }
    }
    if (q == 2) {
        if (r < 7) {
            return Status2xx[r];
        }
    }
    if (q == 3) {
        if (r < 8) {
            return Status3xx[r];
        }
    }
    if (q == 4) {
        if (r < 0x12) {
            return Status4xx[r];
        }
    }
    if (q == 5) {
        if (r < 6) {
            return Status5xx[r];
        }
    }
    return 0;
}

static s32 compare(char* a, char** b) {
    return strcmpi(a, *b);
}

static void makeBody(char* body, int* pn, int code, char* reason) {
    *pn = sprintf(body, "<HTML><HEAD>");
    *pn += sprintf(body + *pn, "<TITLE>%d %s</TITLE>", code, reason);
    *pn += sprintf(body + *pn, "</HEAD><BODY>");
    *pn += sprintf(body + *pn, "<H1>%s</H1>", reason);
    sprintf(body + *pn, "</BODY></HTML>");
}

static inline BOOL lookup(const char* ext, char** type, char** subtype) {
    MimeEntry* e = bsearch(ext, MediaType, 0x45, 0xC, (int (*)(const void*, const void*))compare);
    if (e != NULL) {
        *type = e->type;
        *subtype = e->subtype;
        return TRUE;
    }
    return FALSE;
}

static inline BOOL getmime(const char* name, char** type, char** subtype) {
    BOOL found = FALSE;
    char* dot = strrchr(name, '.');
    if (dot != NULL) {
        if (lookup(dot + 1, type, subtype)) {
            found = TRUE;
        }
    }
    return found;
}

static void getContentType(char* out, const char* name, char** type, char** subtype) {
    if (!getmime(name, type, subtype)) {
        *type = "application";
        *subtype = "octet-stream";
    }
    snprintf(out, 0x40, "%s/%s", *type, *subtype);
}

BOOL SendResponseOK(s32 sock, s32 len, const char* name, const char* lang) {
    char buf[0x100];
    char ctype[0x40];
    char num[0x10];
    char* subtype;
    char* type;

    HTTPCreateResponse(buf, 0xC8, "OK", "HTTP/1.1");
    HTTPAddHeader(buf, "Connection", "close");
    if (strlen(lang) != 0) {
        HTTPAddHeader(buf, "Content-Language", "ja");
    }
    getContentType(ctype, name, &type, &subtype);
    HTTPAddHeader(buf, "Content-Type", ctype);
    (s32)sprintf(num, "%d", len);
    if (SOWrite(sock, buf, HTTPAddHeader(buf, "Content-Length", num)) < 0) {
        return FALSE;
    }
    return TRUE;
}

int SendResponseStatus(int sock, int code, char* flags)
{
    char* reason;
    int n;
    int len;
    char buf[256];
    char body[256];
    char tmp[16];
    int unused; /* unused local; mwcc 1.2.5n still gives it a stack slot */
    char c;
    int hasBody;

    hasBody = 0;
    GetStatusString(code);
    len = HTTPCreateResponse(buf, code, GetStatusString(code), "HTTP/1.1");
    while ((c = *flags++) != 0) {
        if (c == 'C') {
            len = HTTPAddHeader(buf, "Connection", "close");
        } else if (c == 'A') {
            len = HTTPAddHeader(buf, "Allow", "GET, HEAD");
        } else if (c == 'B') {
            hasBody = 1;
            reason = GetStatusString(code);
            makeBody(body, &n, code, reason);
            n = (int)strlen(body);
            sprintf(tmp, "%d", n);
            len = HTTPAddHeader(buf, "Content-Length", tmp);
        }
    }
    if (hasBody && 0x100 - len > n) {
        len += sprintf(buf + len, body);
    }
    if (SOWrite(sock, buf, len) < 0) {
        return 0;
    }
    SOShutdown(sock, 1);
    return 1;
}
