#ifndef DUPFIND_HASHER_H
#define DUPFIND_HASHER_H

#include <stddef.h>

#define DUPFIND_HASH_LEN      32
#define DUPFIND_HASH_HEX_LEN  65

int  hasher_file_sha256(const char *path, unsigned char hash_out[32]);
int  hasher_file_partial_sha256(const char *path, size_t max_bytes,
                                unsigned char hash_out[32]);
void hasher_to_hex(const unsigned char *hash, size_t len, char *hex_out);
int  hasher_buffer_sha256(const void *data, size_t len,
                          unsigned char hash_out[32]);

#endif
