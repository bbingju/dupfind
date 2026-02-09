#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "dupfind/walker.h"

static char tmpdir_template[] = "/tmp/test_walker_XXXXXX";
static char tmpdir[256];

static int setup(void **state)
{
    (void)state;
    strcpy(tmpdir, tmpdir_template);
    assert_non_null(mkdtemp(tmpdir));
    return 0;
}

static void remove_recursive(const char *path)
{
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", path);
    system(cmd);
}

static int teardown(void **state)
{
    (void)state;
    remove_recursive(tmpdir);
    return 0;
}

static void create_file(const char *dir, const char *name, const char *content)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE *fp = fopen(path, "w");
    assert_non_null(fp);
    if (content)
        fputs(content, fp);
    fclose(fp);
}

static void create_dir(const char *parent, const char *name)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", parent, name);
    mkdir(path, 0755);
}

static void test_basic_collect(void **state)
{
    (void)state;
    create_file(tmpdir, "a.txt", "hello");
    create_file(tmpdir, "b.txt", "world");

    const char *paths[] = {tmpdir};
    dynarray entries;
    assert_int_equal(walker_collect_files(paths, 1, true, NULL, &entries), 0);
    assert_int_equal(entries.count, 2);

    walker_free_entries(&entries);
}

static void test_recursive(void **state)
{
    (void)state;
    create_file(tmpdir, "top.txt", "top");
    create_dir(tmpdir, "sub");
    char subdir[512];
    snprintf(subdir, sizeof(subdir), "%s/sub", tmpdir);
    create_file(subdir, "deep.txt", "deep");

    const char *paths[] = {tmpdir};
    dynarray entries;
    assert_int_equal(walker_collect_files(paths, 1, true, NULL, &entries), 0);
    assert_int_equal(entries.count, 2);

    walker_free_entries(&entries);
}

static void test_no_recursive(void **state)
{
    (void)state;
    create_file(tmpdir, "top.txt", "top");
    create_dir(tmpdir, "sub");
    char subdir[512];
    snprintf(subdir, sizeof(subdir), "%s/sub", tmpdir);
    create_file(subdir, "deep.txt", "deep");

    const char *paths[] = {tmpdir};
    dynarray entries;
    assert_int_equal(walker_collect_files(paths, 1, false, NULL, &entries), 0);
    assert_int_equal(entries.count, 1);

    file_entry *e = dynarray_get(&entries, 0);
    assert_non_null(strstr(e->path, "top.txt"));

    walker_free_entries(&entries);
}

static void test_empty_dir(void **state)
{
    (void)state;
    const char *paths[] = {tmpdir};
    dynarray entries;
    assert_int_equal(walker_collect_files(paths, 1, true, NULL, &entries), 0);
    assert_int_equal(entries.count, 0);

    walker_free_entries(&entries);
}

static void test_symlink_ignored(void **state)
{
    (void)state;
    create_file(tmpdir, "real.txt", "content");

    char link_path[512];
    snprintf(link_path, sizeof(link_path), "%s/link.txt", tmpdir);
    char target[512];
    snprintf(target, sizeof(target), "%s/real.txt", tmpdir);
    symlink(target, link_path);

    const char *paths[] = {tmpdir};
    dynarray entries;
    assert_int_equal(walker_collect_files(paths, 1, true, NULL, &entries), 0);
    assert_int_equal(entries.count, 1);

    file_entry *e = dynarray_get(&entries, 0);
    assert_non_null(strstr(e->path, "real.txt"));

    walker_free_entries(&entries);
}

static void test_file_size_recorded(void **state)
{
    (void)state;
    create_file(tmpdir, "sized.txt", "12345");

    const char *paths[] = {tmpdir};
    dynarray entries;
    assert_int_equal(walker_collect_files(paths, 1, true, NULL, &entries), 0);
    assert_int_equal(entries.count, 1);

    file_entry *e = dynarray_get(&entries, 0);
    assert_int_equal(e->size, 5);

    walker_free_entries(&entries);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test_setup_teardown(test_basic_collect, setup, teardown),
        cmocka_unit_test_setup_teardown(test_recursive, setup, teardown),
        cmocka_unit_test_setup_teardown(test_no_recursive, setup, teardown),
        cmocka_unit_test_setup_teardown(test_empty_dir, setup, teardown),
        cmocka_unit_test_setup_teardown(test_symlink_ignored, setup, teardown),
        cmocka_unit_test_setup_teardown(test_file_size_recorded, setup, teardown),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
