#include "dupfind/grouper.h"
#include "dupfind/walker.h"
#include "dupfind/errors.h"

#include <stdlib.h>
#include <string.h>

#define PARTIAL_HASH_SIZE (4 * 1024)

static int cmp_by_size(const void *a, const void *b)
{
    const file_entry *ea = a;
    const file_entry *eb = b;
    if (ea->size < eb->size) return -1;
    if (ea->size > eb->size) return  1;
    return 0;
}

typedef struct {
    unsigned char hash[DUPFIND_HASH_LEN];
    char         *path;   /* borrowed pointer */
} hash_entry;

static int cmp_hash_entry(const void *a, const void *b)
{
    const hash_entry *ha = a;
    const hash_entry *hb = b;
    return memcmp(ha->hash, hb->hash, DUPFIND_HASH_LEN);
}

/*
 * Given indices into 'hashes' array, collect groups of 2+ identical hashes.
 * For each group, create a duplicate_group and push to result.
 */
static int collect_groups_from_hashes(dynarray *hashes, off_t file_size,
                                      duplicate_result *result)
{
    dynarray_sort(hashes, cmp_hash_entry);

    size_t i = 0;
    while (i < hashes->count) {
        size_t j = i + 1;
        hash_entry *cur = dynarray_get(hashes, i);
        while (j < hashes->count) {
            hash_entry *next = dynarray_get(hashes, j);
            if (memcmp(cur->hash, next->hash, DUPFIND_HASH_LEN) != 0)
                break;
            j++;
        }

        if (j - i >= 2) {
            duplicate_group dg;
            hasher_to_hex(cur->hash, DUPFIND_HASH_LEN, dg.hash_hex);
            dg.file_size = file_size;
            dynarray_init(&dg.paths, sizeof(char *));

            for (size_t k = i; k < j; k++) {
                hash_entry *he = dynarray_get(hashes, k);
                char *p = strdup(he->path);
                if (!p || dynarray_push(&dg.paths, &p) != 0) {
                    free(p);
                    for (size_t m = 0; m < dg.paths.count; m++)
                        free(*(char **)dynarray_get(&dg.paths, m));
                    dynarray_free(&dg.paths);
                    return -1;
                }
            }

            if (dynarray_push(&result->groups, &dg) != 0) {
                for (size_t m = 0; m < dg.paths.count; m++)
                    free(*(char **)dynarray_get(&dg.paths, m));
                dynarray_free(&dg.paths);
                return -1;
            }
        }

        i = j;
    }

    return 0;
}

/*
 * Filter hash entries: keep only entries that share a hash with at least
 * one other entry. Returns a new dynarray (caller must dynarray_free).
 */
static int filter_unique_hashes(dynarray *in, dynarray *out)
{
    dynarray_init(out, sizeof(hash_entry));
    dynarray_sort(in, cmp_hash_entry);

    size_t i = 0;
    while (i < in->count) {
        size_t j = i + 1;
        hash_entry *cur = dynarray_get(in, i);
        while (j < in->count) {
            hash_entry *next = dynarray_get(in, j);
            if (memcmp(cur->hash, next->hash, DUPFIND_HASH_LEN) != 0)
                break;
            j++;
        }
        if (j - i >= 2) {
            for (size_t k = i; k < j; k++) {
                hash_entry *he = dynarray_get(in, k);
                if (dynarray_push(out, he) != 0) {
                    dynarray_free(out);
                    return -1;
                }
            }
        }
        i = j;
    }
    return 0;
}

static int process_size_group(file_entry *group, size_t count,
                              progress_ctx *progress,
                              size_t *hash_current, size_t hash_total,
                              duplicate_result *result)
{
    /* Stage 2a: partial hash to quickly eliminate non-duplicates */
    bool use_partial = (count >= 2 && group[0].size > PARTIAL_HASH_SIZE);

    dynarray candidates;
    if (use_partial) {
        dynarray partial;
        dynarray_init(&partial, sizeof(hash_entry));

        for (size_t i = 0; i < count; i++) {
            hash_entry he;
            he.path = group[i].path;
            if (progress)
                progress_hash(progress, ++(*hash_current), hash_total,
                              group[i].path);
            if (hasher_file_partial_sha256(group[i].path, PARTIAL_HASH_SIZE,
                                           he.hash) != 0)
                continue;
            if (dynarray_push(&partial, &he) != 0) {
                dynarray_free(&partial);
                return -1;
            }
        }

        if (partial.count < 2) {
            dynarray_free(&partial);
            return 0;
        }

        if (filter_unique_hashes(&partial, &candidates) != 0) {
            dynarray_free(&partial);
            return -1;
        }
        dynarray_free(&partial);

        if (candidates.count < 2) {
            dynarray_free(&candidates);
            return 0;
        }
    } else {
        dynarray_init(&candidates, sizeof(hash_entry));
        for (size_t i = 0; i < count; i++) {
            hash_entry he;
            he.path = group[i].path;
            memset(he.hash, 0, DUPFIND_HASH_LEN);
            if (dynarray_push(&candidates, &he) != 0) {
                dynarray_free(&candidates);
                return -1;
            }
        }
    }

    /* Stage 2b: full hash on remaining candidates */
    dynarray full_hashes;
    dynarray_init(&full_hashes, sizeof(hash_entry));

    for (size_t i = 0; i < candidates.count; i++) {
        hash_entry *cand = dynarray_get(&candidates, i);
        hash_entry he;
        he.path = cand->path;
        if (!use_partial && progress)
            progress_hash(progress, ++(*hash_current), hash_total, he.path);
        if (hasher_file_sha256(he.path, he.hash) != 0)
            continue;
        if (dynarray_push(&full_hashes, &he) != 0) {
            dynarray_free(&full_hashes);
            dynarray_free(&candidates);
            return -1;
        }
    }

    dynarray_free(&candidates);

    if (full_hashes.count < 2) {
        dynarray_free(&full_hashes);
        return 0;
    }

    int ret = collect_groups_from_hashes(&full_hashes, group[0].size, result);
    dynarray_free(&full_hashes);
    return ret;
}

/*
 * Count how many files are in size-groups of 2+ (i.e., will need hashing).
 */
static size_t count_hash_candidates(dynarray *entries)
{
    size_t total = 0;
    size_t i = 0;
    while (i < entries->count) {
        file_entry *cur = dynarray_get(entries, i);
        size_t j = i + 1;
        while (j < entries->count) {
            file_entry *next = dynarray_get(entries, j);
            if (next->size != cur->size)
                break;
            j++;
        }
        if (j - i >= 2)
            total += j - i;
        i = j;
    }
    return total;
}

int grouper_find_duplicates(dynarray *entries, progress_ctx *progress,
                            duplicate_result *result)
{
    dynarray_init(&result->groups, sizeof(duplicate_group));

    if (entries->count < 2)
        return 0;

    dynarray_sort(entries, cmp_by_size);

    size_t hash_total = count_hash_candidates(entries);
    size_t hash_current = 0;

    size_t i = 0;
    while (i < entries->count) {
        file_entry *cur = dynarray_get(entries, i);
        size_t j = i + 1;
        while (j < entries->count) {
            file_entry *next = dynarray_get(entries, j);
            if (next->size != cur->size)
                break;
            j++;
        }

        if (j - i >= 2) {
            if (process_size_group(cur, j - i, progress,
                                   &hash_current, hash_total, result) != 0) {
                grouper_free_result(result);
                return -1;
            }
        }

        i = j;
    }

    return 0;
}

void grouper_free_result(duplicate_result *result)
{
    for (size_t i = 0; i < result->groups.count; i++) {
        duplicate_group *dg = dynarray_get(&result->groups, i);
        for (size_t j = 0; j < dg->paths.count; j++)
            free(*(char **)dynarray_get(&dg->paths, j));
        dynarray_free(&dg->paths);
    }
    dynarray_free(&result->groups);
}
