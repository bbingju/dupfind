#include "dupfind/progress.h"

#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

void progress_init(progress_ctx *ctx)
{
    ctx->enabled = isatty(STDERR_FILENO);
    ctx->term_width = 80;

    if (ctx->enabled) {
        struct winsize ws;
        if (ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0)
            ctx->term_width = ws.ws_col;
    }
}

void progress_scan(progress_ctx *ctx, size_t file_count)
{
    if (!ctx->enabled)
        return;
    fprintf(stderr, "\rScanning: %zu files found...", file_count);
}

void progress_hash(progress_ctx *ctx, size_t current, size_t total,
                   const char *path)
{
    if (!ctx->enabled)
        return;

    char line[1024];
    int prefix_len = snprintf(line, sizeof(line),
                              "\rHashing [%zu/%zu]: ", current, total);
    if (prefix_len < 0)
        return;

    int avail = ctx->term_width - prefix_len;
    if (avail < 4) {
        fprintf(stderr, "%s", line);
        return;
    }

    size_t path_len = strlen(path);
    if ((int)path_len <= avail) {
        fprintf(stderr, "%s%-*s", line, avail, path);
    } else {
        /* show ...tail */
        int tail_len = avail - 3;
        if (tail_len < 1) tail_len = 1;
        fprintf(stderr, "%s...%-*s", line, avail - 3,
                path + path_len - tail_len);
    }
}

void progress_done(progress_ctx *ctx)
{
    if (!ctx->enabled)
        return;
    /* clear the line */
    fprintf(stderr, "\r%*s\r", ctx->term_width, "");
}
