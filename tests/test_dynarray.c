#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <string.h>

#include "dupfind/dynarray.h"

static void test_init(void **state)
{
    (void)state;
    dynarray da;
    dynarray_init(&da, sizeof(int));
    assert_null(da.data);
    assert_int_equal(da.count, 0);
    assert_int_equal(da.capacity, 0);
    assert_int_equal(da.elem_size, sizeof(int));
    dynarray_free(&da);
}

static void test_push_and_get(void **state)
{
    (void)state;
    dynarray da;
    dynarray_init(&da, sizeof(int));

    int val = 42;
    assert_int_equal(dynarray_push(&da, &val), 0);
    assert_int_equal(da.count, 1);
    assert_int_equal(da.capacity, 16);

    int *out = dynarray_get(&da, 0);
    assert_non_null(out);
    assert_int_equal(*out, 42);

    assert_null(dynarray_get(&da, 1));

    dynarray_free(&da);
}

static void test_growth(void **state)
{
    (void)state;
    dynarray da;
    dynarray_init(&da, sizeof(int));

    for (int i = 0; i < 100; i++) {
        assert_int_equal(dynarray_push(&da, &i), 0);
    }
    assert_int_equal(da.count, 100);
    assert_true(da.capacity >= 100);

    for (int i = 0; i < 100; i++) {
        int *v = dynarray_get(&da, (size_t)i);
        assert_non_null(v);
        assert_int_equal(*v, i);
    }

    dynarray_free(&da);
}

static int int_cmp(const void *a, const void *b)
{
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

static void test_sort(void **state)
{
    (void)state;
    dynarray da;
    dynarray_init(&da, sizeof(int));

    int vals[] = {5, 3, 1, 4, 2};
    for (int i = 0; i < 5; i++)
        dynarray_push(&da, &vals[i]);

    dynarray_sort(&da, int_cmp);

    for (int i = 0; i < 5; i++) {
        int *v = dynarray_get(&da, (size_t)i);
        assert_int_equal(*v, i + 1);
    }

    dynarray_free(&da);
}

static void test_clear(void **state)
{
    (void)state;
    dynarray da;
    dynarray_init(&da, sizeof(int));

    int val = 1;
    dynarray_push(&da, &val);
    dynarray_push(&da, &val);
    assert_int_equal(da.count, 2);

    dynarray_clear(&da);
    assert_int_equal(da.count, 0);
    assert_true(da.capacity > 0);

    dynarray_free(&da);
}

static void test_empty_operations(void **state)
{
    (void)state;
    dynarray da;
    dynarray_init(&da, sizeof(int));

    assert_null(dynarray_get(&da, 0));
    dynarray_sort(&da, int_cmp);
    dynarray_clear(&da);
    dynarray_free(&da);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_init),
        cmocka_unit_test(test_push_and_get),
        cmocka_unit_test(test_growth),
        cmocka_unit_test(test_sort),
        cmocka_unit_test(test_clear),
        cmocka_unit_test(test_empty_operations),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
