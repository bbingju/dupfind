#ifndef DUPFIND_WALKER_H
#define DUPFIND_WALKER_H

#include "dupfind/dynarray.h"
#include "dupfind/progress.h"

#include <stdbool.h>
#include <sys/types.h>

typedef struct {
    char  *path;
    off_t  size;
} file_entry;

int  walker_collect_files(const char **paths, int path_count, bool recursive,
                          progress_ctx *progress, dynarray *out_entries);
void walker_free_entries(dynarray *entries);

#endif
