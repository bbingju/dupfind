#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <string.h>

#include "dupfind/dirgroup.h"

static duplicate_result make_empty_result(void)
{
    duplicate_result r;
    dynarray_init(&r.groups, sizeof(duplicate_group));
    return r;
}

/* Helper: create a duplicate group with given hash, size, and paths */
static duplicate_group make_group(const char *hash, off_t size,
                                  const char **paths, size_t n)
{
    duplicate_group g;
    memset(g.hash_hex, '0', sizeof(g.hash_hex) - 1);
    g.hash_hex[sizeof(g.hash_hex) - 1] = '\0';
    if (hash) {
        size_t len = strlen(hash);
        if (len >= sizeof(g.hash_hex))
            len = sizeof(g.hash_hex) - 1;
        memcpy(g.hash_hex, hash, len);
    }
    g.file_size = size;
    dynarray_init(&g.paths, sizeof(char *));
    for (size_t i = 0; i < n; i++) {
        char *p = strdup(paths[i]);
        dynarray_push(&g.paths, &p);
    }
    return g;
}

static void test_empty_result(void **state)
{
    (void)state;
    duplicate_result dupes = make_empty_result();
    dir_group_result out;
    assert_int_equal(dirgroup_build(&dupes, &out), 0);
    assert_int_equal(out.groups.count, 0);
    dirgroup_free(&out);
    grouper_free_result(&dupes);
}

/* Two files with same basename in different dirs → one dir_pair_group */
static void test_same_basename_pair(void **state)
{
    (void)state;
    duplicate_result dupes;
    dynarray_init(&dupes.groups, sizeof(duplicate_group));

    const char *paths[] = {"aaa/bbb/ccc.x", "aaa/bbb/1234/ccc.x"};
    duplicate_group g = make_group("ab", 100, paths, 2);
    dynarray_push(&dupes.groups, &g);

    dir_group_result out;
    assert_int_equal(dirgroup_build(&dupes, &out), 0);
    assert_int_equal(out.groups.count, 1);

    dir_pair_group *grp = dynarray_get(&out.groups, 0);
    assert_string_equal(grp->dir_a, "aaa/bbb/");
    assert_string_equal(grp->dir_b, "aaa/bbb/1234/");
    assert_int_equal(grp->basenames.count, 1);
    char **bn = dynarray_get(&grp->basenames, 0);
    assert_string_equal(*bn, "ccc.x");

    dirgroup_free(&out);
    grouper_free_result(&dupes);
}

/* Two duplicate groups with same dir pair → merged into one dir_pair_group */
static void test_two_groups_same_dir_pair(void **state)
{
    (void)state;
    duplicate_result dupes;
    dynarray_init(&dupes.groups, sizeof(duplicate_group));

    const char *paths1[] = {"aaa/bbb/ccc.x", "aaa/bbb/1234/ccc.x"};
    duplicate_group g1 = make_group("ab", 100, paths1, 2);
    dynarray_push(&dupes.groups, &g1);

    const char *paths2[] = {"aaa/bbb/ddd.x", "aaa/bbb/1234/ddd.x"};
    duplicate_group g2 = make_group("cd", 200, paths2, 2);
    dynarray_push(&dupes.groups, &g2);

    dir_group_result out;
    assert_int_equal(dirgroup_build(&dupes, &out), 0);
    assert_int_equal(out.groups.count, 1);

    dir_pair_group *grp = dynarray_get(&out.groups, 0);
    assert_string_equal(grp->dir_a, "aaa/bbb/");
    assert_string_equal(grp->dir_b, "aaa/bbb/1234/");
    assert_int_equal(grp->basenames.count, 2);

    /* basenames should be sorted */
    char **bn0 = dynarray_get(&grp->basenames, 0);
    char **bn1 = dynarray_get(&grp->basenames, 1);
    assert_string_equal(*bn0, "ccc.x");
    assert_string_equal(*bn1, "ddd.x");

    dirgroup_free(&out);
    grouper_free_result(&dupes);
}

/* Different basenames in same group → not paired */
static void test_different_basenames_no_pair(void **state)
{
    (void)state;
    duplicate_result dupes;
    dynarray_init(&dupes.groups, sizeof(duplicate_group));

    const char *paths[] = {"dir1/aaa.txt", "dir2/bbb.txt"};
    duplicate_group g = make_group("ef", 50, paths, 2);
    dynarray_push(&dupes.groups, &g);

    dir_group_result out;
    assert_int_equal(dirgroup_build(&dupes, &out), 0);
    assert_int_equal(out.groups.count, 0);

    dirgroup_free(&out);
    grouper_free_result(&dupes);
}

/* Three directories: pairs generated for each combination */
static void test_three_directories(void **state)
{
    (void)state;
    duplicate_result dupes;
    dynarray_init(&dupes.groups, sizeof(duplicate_group));

    const char *paths[] = {"dir1/f.txt", "dir2/f.txt", "dir3/f.txt"};
    duplicate_group g = make_group("gh", 30, paths, 3);
    dynarray_push(&dupes.groups, &g);

    dir_group_result out;
    assert_int_equal(dirgroup_build(&dupes, &out), 0);
    /* 3 dirs → 3 pairs: (dir1, dir2), (dir1, dir3), (dir2, dir3) */
    assert_int_equal(out.groups.count, 3);

    for (size_t i = 0; i < out.groups.count; i++) {
        dir_pair_group *grp = dynarray_get(&out.groups, i);
        assert_int_equal(grp->basenames.count, 1);
        char **bn = dynarray_get(&grp->basenames, 0);
        assert_string_equal(*bn, "f.txt");
    }

    dirgroup_free(&out);
    grouper_free_result(&dupes);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_empty_result),
        cmocka_unit_test(test_same_basename_pair),
        cmocka_unit_test(test_two_groups_same_dir_pair),
        cmocka_unit_test(test_different_basenames_no_pair),
        cmocka_unit_test(test_three_directories),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
