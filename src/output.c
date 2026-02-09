#include "dupfind/output.h"

#include <stdlib.h>
#include <string.h>

void output_print_text(FILE *fp, const duplicate_result *result)
{
    if (result->groups.count == 0) {
        fprintf(fp, "No duplicate files found.\n");
        return;
    }

    for (size_t i = 0; i < result->groups.count; i++) {
        duplicate_group *g = dynarray_get((dynarray *)&result->groups, i);
        fprintf(fp, "Group %zu (SHA-256: %s, size: %lld bytes):\n",
                i + 1, g->hash_hex, (long long)g->file_size);
        for (size_t j = 0; j < g->paths.count; j++) {
            char **p = dynarray_get(&g->paths, j);
            fprintf(fp, "  %s\n", *p);
        }
        if (i + 1 < result->groups.count)
            fprintf(fp, "\n");
    }
}

static void json_escape_string(FILE *fp, const char *s)
{
    fputc('"', fp);
    for (; *s; s++) {
        switch (*s) {
        case '"':  fputs("\\\"", fp); break;
        case '\\': fputs("\\\\", fp); break;
        case '\b': fputs("\\b", fp);  break;
        case '\f': fputs("\\f", fp);  break;
        case '\n': fputs("\\n", fp);  break;
        case '\r': fputs("\\r", fp);  break;
        case '\t': fputs("\\t", fp);  break;
        default:
            if ((unsigned char)*s < 0x20)
                fprintf(fp, "\\u%04x", (unsigned char)*s);
            else
                fputc(*s, fp);
            break;
        }
    }
    fputc('"', fp);
}

void output_print_json(FILE *fp, const duplicate_result *result)
{
    size_t total_files = 0;
    for (size_t i = 0; i < result->groups.count; i++) {
        duplicate_group *g = dynarray_get((dynarray *)&result->groups, i);
        total_files += g->paths.count;
    }

    fprintf(fp, "{\n");

    if (result->groups.count == 0) {
        fprintf(fp, "  \"duplicate_groups\": [],\n");
    } else {
        fprintf(fp, "  \"duplicate_groups\": [\n");
    }

    for (size_t i = 0; i < result->groups.count; i++) {
        duplicate_group *g = dynarray_get((dynarray *)&result->groups, i);
        fprintf(fp, "    {\n");
        fprintf(fp, "      \"hash\": \"%s\",\n", g->hash_hex);
        fprintf(fp, "      \"size\": %lld,\n", (long long)g->file_size);
        fprintf(fp, "      \"paths\": [\n");

        for (size_t j = 0; j < g->paths.count; j++) {
            char **p = dynarray_get(&g->paths, j);
            fprintf(fp, "        ");
            json_escape_string(fp, *p);
            if (j + 1 < g->paths.count)
                fputc(',', fp);
            fputc('\n', fp);
        }

        fprintf(fp, "      ]\n");
        fprintf(fp, "    }");
        if (i + 1 < result->groups.count)
            fputc(',', fp);
        fputc('\n', fp);
    }

    if (result->groups.count > 0)
        fprintf(fp, "  ],\n");
    fprintf(fp, "  \"total_groups\": %zu,\n", result->groups.count);
    fprintf(fp, "  \"total_duplicate_files\": %zu\n", total_files);
    fprintf(fp, "}\n");
}

/* Compute length of common directory prefix (up to last shared '/') */
static size_t common_prefix_len(const char *a, const char *b)
{
    size_t last_slash = 0;
    size_t i = 0;
    while (a[i] && b[i] && a[i] == b[i]) {
        if (a[i] == '/')
            last_slash = i + 1;
        i++;
    }
    return last_slash;
}

void output_print_text_by_dir(FILE *fp, const dir_group_result *result)
{
    if (result->groups.count == 0) {
        fprintf(fp, "No duplicate files found.\n");
        return;
    }

    for (size_t i = 0; i < result->groups.count; i++) {
        dir_pair_group *grp = dynarray_get((dynarray *)&result->groups, i);

        size_t prefix = common_prefix_len(grp->dir_a, grp->dir_b);
        const char *rel_a = grp->dir_a + prefix;
        const char *rel_b = grp->dir_b + prefix;

        if (prefix > 0 && *rel_a && *rel_b)
            fprintf(fp, "%s vs %s (under %.*s):\n",
                    rel_a, rel_b, (int)prefix, grp->dir_a);
        else
            fprintf(fp, "%s vs %s:\n", grp->dir_a, grp->dir_b);

        for (size_t j = 0; j < grp->basenames.count; j++) {
            char **bn = dynarray_get(&grp->basenames, j);
            fprintf(fp, "  %s\n", *bn);
        }

        if (i + 1 < result->groups.count)
            fprintf(fp, "\n");
    }
}

void output_print_json_by_dir(FILE *fp, const dir_group_result *result)
{
    size_t total_files = 0;
    for (size_t i = 0; i < result->groups.count; i++) {
        dir_pair_group *grp = dynarray_get((dynarray *)&result->groups, i);
        total_files += grp->basenames.count * 2;
    }

    fprintf(fp, "{\n");

    if (result->groups.count == 0) {
        fprintf(fp, "  \"directory_groups\": [],\n");
    } else {
        fprintf(fp, "  \"directory_groups\": [\n");
    }

    for (size_t i = 0; i < result->groups.count; i++) {
        dir_pair_group *grp = dynarray_get((dynarray *)&result->groups, i);
        fprintf(fp, "    {\n");
        fprintf(fp, "      \"directory_a\": ");
        json_escape_string(fp, grp->dir_a);
        fprintf(fp, ",\n");
        fprintf(fp, "      \"directory_b\": ");
        json_escape_string(fp, grp->dir_b);
        fprintf(fp, ",\n");
        fprintf(fp, "      \"files\": [\n");

        for (size_t j = 0; j < grp->basenames.count; j++) {
            char **bn = dynarray_get(&grp->basenames, j);
            fprintf(fp, "        ");
            json_escape_string(fp, *bn);
            if (j + 1 < grp->basenames.count)
                fputc(',', fp);
            fputc('\n', fp);
        }

        fprintf(fp, "      ]\n");
        fprintf(fp, "    }");
        if (i + 1 < result->groups.count)
            fputc(',', fp);
        fputc('\n', fp);
    }

    if (result->groups.count > 0)
        fprintf(fp, "  ],\n");
    fprintf(fp, "  \"total_groups\": %zu,\n", result->groups.count);
    fprintf(fp, "  \"total_duplicate_files\": %zu\n", total_files);
    fprintf(fp, "}\n");
}
