#include "dupfind/errors.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static void vmsg(const char *level, const char *fmt, va_list ap)
{
    fprintf(stderr, "dupfind: %s: ", level);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
}

static void vmsg_errno(const char *level, const char *fmt, va_list ap)
{
    int saved = errno;
    fprintf(stderr, "dupfind: %s: ", level);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, ": %s\n", strerror(saved));
}

void dupfind_warn(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vmsg("warning", fmt, ap);
    va_end(ap);
}

void dupfind_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vmsg("error", fmt, ap);
    va_end(ap);
}

void dupfind_warn_errno(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vmsg_errno("warning", fmt, ap);
    va_end(ap);
}

void dupfind_error_errno(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vmsg_errno("error", fmt, ap);
    va_end(ap);
}
