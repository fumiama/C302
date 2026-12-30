#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>
#include "c302.h"

/* Emit an error page on stdout using the CGI length-prefix protocol.
 * msg must be a compile-time string literal so that the body size is known
 * at compile time and no heap allocation is needed. */
static void http_error(errcode_enum_t code, const char *msg) {
    /* Body = template with %s replaced by msg:
     * tmplens[code] excludes both the NUL terminator and the 2-char "%s". */
    uint32_t len = (uint32_t)(tmplens[code] + strlen(msg));
    char stackbuf[128];
    char *str = stackbuf;
    if (len > sizeof(stackbuf)) {
        str = malloc(len);
        if (!str) return; /* cannot report the error anyway */
    }
    snprintf(str, len + 1, types[code], msg);

    const struct iovec iov[2] = {{&len, sizeof(len)}, {str, len}};
    writev(1, iov, 2);
    if (str != stackbuf) free(str);
}

/* Usage: c302 method query_string */
int main(int argc, char **argv) {
    (void)argv; /* argv[1]=method, argv[2]=query_string are unused */
    /* The server may close the connection early; dying from SIGPIPE would be
     * noisy. Ignore it and treat write failures as normal exits. */
    signal(SIGPIPE, SIG_IGN);

    if (argc != 3) {
        http_error(HTTP500, "Argument Count Error.");
        return 1;
    }

    /* Pick a redirect target. time() alone is weak entropy but fine for this
     * use case; mix in the pid to avoid identical choices across processes. */
    int i = (int)((unsigned)time(NULL) ^ (unsigned)getpid()) % (int)(sizeof(urls) / sizeof(urls[0]));

    uint32_t len = (uint32_t)(sizeof(HTTP302HEAD) - 1 + urlsl[i] + 4 + sizeof(CONTENT) - 1);
    const struct iovec iov[4] = {
        {&len, sizeof(len)},
        {HTTP302HEAD, sizeof(HTTP302HEAD) - 1},
        {(char *)urls[i], urlsl[i]},
        {"\r\n\r\n" CONTENT, 4 + sizeof(CONTENT) - 1}
    };
    if (writev(1, iov, 4) != (ssize_t)(len + sizeof(len)))
        return 1;

    return 0;
}

/* Drain any pending "CGIFINRECV" acknowledgement from stdin before exit.
 * Runs as a destructor so it also covers early-return paths; the server only
 * closes its end of the pipe once it has read everything we sent. */
static void __attribute__((destructor)) defer_close_fp(void) {
    fflush(stdout);
    char buf[sizeof(CGIFINRECV)];
    fd_set rfds;
    struct timeval tv = {.tv_sec = 1, .tv_usec = 0};
    FD_ZERO(&rfds);
    FD_SET(0, &rfds);
    if (select(1, &rfds, NULL, NULL, &tv) > 0 && FD_ISSET(0, &rfds)) {
        ssize_t n = read(0, buf, sizeof(buf));
        (void)n; /* nothing to do with the payload */
    }
}
