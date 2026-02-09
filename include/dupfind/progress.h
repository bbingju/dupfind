#ifndef DUPFIND_PROGRESS_H
#define DUPFIND_PROGRESS_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    bool enabled;
    int  term_width;
} progress_ctx;

void progress_init(progress_ctx *ctx);
void progress_scan(progress_ctx *ctx, size_t file_count);
void progress_hash(progress_ctx *ctx, size_t current, size_t total,
                   const char *path);
void progress_done(progress_ctx *ctx);

#endif
