#include "dupfind/hasher.h"
#include "dupfind/errors.h"

#include <openssl/evp.h>
#include <stdio.h>
#include <string.h>

#define READ_BUF_SIZE (64 * 1024)

int hasher_file_sha256(const char *path, unsigned char hash_out[32])
{
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        dupfind_warn_errno("cannot open '%s'", path);
        return -1;
    }

    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) {
        fclose(fp);
        return -1;
    }

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1) {
        EVP_MD_CTX_free(ctx);
        fclose(fp);
        return -1;
    }

    unsigned char buf[READ_BUF_SIZE];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        if (EVP_DigestUpdate(ctx, buf, n) != 1) {
            EVP_MD_CTX_free(ctx);
            fclose(fp);
            return -1;
        }
    }

    if (ferror(fp)) {
        dupfind_warn_errno("read error on '%s'", path);
        EVP_MD_CTX_free(ctx);
        fclose(fp);
        return -1;
    }

    unsigned int md_len = 0;
    if (EVP_DigestFinal_ex(ctx, hash_out, &md_len) != 1) {
        EVP_MD_CTX_free(ctx);
        fclose(fp);
        return -1;
    }

    EVP_MD_CTX_free(ctx);
    fclose(fp);
    return 0;
}

int hasher_file_partial_sha256(const char *path, size_t max_bytes,
                               unsigned char hash_out[32])
{
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        dupfind_warn_errno("cannot open '%s'", path);
        return -1;
    }

    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) {
        fclose(fp);
        return -1;
    }

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1) {
        EVP_MD_CTX_free(ctx);
        fclose(fp);
        return -1;
    }

    unsigned char buf[READ_BUF_SIZE];
    size_t remaining = max_bytes;
    while (remaining > 0) {
        size_t to_read = remaining < sizeof(buf) ? remaining : sizeof(buf);
        size_t n = fread(buf, 1, to_read, fp);
        if (n == 0)
            break;
        if (EVP_DigestUpdate(ctx, buf, n) != 1) {
            EVP_MD_CTX_free(ctx);
            fclose(fp);
            return -1;
        }
        remaining -= n;
    }

    if (ferror(fp)) {
        dupfind_warn_errno("read error on '%s'", path);
        EVP_MD_CTX_free(ctx);
        fclose(fp);
        return -1;
    }

    unsigned int md_len = 0;
    if (EVP_DigestFinal_ex(ctx, hash_out, &md_len) != 1) {
        EVP_MD_CTX_free(ctx);
        fclose(fp);
        return -1;
    }

    EVP_MD_CTX_free(ctx);
    fclose(fp);
    return 0;
}

void hasher_to_hex(const unsigned char *hash, size_t len, char *hex_out)
{
    for (size_t i = 0; i < len; i++)
        sprintf(hex_out + i * 2, "%02x", hash[i]);
    hex_out[len * 2] = '\0';
}

int hasher_buffer_sha256(const void *data, size_t len,
                         unsigned char hash_out[32])
{
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx)
        return -1;

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1 ||
        EVP_DigestUpdate(ctx, data, len) != 1) {
        EVP_MD_CTX_free(ctx);
        return -1;
    }

    unsigned int md_len = 0;
    if (EVP_DigestFinal_ex(ctx, hash_out, &md_len) != 1) {
        EVP_MD_CTX_free(ctx);
        return -1;
    }

    EVP_MD_CTX_free(ctx);
    return 0;
}
