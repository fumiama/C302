#ifndef _C302_H_
#define _C302_H_

#include <stdint.h>

/* CGI wire protocol (see simple-http-server README):
 * stdout: [uint32_t body length][body bytes]
 * stdin : server writes "CGIFINRECV" after it has consumed the whole body */
#define CGIFINRECV "CGIFINRECV"

#define SERVER_STRING "Server: C302 by Fumiama/1.0\r\n"
#define HTTP302 "HTTP/1.1 302 Found\r\n"
#define CONTENT_TYPE "Content-Type: text/html; charset=utf-8\r\n"
/* Content-Length is fixed at 11 because the body "<P>Found.\r\n" is constant */
#define CONTENT_LENGTH "Content-Length: 11\r\n"
#define LOCATION "Location: "
#define HTTP302HEAD HTTP302 SERVER_STRING CONTENT_TYPE CONTENT_LENGTH LOCATION

#define CONTENT "<P>Found.\r\n"

/* Error page templates. The %s message must be a compile-time literal so that
 * the body length can be computed with sizeof() instead of strlen(). */
#define H400 "HTTP/1.0 400 BAD REQUEST\r\nContent-Type: text/html\r\n\r\n<P>%s\r\n"
#define H404 "HTTP/1.0 404 NOT FOUND\r\nContent-Type: text/html\r\n\r\n<HTML><TITLE>Not Found</TITLE>\r\n<BODY><P>%s\r\n</BODY></HTML>\r\n"
#define H500 "HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/html\r\n\r\n<P>%s\r\n"

enum errcode_enum_t {HTTP400, HTTP404, HTTP500};
typedef enum errcode_enum_t errcode_enum_t;

/* Parallel arrays indexed by errcode_enum_t.
 * types[] holds the format template; tmplens[] is its length WITHOUT the %s
 * placeholder (i.e. sizeof(types[i]) - 1 - 2), so that
 * body length = tmplens[code] + strlen(msg) can be computed at runtime. */
static const char* const types[] = {H400, H404, H500};
static const uint8_t tmplens[] = {
    sizeof(H400) - 1 - 2,
    sizeof(H404) - 1 - 2,
    sizeof(H500) - 1 - 2
};

/* Redirect targets. urlsl[] is derived from the literals via a macro applied
 * to each string, so it can never drift out of sync with urls[].
 * NOTE: sizeof() on an element of `const char* const urls[]` yields the size
 * of the POINTER (8), not the string; the macro must be applied to the string
 * literals themselves. */
#define URLLEN(s) ((uint16_t)(sizeof(s) - 1))

static const char* const urls[] = {
    "https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/hitori.png",   // 後藤ひとり
    "https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/nijika.png",   // 伊地知虹夏
    "https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/ryo.png",      // 山田リョウ
    "https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/ikuyo.png"     // 喜多郁代
};

static const uint16_t urlsl[] = {
    URLLEN("https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/hitori.png"),
    URLLEN("https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/nijika.png"),
    URLLEN("https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/ryo.png"),
    URLLEN("https://raw.githubusercontent.com/fumiama/C302/refs/heads/main/imgs/ikuyo.png")
};

#endif /* _C302_H_ */
