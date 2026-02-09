#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <string.h>

#include "dupfind/args.h"

static void test_defaults(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(1, argv, &opts), 0);
    assert_false(opts.json_output);
    assert_false(opts.by_directory);
    assert_false(opts.interactive);
    assert_true(opts.recursive);
    assert_false(opts.show_help);
    assert_false(opts.show_version);
    assert_int_equal(opts.path_count, 1);
    assert_string_equal(opts.paths[0], ".");
}

static void test_json_flag(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "--json", "/tmp", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(3, argv, &opts), 0);
    assert_true(opts.json_output);
    assert_int_equal(opts.path_count, 1);
    assert_string_equal(opts.paths[0], "/tmp");
}

static void test_json_short(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "-j", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(2, argv, &opts), 0);
    assert_true(opts.json_output);
}

static void test_no_recursive(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "--no-recursive", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(2, argv, &opts), 0);
    assert_false(opts.recursive);
}

static void test_no_recursive_short(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "-n", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(2, argv, &opts), 0);
    assert_false(opts.recursive);
}

static void test_multiple_paths(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "/a", "/b", "/c", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(4, argv, &opts), 0);
    assert_int_equal(opts.path_count, 3);
    assert_string_equal(opts.paths[0], "/a");
    assert_string_equal(opts.paths[1], "/b");
    assert_string_equal(opts.paths[2], "/c");
}

static void test_help(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "--help", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(2, argv, &opts), 0);
    assert_true(opts.show_help);
}

static void test_version(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "--version", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(2, argv, &opts), 0);
    assert_true(opts.show_version);
}

static void test_by_directory_long(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "--by-directory", "/tmp", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(3, argv, &opts), 0);
    assert_true(opts.by_directory);
    assert_int_equal(opts.path_count, 1);
    assert_string_equal(opts.paths[0], "/tmp");
}

static void test_by_directory_short(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "-d", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(2, argv, &opts), 0);
    assert_true(opts.by_directory);
}

static void test_combined_options(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "-j", "-n", "/tmp", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(4, argv, &opts), 0);
    assert_true(opts.json_output);
    assert_false(opts.recursive);
    assert_int_equal(opts.path_count, 1);
    assert_string_equal(opts.paths[0], "/tmp");
}

static void test_interactive_long(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "--interactive", "/tmp", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(3, argv, &opts), 0);
    assert_true(opts.interactive);
    assert_int_equal(opts.path_count, 1);
    assert_string_equal(opts.paths[0], "/tmp");
}

static void test_interactive_short(void **state)
{
    (void)state;
    char *argv[] = {"dupfind", "-i", NULL};
    dupfind_options opts;
    assert_int_equal(dupfind_parse_args(2, argv, &opts), 0);
    assert_true(opts.interactive);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_defaults),
        cmocka_unit_test(test_json_flag),
        cmocka_unit_test(test_json_short),
        cmocka_unit_test(test_no_recursive),
        cmocka_unit_test(test_no_recursive_short),
        cmocka_unit_test(test_multiple_paths),
        cmocka_unit_test(test_help),
        cmocka_unit_test(test_version),
        cmocka_unit_test(test_by_directory_long),
        cmocka_unit_test(test_by_directory_short),
        cmocka_unit_test(test_combined_options),
        cmocka_unit_test(test_interactive_long),
        cmocka_unit_test(test_interactive_short),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
