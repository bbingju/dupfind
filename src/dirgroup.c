#include "dupfind/dirgroup.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    char *dir_a;
    char *dir_b;
    char *basename;
} dir_tuple;

static const char *path_basename(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* Return strdup'd directory portion (with trailing slash). */
static char *path_dirname(const char *path)
{
    const char *slash = strrchr(path, '/');
    if (!slash)
        return strdup("./");
    size_t len = (size_t)(slash - path) + 1; /* include the slash */
    char *dir = malloc(len + 1);
    if (!dir)
        return NULL;
    memcpy(dir, path, len);
    dir[len] = '\0';
    return dir;
}

static int tuple_cmp(const void *a, const void *b)
{
    const dir_tuple *ta = a;
    const dir_tuple *tb = b;
    int c = strcmp(ta->dir_a, tb->dir_a);
    if (c != 0) return c;
    c = strcmp(ta->dir_b, tb->dir_b);
    if (c != 0) return c;
    return strcmp(ta->basename, tb->basename);
}

int dirgroup_build(const duplicate_result *dupes, dir_group_result *out)
{
    dynarray_init(&out->groups, sizeof(dir_pair_group));

    /* Step 1: build flat list of (dir_a, dir_b, basename) tuples */
    dynarray tuples;
    dynarray_init(&tuples, sizeof(dir_tuple));

    for (size_t gi = 0; gi < dupes->groups.count; gi++) {
        duplicate_group *g = dynarray_get((dynarray *)&dupes->groups, gi);

        for (size_t i = 0; i < g->paths.count; i++) {
            char **pi = dynarray_get(&g->paths, i);
            const char *base_i = path_basename(*pi);

            for (size_t j = i + 1; j < g->paths.count; j++) {
                char **pj = dynarray_get(&g->paths, j);
                const char *base_j = path_basename(*pj);

                if (strcmp(base_i, base_j) != 0)
                    continue;

                char *dir_i = path_dirname(*pi);
                char *dir_j = path_dirname(*pj);
                if (!dir_i || !dir_j) {
                    free(dir_i);
                    free(dir_j);
                    goto fail;
                }

                dir_tuple t;
                if (strcmp(dir_i, dir_j) <= 0) {
                    t.dir_a = dir_i;
                    t.dir_b = dir_j;
                } else {
                    t.dir_a = dir_j;
                    t.dir_b = dir_i;
                }
                t.basename = strdup(base_i);
                if (!t.basename) {
                    free(t.dir_a);
                    free(t.dir_b);
                    goto fail;
                }

                if (dynarray_push(&tuples, &t) != 0) {
                    free(t.dir_a);
                    free(t.dir_b);
                    free(t.basename);
                    goto fail;
                }
            }
        }
    }

    /* Step 2: sort tuples */
    dynarray_sort(&tuples, tuple_cmp);

    /* Step 3: group by (dir_a, dir_b) and deduplicate basenames */
    for (size_t i = 0; i < tuples.count; ) {
        dir_tuple *cur = dynarray_get(&tuples, i);

        dir_pair_group grp;
        grp.dir_a = strdup(cur->dir_a);
        grp.dir_b = strdup(cur->dir_b);
        if (!grp.dir_a || !grp.dir_b) {
            free(grp.dir_a);
            free(grp.dir_b);
            goto fail;
        }
        dynarray_init(&grp.basenames, sizeof(char *));

        /* Collect basenames for this directory pair */
        const char *prev_base = NULL;
        while (i < tuples.count) {
            dir_tuple *t = dynarray_get(&tuples, i);
            if (strcmp(t->dir_a, grp.dir_a) != 0 ||
                strcmp(t->dir_b, grp.dir_b) != 0)
                break;

            /* Skip duplicate basenames (list is sorted) */
            if (prev_base == NULL || strcmp(t->basename, prev_base) != 0) {
                char *bn = strdup(t->basename);
                if (!bn || dynarray_push(&grp.basenames, &bn) != 0) {
                    free(bn);
                    /* Free already-built group */
                    for (size_t k = 0; k < grp.basenames.count; k++) {
                        char **p = dynarray_get(&grp.basenames, k);
                        free(*p);
                    }
                    dynarray_free(&grp.basenames);
                    free(grp.dir_a);
                    free(grp.dir_b);
                    goto fail;
                }
                prev_base = t->basename;
            }
            i++;
        }

        if (dynarray_push(&out->groups, &grp) != 0) {
            for (size_t k = 0; k < grp.basenames.count; k++) {
                char **p = dynarray_get(&grp.basenames, k);
                free(*p);
            }
            dynarray_free(&grp.basenames);
            free(grp.dir_a);
            free(grp.dir_b);
            goto fail;
        }
    }

    /* Free tuples */
    for (size_t i = 0; i < tuples.count; i++) {
        dir_tuple *t = dynarray_get(&tuples, i);
        free(t->dir_a);
        free(t->dir_b);
        free(t->basename);
    }
    dynarray_free(&tuples);
    return 0;

fail:
    for (size_t i = 0; i < tuples.count; i++) {
        dir_tuple *t = dynarray_get(&tuples, i);
        free(t->dir_a);
        free(t->dir_b);
        free(t->basename);
    }
    dynarray_free(&tuples);
    dirgroup_free(out);
    return -1;
}

void dirgroup_free(dir_group_result *result)
{
    for (size_t i = 0; i < result->groups.count; i++) {
        dir_pair_group *grp = dynarray_get(&result->groups, i);
        free(grp->dir_a);
        free(grp->dir_b);
        for (size_t j = 0; j < grp->basenames.count; j++) {
            char **p = dynarray_get(&grp->basenames, j);
            free(*p);
        }
        dynarray_free(&grp->basenames);
    }
    dynarray_free(&result->groups);
}
