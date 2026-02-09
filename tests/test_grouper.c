#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "dupfind/grouper.h"
#include "dupfind/walker.h"

static char tmpdir[256];

static int setup(void **state)
{
    (void)state;
    char tmpl[] = "/tmp/test_grouper_XXXXXX";
    strcpy(tmpdir, tmpl);
    assert_non_null(mkdtemp(tmpdir));
    return 0;
}

static int teardown(void **state)
{
    (void)state;
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", tmpdir);
    system(cmd);
    return 0;
}

static char *create_file(const char *name, const char *content)
{
    char *path = malloc(512);
    snprintf(path, 512, "%s/%s", tmpdir, name);
    FILE *fp = fopen(path, "w");
    assert_non_null(fp);
    fputs(content, fp);
    fclose(fp);
    return path;
}

static void test_no_duplicates(void **state)
{
    (void)state;
    char *p1 = create_file("a.txt", "hello");
    char *p2 = create_file("b.txt", "world!");

    dynarray entries;
    dynarray_init(&entries, sizeof(file_entry));

    file_entry e1 = {.path = p1, .size = 5};
    file_entry e2 = {.path = p2, .size = 6};
    dynarray_push(&entries, &e1);
    dynarray_push(&entries, &e2);

    duplicate_result result;
    assert_int_equal(grouper_find_duplicates(&entries, NULL, &result), 0);
    assert_int_equal(result.groups.count, 0);

    grouper_free_result(&result);
    dynarray_free(&entries);
    free(p1);
    free(p2);
}

static void test_same_size_different_content(void **state)
{
    (void)state;
    char *p1 = create_file("a.txt", "hello");
    char *p2 = create_file("b.txt", "world");

    dynarray entries;
    dynarray_init(&entries, sizeof(file_entry));

    file_entry e1 = {.path = p1, .size = 5};
    file_entry e2 = {.path = p2, .size = 5};
    dynarray_push(&entries, &e1);
    dynarray_push(&entries, &e2);

    duplicate_result result;
    assert_int_equal(grouper_find_duplicates(&entries, NULL, &result), 0);
    assert_int_equal(result.groups.count, 0);

    grouper_free_result(&result);
    dynarray_free(&entries);
    free(p1);
    free(p2);
}

static void test_actual_duplicates(void **state)
{
    (void)state;
    char *p1 = create_file("a.txt", "duplicate content");
    char *p2 = create_file("b.txt", "duplicate content");

    dynarray entries;
    dynarray_init(&entries, sizeof(file_entry));

    file_entry e1 = {.path = p1, .size = 17};
    file_entry e2 = {.path = p2, .size = 17};
    dynarray_push(&entries, &e1);
    dynarray_push(&entries, &e2);

    duplicate_result result;
    assert_int_equal(grouper_find_duplicates(&entries, NULL, &result), 0);
    assert_int_equal(result.groups.count, 1);

    duplicate_group *g = dynarray_get(&result.groups, 0);
    assert_int_equal(g->paths.count, 2);
    assert_int_equal(g->file_size, 17);
    assert_true(strlen(g->hash_hex) == 64);

    grouper_free_result(&result);
    dynarray_free(&entries);
    free(p1);
    free(p2);
}

static void test_multiple_groups(void **state)
{
    (void)state;
    char *p1 = create_file("a1.txt", "aaa");
    char *p2 = create_file("a2.txt", "aaa");
    char *p3 = create_file("b1.txt", "bbbb");
    char *p4 = create_file("b2.txt", "bbbb");
    char *p5 = create_file("c.txt", "unique!");

    dynarray entries;
    dynarray_init(&entries, sizeof(file_entry));

    file_entry e1 = {.path = p1, .size = 3};
    file_entry e2 = {.path = p2, .size = 3};
    file_entry e3 = {.path = p3, .size = 4};
    file_entry e4 = {.path = p4, .size = 4};
    file_entry e5 = {.path = p5, .size = 7};
    dynarray_push(&entries, &e1);
    dynarray_push(&entries, &e2);
    dynarray_push(&entries, &e3);
    dynarray_push(&entries, &e4);
    dynarray_push(&entries, &e5);

    duplicate_result result;
    assert_int_equal(grouper_find_duplicates(&entries, NULL, &result), 0);
    assert_int_equal(result.groups.count, 2);

    grouper_free_result(&result);
    dynarray_free(&entries);
    free(p1);
    free(p2);
    free(p3);
    free(p4);
    free(p5);
}

static void test_single_file(void **state)
{
    (void)state;
    char *p1 = create_file("only.txt", "solo");

    dynarray entries;
    dynarray_init(&entries, sizeof(file_entry));

    file_entry e1 = {.path = p1, .size = 4};
    dynarray_push(&entries, &e1);

    duplicate_result result;
    assert_int_equal(grouper_find_duplicates(&entries, NULL, &result), 0);
    assert_int_equal(result.groups.count, 0);

    grouper_free_result(&result);
    dynarray_free(&entries);
    free(p1);
}

static void test_empty_entries(void **state)
{
    (void)state;
    dynarray entries;
    dynarray_init(&entries, sizeof(file_entry));

    duplicate_result result;
    assert_int_equal(grouper_find_duplicates(&entries, NULL, &result), 0);
    assert_int_equal(result.groups.count, 0);

    grouper_free_result(&result);
    dynarray_free(&entries);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test_setup_teardown(test_no_duplicates, setup, teardown),
        cmocka_unit_test_setup_teardown(test_same_size_different_content, setup, teardown),
        cmocka_unit_test_setup_teardown(test_actual_duplicates, setup, teardown),
        cmocka_unit_test_setup_teardown(test_multiple_groups, setup, teardown),
        cmocka_unit_test_setup_teardown(test_single_file, setup, teardown),
        cmocka_unit_test_setup_teardown(test_empty_entries, setup, teardown),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
