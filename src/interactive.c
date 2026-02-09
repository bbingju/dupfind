#include "dupfind/interactive.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Read a trimmed line from |in|. Returns NULL on EOF. Caller must free(). */
static char *read_line(FILE *in)
{
    char buf[256];
    if (!fgets(buf, sizeof(buf), in))
        return NULL;
    /* strip trailing newline */
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
        buf[--len] = '\0';
    return strdup(buf);
}

/* Prompt until we get a valid choice. Returns -1 for quit, 0 for skip,
   or a 1-based index for a file choice. */
static int read_choice(FILE *in, FILE *out, int max)
{
    for (;;) {
        fprintf(out, "Keep which file? [1-%d, s=skip, q=quit]: ", max);
        fflush(out);
        char *line = read_line(in);
        if (!line)
            return -1;
        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0) {
            free(line);
            return -1;
        }
        if (strcmp(line, "s") == 0 || strcmp(line, "S") == 0) {
            free(line);
            return 0;
        }
        char *end;
        long n = strtol(line, &end, 10);
        int valid = (*end == '\0' && n >= 1 && n <= max);
        free(line);
        if (valid)
            return (int)n;
        fprintf(out, "Invalid input. Enter 1-%d, s, or q.\n", max);
    }
}

/* Prompt for directory choice in by-dir mode. Returns -1 for quit, 0 for skip,
   or 1/2 for directory choice. */
static int read_dir_choice(FILE *in, FILE *out)
{
    for (;;) {
        fflush(out);
        char *line = read_line(in);
        if (!line)
            return -1;
        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0) {
            free(line);
            return -1;
        }
        if (strcmp(line, "s") == 0 || strcmp(line, "S") == 0) {
            free(line);
            return 0;
        }
        char *end;
        long n = strtol(line, &end, 10);
        int valid = (*end == '\0' && (n == 1 || n == 2));
        free(line);
        if (valid)
            return (int)n;
        fprintf(out, "Invalid input. Enter 1, 2, s, or q.\n");
    }
}

/* Ask y/n and delete. Returns: 1 = deleted, 0 = kept, -1 = quit/error */
static int confirm_delete(FILE *in, FILE *out, const char *path)
{
    fprintf(out, "  Delete %s? [y/n]: ", path);
    fflush(out);
    char *line = read_line(in);
    if (!line)
        return -1;
    int yes = (strcmp(line, "y") == 0 || strcmp(line, "Y") == 0);
    free(line);
    if (yes) {
        if (unlink(path) != 0) {
            fprintf(out, "  Error deleting %s\n", path);
            return -1;
        }
        fprintf(out, "  Deleted %s\n", path);
        return 1;
    }
    fprintf(out, "  Kept %s\n", path);
    return 0;
}

int interactive_run(FILE *in, FILE *out,
                    const duplicate_result *result)
{
    if (result->groups.count == 0) {
        fprintf(out, "No duplicate files found.\n");
        return 0;
    }

    for (size_t i = 0; i < result->groups.count; i++) {
        duplicate_group *g = dynarray_get((dynarray *)&result->groups, i);
        int count = (int)g->paths.count;

        fprintf(out, "\nGroup %zu/%zu (SHA-256: %s, size: %lld bytes):\n",
                i + 1, result->groups.count,
                g->hash_hex, (long long)g->file_size);
        for (int j = 0; j < count; j++) {
            char **p = dynarray_get(&g->paths, (size_t)j);
            fprintf(out, "  [%d] %s\n", j + 1, *p);
        }

        int choice = read_choice(in, out, count);
        if (choice == -1)
            return 0;
        if (choice == 0)
            continue;

        /* Delete all except the chosen file */
        for (int j = 0; j < count; j++) {
            if (j + 1 == choice)
                continue;
            char **p = dynarray_get(&g->paths, (size_t)j);
            int rc = confirm_delete(in, out, *p);
            if (rc == -1)
                return 0;
        }
    }

    return 0;
}

/* Compute length of common directory prefix (up to last shared '/') */
static size_t common_prefix_len(const char *a, const char *b)
{
    size_t last_slash = 0;
    size_t idx = 0;
    while (a[idx] && b[idx] && a[idx] == b[idx]) {
        if (a[idx] == '/')
            last_slash = idx + 1;
        idx++;
    }
    return last_slash;
}

int interactive_run_by_dir(FILE *in, FILE *out,
                           const dir_group_result *result)
{
    if (result->groups.count == 0) {
        fprintf(out, "No duplicate files found.\n");
        return 0;
    }

    for (size_t i = 0; i < result->groups.count; i++) {
        dir_pair_group *grp = dynarray_get((dynarray *)&result->groups, i);

        size_t prefix = common_prefix_len(grp->dir_a, grp->dir_b);
        const char *rel_a = grp->dir_a + prefix;
        const char *rel_b = grp->dir_b + prefix;

        fprintf(out, "\nDirectory pair %zu/%zu: ", i + 1, result->groups.count);
        if (prefix > 0 && *rel_a && *rel_b)
            fprintf(out, "%s vs %s (under %.*s):\n",
                    rel_a, rel_b, (int)prefix, grp->dir_a);
        else
            fprintf(out, "%s vs %s:\n", grp->dir_a, grp->dir_b);

        for (size_t j = 0; j < grp->basenames.count; j++) {
            char **bn = dynarray_get(&grp->basenames, j);
            fprintf(out, "  %s\n", *bn);
        }

        const char *label_a = *rel_a ? rel_a : grp->dir_a;
        const char *label_b = *rel_b ? rel_b : grp->dir_b;
        fprintf(out, "Delete duplicates from which directory? [1=%s, 2=%s, s=skip, q=quit]: ",
                label_a, label_b);

        int choice = read_dir_choice(in, out);
        if (choice == -1)
            return 0;
        if (choice == 0)
            continue;

        const char *del_dir = (choice == 1) ? grp->dir_a : grp->dir_b;
        for (size_t j = 0; j < grp->basenames.count; j++) {
            char **bn = dynarray_get(&grp->basenames, j);
            /* Build full path: dir + basename */
            size_t dlen = strlen(del_dir);
            size_t blen = strlen(*bn);
            char *path = malloc(dlen + blen + 2);
            if (!path)
                return -1;
            memcpy(path, del_dir, dlen);
            if (dlen > 0 && del_dir[dlen - 1] != '/')
                path[dlen++] = '/';
            memcpy(path + dlen, *bn, blen + 1);

            int rc = confirm_delete(in, out, path);
            free(path);
            if (rc == -1)
                return 0;
        }
    }

    return 0;
}
