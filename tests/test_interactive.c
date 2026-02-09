#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "dupfind/interactive.h"

/* ---- helpers ---- */

static FILE *make_input(const char *text)
{
    return fmemopen((void *)text, strlen(text), "r");
}

/* Build a duplicate_result with one group containing the given paths */
static void build_result(duplicate_result *r, char **paths, size_t count)
{
    dynarray_init(&r->groups, sizeof(duplicate_group));
    duplicate_group g;
    memset(&g, 0, sizeof(g));
    strcpy(g.hash_hex, "abcd1234");
    g.file_size = 100;
    dynarray_init(&g.paths, sizeof(char *));
    for (size_t i = 0; i < count; i++) {
        char *p = strdup(paths[i]);
        dynarray_push(&g.paths, &p);
    }
    dynarray_push(&r->groups, &g);
}

static void free_result(duplicate_result *r)
{
    for (size_t i = 0; i < r->groups.count; i++) {
        duplicate_group *g = dynarray_get(&r->groups, i);
        for (size_t j = 0; j < g->paths.count; j++) {
            char **p = dynarray_get(&g->paths, j);
            free(*p);
        }
        dynarray_free(&g->paths);
    }
    dynarray_free(&r->groups);
}

static void build_dir_result(dir_group_result *r, const char *dir_a,
                              const char *dir_b, char **basenames, size_t count)
{
    dynarray_init(&r->groups, sizeof(dir_pair_group));
    dir_pair_group grp;
    memset(&grp, 0, sizeof(grp));
    grp.dir_a = strdup(dir_a);
    grp.dir_b = strdup(dir_b);
    dynarray_init(&grp.basenames, sizeof(char *));
    for (size_t i = 0; i < count; i++) {
        char *b = strdup(basenames[i]);
        dynarray_push(&grp.basenames, &b);
    }
    dynarray_push(&r->groups, &grp);
}

static void free_dir_result(dir_group_result *r)
{
    for (size_t i = 0; i < r->groups.count; i++) {
        dir_pair_group *grp = dynarray_get(&r->groups, i);
        free(grp->dir_a);
        free(grp->dir_b);
        for (size_t j = 0; j < grp->basenames.count; j++) {
            char **b = dynarray_get(&grp->basenames, j);
            free(*b);
        }
        dynarray_free(&grp->basenames);
    }
    dynarray_free(&r->groups);
}

/* ---- tests ---- */

static void test_empty_result(void **state)
{
    (void)state;
    duplicate_result r;
    dynarray_init(&r.groups, sizeof(duplicate_group));

    FILE *in = make_input("");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run(in, out, &r), 0);
    fclose(out);
    fclose(in);
    assert_string_equal(outbuf, "No duplicate files found.\n");
    free(outbuf);
    dynarray_free(&r.groups);
}

static void test_skip(void **state)
{
    (void)state;
    /* Create temp files so the paths exist (though skip won't delete them) */
    char tmpdir[] = "/tmp/dupfind_test_XXXXXX";
    assert_non_null(mkdtemp(tmpdir));

    char path1[256], path2[256];
    snprintf(path1, sizeof(path1), "%s/file1", tmpdir);
    snprintf(path2, sizeof(path2), "%s/file2", tmpdir);
    FILE *f1 = fopen(path1, "w"); fclose(f1);
    FILE *f2 = fopen(path2, "w"); fclose(f2);

    duplicate_result r;
    char *paths[] = {path1, path2};
    build_result(&r, paths, 2);

    FILE *in = make_input("s\n");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run(in, out, &r), 0);
    fclose(out);
    fclose(in);

    /* Both files should still exist */
    assert_int_equal(access(path1, F_OK), 0);
    assert_int_equal(access(path2, F_OK), 0);

    free(outbuf);
    free_result(&r);
    unlink(path1);
    unlink(path2);
    rmdir(tmpdir);
}

static void test_quit(void **state)
{
    (void)state;
    char tmpdir[] = "/tmp/dupfind_test_XXXXXX";
    assert_non_null(mkdtemp(tmpdir));

    char path1[256], path2[256];
    snprintf(path1, sizeof(path1), "%s/file1", tmpdir);
    snprintf(path2, sizeof(path2), "%s/file2", tmpdir);
    FILE *f1 = fopen(path1, "w"); fclose(f1);
    FILE *f2 = fopen(path2, "w"); fclose(f2);

    duplicate_result r;
    char *paths[] = {path1, path2};
    build_result(&r, paths, 2);

    FILE *in = make_input("q\n");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run(in, out, &r), 0);
    fclose(out);
    fclose(in);

    /* Both files should still exist */
    assert_int_equal(access(path1, F_OK), 0);
    assert_int_equal(access(path2, F_OK), 0);

    free(outbuf);
    free_result(&r);
    unlink(path1);
    unlink(path2);
    rmdir(tmpdir);
}

static void test_delete_file(void **state)
{
    (void)state;
    char tmpdir[] = "/tmp/dupfind_test_XXXXXX";
    assert_non_null(mkdtemp(tmpdir));

    char path1[256], path2[256];
    snprintf(path1, sizeof(path1), "%s/file1", tmpdir);
    snprintf(path2, sizeof(path2), "%s/file2", tmpdir);
    FILE *f1 = fopen(path1, "w"); fprintf(f1, "data"); fclose(f1);
    FILE *f2 = fopen(path2, "w"); fprintf(f2, "data"); fclose(f2);

    duplicate_result r;
    char *paths[] = {path1, path2};
    build_result(&r, paths, 2);

    /* Keep file 1, delete file 2 with "y" */
    FILE *in = make_input("1\ny\n");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run(in, out, &r), 0);
    fclose(out);
    fclose(in);

    /* file1 should exist, file2 should be gone */
    assert_int_equal(access(path1, F_OK), 0);
    assert_int_not_equal(access(path2, F_OK), 0);

    free(outbuf);
    free_result(&r);
    unlink(path1);
    rmdir(tmpdir);
}

static void test_keep_both(void **state)
{
    (void)state;
    char tmpdir[] = "/tmp/dupfind_test_XXXXXX";
    assert_non_null(mkdtemp(tmpdir));

    char path1[256], path2[256];
    snprintf(path1, sizeof(path1), "%s/file1", tmpdir);
    snprintf(path2, sizeof(path2), "%s/file2", tmpdir);
    FILE *f1 = fopen(path1, "w"); fclose(f1);
    FILE *f2 = fopen(path2, "w"); fclose(f2);

    duplicate_result r;
    char *paths[] = {path1, path2};
    build_result(&r, paths, 2);

    /* Keep file 1, say "n" to deleting file 2 */
    FILE *in = make_input("1\nn\n");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run(in, out, &r), 0);
    fclose(out);
    fclose(in);

    /* Both should still exist */
    assert_int_equal(access(path1, F_OK), 0);
    assert_int_equal(access(path2, F_OK), 0);

    free(outbuf);
    free_result(&r);
    unlink(path1);
    unlink(path2);
    rmdir(tmpdir);
}

static void test_empty_dir_result(void **state)
{
    (void)state;
    dir_group_result r;
    dynarray_init(&r.groups, sizeof(dir_pair_group));

    FILE *in = make_input("");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run_by_dir(in, out, &r), 0);
    fclose(out);
    fclose(in);
    assert_string_equal(outbuf, "No duplicate files found.\n");
    free(outbuf);
    dynarray_free(&r.groups);
}

static void test_dir_skip(void **state)
{
    (void)state;
    char tmpdir[] = "/tmp/dupfind_test_XXXXXX";
    assert_non_null(mkdtemp(tmpdir));

    char dir_a[256], dir_b[256];
    snprintf(dir_a, sizeof(dir_a), "%s/a", tmpdir);
    snprintf(dir_b, sizeof(dir_b), "%s/b", tmpdir);
    mkdir(dir_a, 0755);
    mkdir(dir_b, 0755);

    char fa[256], fb[256];
    snprintf(fa, sizeof(fa), "%s/a/test.txt", tmpdir);
    snprintf(fb, sizeof(fb), "%s/b/test.txt", tmpdir);
    FILE *f1 = fopen(fa, "w"); fclose(f1);
    FILE *f2 = fopen(fb, "w"); fclose(f2);

    dir_group_result r;
    char *basenames[] = {"test.txt"};
    build_dir_result(&r, dir_a, dir_b, basenames, 1);

    FILE *in = make_input("s\n");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run_by_dir(in, out, &r), 0);
    fclose(out);
    fclose(in);

    /* Both files should still exist */
    assert_int_equal(access(fa, F_OK), 0);
    assert_int_equal(access(fb, F_OK), 0);

    free(outbuf);
    free_dir_result(&r);
    unlink(fa);
    unlink(fb);
    rmdir(dir_a);
    rmdir(dir_b);
    rmdir(tmpdir);
}

static void test_dir_delete(void **state)
{
    (void)state;
    char tmpdir[] = "/tmp/dupfind_test_XXXXXX";
    assert_non_null(mkdtemp(tmpdir));

    char dir_a[256], dir_b[256];
    snprintf(dir_a, sizeof(dir_a), "%s/a", tmpdir);
    snprintf(dir_b, sizeof(dir_b), "%s/b", tmpdir);
    mkdir(dir_a, 0755);
    mkdir(dir_b, 0755);

    char fa[256], fb[256];
    snprintf(fa, sizeof(fa), "%s/a/test.txt", tmpdir);
    snprintf(fb, sizeof(fb), "%s/b/test.txt", tmpdir);
    FILE *f1 = fopen(fa, "w"); fprintf(f1, "data"); fclose(f1);
    FILE *f2 = fopen(fb, "w"); fprintf(f2, "data"); fclose(f2);

    dir_group_result r;
    char *basenames[] = {"test.txt"};
    build_dir_result(&r, dir_a, dir_b, basenames, 1);

    /* Choose directory 2 (dir_b), confirm delete with "y" */
    FILE *in = make_input("2\ny\n");
    char *outbuf = NULL;
    size_t outlen = 0;
    FILE *out = open_memstream(&outbuf, &outlen);

    assert_int_equal(interactive_run_by_dir(in, out, &r), 0);
    fclose(out);
    fclose(in);

    /* dir_a file should exist, dir_b file should be gone */
    assert_int_equal(access(fa, F_OK), 0);
    assert_int_not_equal(access(fb, F_OK), 0);

    free(outbuf);
    free_dir_result(&r);
    unlink(fa);
    rmdir(dir_a);
    rmdir(dir_b);
    rmdir(tmpdir);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_empty_result),
        cmocka_unit_test(test_skip),
        cmocka_unit_test(test_quit),
        cmocka_unit_test(test_delete_file),
        cmocka_unit_test(test_keep_both),
        cmocka_unit_test(test_empty_dir_result),
        cmocka_unit_test(test_dir_skip),
        cmocka_unit_test(test_dir_delete),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
