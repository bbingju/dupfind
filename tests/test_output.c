#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dupfind/output.h"

static duplicate_result make_empty_result(void)
{
    duplicate_result r;
    dynarray_init(&r.groups, sizeof(duplicate_group));
    return r;
}

static duplicate_result make_one_group(void)
{
    duplicate_result r;
    dynarray_init(&r.groups, sizeof(duplicate_group));

    duplicate_group g;
    strcpy(g.hash_hex, "abcd1234abcd1234abcd1234abcd1234abcd1234abcd1234abcd1234abcd1234");
    g.file_size = 1024;
    dynarray_init(&g.paths, sizeof(char *));

    char *p1 = strdup("/path/to/file1.txt");
    char *p2 = strdup("/path/to/file2.txt");
    dynarray_push(&g.paths, &p1);
    dynarray_push(&g.paths, &p2);

    dynarray_push(&r.groups, &g);
    return r;
}

static void free_result(duplicate_result *r)
{
    grouper_free_result(r);
}

static char *capture_output(void (*fn)(FILE *, const duplicate_result *),
                            const duplicate_result *result)
{
    char *buf = NULL;
    size_t len = 0;
    FILE *fp = open_memstream(&buf, &len);
    assert_non_null(fp);
    fn(fp, result);
    fclose(fp);
    return buf;
}

static void test_text_no_duplicates(void **state)
{
    (void)state;
    duplicate_result r = make_empty_result();
    char *out = capture_output(output_print_text, &r);
    assert_non_null(strstr(out, "No duplicate files found."));
    free(out);
    free_result(&r);
}

static void test_text_one_group(void **state)
{
    (void)state;
    duplicate_result r = make_one_group();
    char *out = capture_output(output_print_text, &r);
    assert_non_null(strstr(out, "Group 1"));
    assert_non_null(strstr(out, "SHA-256:"));
    assert_non_null(strstr(out, "1024 bytes"));
    assert_non_null(strstr(out, "/path/to/file1.txt"));
    assert_non_null(strstr(out, "/path/to/file2.txt"));
    free(out);
    free_result(&r);
}

static void test_json_no_duplicates(void **state)
{
    (void)state;
    duplicate_result r = make_empty_result();
    char *out = capture_output(output_print_json, &r);
    assert_non_null(strstr(out, "\"duplicate_groups\": []"));
    assert_non_null(strstr(out, "\"total_groups\": 0"));
    assert_non_null(strstr(out, "\"total_duplicate_files\": 0"));
    free(out);
    free_result(&r);
}

static void test_json_one_group(void **state)
{
    (void)state;
    duplicate_result r = make_one_group();
    char *out = capture_output(output_print_json, &r);
    assert_non_null(strstr(out, "\"hash\":"));
    assert_non_null(strstr(out, "\"size\": 1024"));
    assert_non_null(strstr(out, "\"/path/to/file1.txt\""));
    assert_non_null(strstr(out, "\"/path/to/file2.txt\""));
    assert_non_null(strstr(out, "\"total_groups\": 1"));
    assert_non_null(strstr(out, "\"total_duplicate_files\": 2"));
    free(out);
    free_result(&r);
}

static void test_json_special_chars(void **state)
{
    (void)state;
    duplicate_result r;
    dynarray_init(&r.groups, sizeof(duplicate_group));

    duplicate_group g;
    strcpy(g.hash_hex, "0000000000000000000000000000000000000000000000000000000000000000");
    g.file_size = 10;
    dynarray_init(&g.paths, sizeof(char *));

    char *p1 = strdup("/path/with \"quotes\"/file.txt");
    char *p2 = strdup("/path/with\\backslash/file.txt");
    dynarray_push(&g.paths, &p1);
    dynarray_push(&g.paths, &p2);
    dynarray_push(&r.groups, &g);

    char *out = capture_output(output_print_json, &r);
    assert_non_null(strstr(out, "\\\"quotes\\\""));
    assert_non_null(strstr(out, "\\\\backslash"));
    free(out);
    free_result(&r);
}

/* --- by-directory output tests --- */

static dir_group_result make_empty_dir_result(void)
{
    dir_group_result r;
    dynarray_init(&r.groups, sizeof(dir_pair_group));
    return r;
}

static dir_group_result make_one_dir_group(void)
{
    dir_group_result r;
    dynarray_init(&r.groups, sizeof(dir_pair_group));

    dir_pair_group grp;
    grp.dir_a = strdup("aaa/bbb/");
    grp.dir_b = strdup("aaa/bbb/1234/");
    dynarray_init(&grp.basenames, sizeof(char *));
    char *b1 = strdup("ccc.x");
    char *b2 = strdup("ddd.x");
    dynarray_push(&grp.basenames, &b1);
    dynarray_push(&grp.basenames, &b2);

    dynarray_push(&r.groups, &grp);
    return r;
}

static void free_dir_result(dir_group_result *r)
{
    dirgroup_free(r);
}

static char *capture_dir_output_text(const dir_group_result *result)
{
    char *buf = NULL;
    size_t len = 0;
    FILE *fp = open_memstream(&buf, &len);
    assert_non_null(fp);
    output_print_text_by_dir(fp, result);
    fclose(fp);
    return buf;
}

static char *capture_dir_output_json(const dir_group_result *result)
{
    char *buf = NULL;
    size_t len = 0;
    FILE *fp = open_memstream(&buf, &len);
    assert_non_null(fp);
    output_print_json_by_dir(fp, result);
    fclose(fp);
    return buf;
}

static void test_text_by_dir_empty(void **state)
{
    (void)state;
    dir_group_result r = make_empty_dir_result();
    char *out = capture_dir_output_text(&r);
    assert_non_null(strstr(out, "No duplicate files found."));
    free(out);
    free_dir_result(&r);
}

static void test_text_by_dir_one_group(void **state)
{
    (void)state;
    dir_group_result r = make_one_dir_group();
    char *out = capture_dir_output_text(&r);
    assert_non_null(strstr(out, "bbb/"));
    assert_non_null(strstr(out, "1234/"));
    assert_non_null(strstr(out, "ccc.x"));
    assert_non_null(strstr(out, "ddd.x"));
    free(out);
    free_dir_result(&r);
}

static void test_json_by_dir_empty(void **state)
{
    (void)state;
    dir_group_result r = make_empty_dir_result();
    char *out = capture_dir_output_json(&r);
    assert_non_null(strstr(out, "\"directory_groups\": []"));
    assert_non_null(strstr(out, "\"total_groups\": 0"));
    assert_non_null(strstr(out, "\"total_duplicate_files\": 0"));
    free(out);
    free_dir_result(&r);
}

static void test_json_by_dir_one_group(void **state)
{
    (void)state;
    dir_group_result r = make_one_dir_group();
    char *out = capture_dir_output_json(&r);
    assert_non_null(strstr(out, "\"directory_a\":"));
    assert_non_null(strstr(out, "\"directory_b\":"));
    assert_non_null(strstr(out, "\"ccc.x\""));
    assert_non_null(strstr(out, "\"ddd.x\""));
    assert_non_null(strstr(out, "\"total_groups\": 1"));
    assert_non_null(strstr(out, "\"total_duplicate_files\": 4"));
    free(out);
    free_dir_result(&r);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_text_no_duplicates),
        cmocka_unit_test(test_text_one_group),
        cmocka_unit_test(test_json_no_duplicates),
        cmocka_unit_test(test_json_one_group),
        cmocka_unit_test(test_json_special_chars),
        cmocka_unit_test(test_text_by_dir_empty),
        cmocka_unit_test(test_text_by_dir_one_group),
        cmocka_unit_test(test_json_by_dir_empty),
        cmocka_unit_test(test_json_by_dir_one_group),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
