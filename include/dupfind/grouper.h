#ifndef DUPFIND_GROUPER_H
#define DUPFIND_GROUPER_H

#include "dupfind/dynarray.h"
#include "dupfind/hasher.h"
#include "dupfind/progress.h"

#include <sys/types.h>

typedef struct {
    char     hash_hex[DUPFIND_HASH_HEX_LEN];
    off_t    file_size;
    dynarray paths;          /* dynarray of (char *) — strdup'd copies */
} duplicate_group;

typedef struct {
    dynarray groups;         /* dynarray of duplicate_group */
} duplicate_result;

int  grouper_find_duplicates(dynarray *entries, progress_ctx *progress,
                             duplicate_result *result);
void grouper_free_result(duplicate_result *result);

#endif
