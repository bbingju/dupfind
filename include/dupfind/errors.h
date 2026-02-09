#ifndef DUPFIND_ERRORS_H
#define DUPFIND_ERRORS_H

void dupfind_warn(const char *fmt, ...);
void dupfind_error(const char *fmt, ...);
void dupfind_warn_errno(const char *fmt, ...);
void dupfind_error_errno(const char *fmt, ...);

#endif
