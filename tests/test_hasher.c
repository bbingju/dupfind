#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "dupfind/hasher.h"

/* SHA-256("") = e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 */
static void test_buffer_empty(void **state)
{
    (void)state;
    unsigned char hash[32];
    assert_int_equal(hasher_buffer_sha256("", 0, hash), 0);

    char hex[65];
    hasher_to_hex(hash, 32, hex);
    assert_string_equal(hex,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

/* SHA-256("abc") = ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad */
static void test_buffer_abc(void **state)
{
    (void)state;
    unsigned char hash[32];
    assert_int_equal(hasher_buffer_sha256("abc", 3, hash), 0);

    char hex[65];
    hasher_to_hex(hash, 32, hex);
    assert_string_equal(hex,
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

static void test_to_hex(void **state)
{
    (void)state;
    unsigned char bytes[] = {0x00, 0xff, 0xab, 0x12};
    char hex[9];
    hasher_to_hex(bytes, 4, hex);
    assert_string_equal(hex, "00ffab12");
}

static void test_file_hash(void **state)
{
    (void)state;
    char tmpl[] = "/tmp/test_hasher_XXXXXX";
    int fd = mkstemp(tmpl);
    assert_true(fd >= 0);

    const char *content = "abc";
    write(fd, content, 3);
    close(fd);

    unsigned char hash[32];
    assert_int_equal(hasher_file_sha256(tmpl, hash), 0);

    char hex[65];
    hasher_to_hex(hash, 32, hex);
    assert_string_equal(hex,
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    unlink(tmpl);
}

static void test_file_nonexistent(void **state)
{
    (void)state;
    unsigned char hash[32];
    assert_int_equal(hasher_file_sha256("/nonexistent/path/file", hash), -1);
}

static void test_partial_hash_small_file(void **state)
{
    (void)state;
    /* File smaller than max_bytes: partial hash == full hash */
    char tmpl[] = "/tmp/test_hasher_partial_XXXXXX";
    int fd = mkstemp(tmpl);
    assert_true(fd >= 0);
    write(fd, "abc", 3);
    close(fd);

    unsigned char hash_full[32], hash_partial[32];
    assert_int_equal(hasher_file_sha256(tmpl, hash_full), 0);
    assert_int_equal(hasher_file_partial_sha256(tmpl, 4096, hash_partial), 0);
    assert_memory_equal(hash_full, hash_partial, 32);

    unlink(tmpl);
}

static void test_partial_hash_large_file(void **state)
{
    (void)state;
    /* File larger than max_bytes: partial hash != full hash */
    char tmpl[] = "/tmp/test_hasher_partial2_XXXXXX";
    int fd = mkstemp(tmpl);
    assert_true(fd >= 0);

    /* Write 8KiB of data */
    char buf[8192];
    memset(buf, 'A', sizeof(buf));
    buf[4096] = 'B'; /* differ at byte 4097 */
    write(fd, buf, sizeof(buf));
    close(fd);

    unsigned char hash_full[32], hash_partial[32];
    assert_int_equal(hasher_file_sha256(tmpl, hash_full), 0);
    assert_int_equal(hasher_file_partial_sha256(tmpl, 4096, hash_partial), 0);
    /* They should differ because partial only reads first 4KiB */
    assert_memory_not_equal(hash_full, hash_partial, 32);

    unlink(tmpl);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_buffer_empty),
        cmocka_unit_test(test_buffer_abc),
        cmocka_unit_test(test_to_hex),
        cmocka_unit_test(test_file_hash),
        cmocka_unit_test(test_file_nonexistent),
        cmocka_unit_test(test_partial_hash_small_file),
        cmocka_unit_test(test_partial_hash_large_file),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
