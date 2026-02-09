#ifndef DUPFIND_DIRGROUP_H
#define DUPFIND_DIRGROUP_H

#include "dupfind/dynarray.h"
#include "dupfind/grouper.h"

typedef struct {
    char    *dir_a;       /* first directory (lexicographic order) */
    char    *dir_b;       /* second directory */
    dynarray basenames;   /* dynarray of (char *) */
} dir_pair_group;

typedef struct {
    dynarray groups;      /* dynarray of dir_pair_group */
} dir_group_result;

int  dirgroup_build(const duplicate_result *dupes, dir_group_result *out);
void dirgroup_free(dir_group_result *result);

#endif
