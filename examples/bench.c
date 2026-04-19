#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aes_lib.h"

#define BENCH_SIZE (32u)
#define BENCH_ITERS (1000000u) // 增加迭代次数以保证有可测量的耗时

static void FillPattern(uint8_t *buf, size_t len)
{
    for (size_t i = 0; i < len; i++)
    {
        buf[i] = (uint8_t)(i * 131u + 17u);
    }
}

static double Seconds(clock_t start, clock_t end)
{
    return (double)(end - start) / (double)CLOCKS_PER_SEC;
}

int main(void)
{
    const uint8_t key[16] = {
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c};

    aes_context_t *ctx = NULL;
    if (aes_init(&ctx, key) != AES_SUCCESS)
    {
        fprintf(stderr, "aes_init failed\n");
        return 1;
    }

    size_t out_cap = aes_get_padded_len(BENCH_SIZE);
    uint8_t *plain = (uint8_t *)malloc(BENCH_SIZE);
    uint8_t *cipher = (uint8_t *)malloc(out_cap);
    uint8_t *recovered = (uint8_t *)malloc(out_cap);
    if (!plain || !cipher || !recovered)
    {
        fprintf(stderr, "malloc failed\n");
        aes_free(ctx);
        free(plain);
        free(cipher);
        free(recovered);
        return 1;
    }

    FillPattern(plain, BENCH_SIZE);

    clock_t enc_start = clock();
    for (size_t i = 0; i < BENCH_ITERS; i++)
    {
        size_t enc_len = out_cap;
        if (aes_encrypt(ctx, AES_MODE_ECB, NULL, plain, BENCH_SIZE, cipher, &enc_len) != AES_SUCCESS)
        {
            fprintf(stderr, "encrypt failed\n");
            aes_free(ctx);
            free(plain);
            free(cipher);
            free(recovered);
            return 1;
        }
    }
    clock_t enc_end = clock();

    size_t cipher_len = out_cap;
    if (aes_encrypt(ctx, AES_MODE_ECB, NULL, plain, BENCH_SIZE, cipher, &cipher_len) != AES_SUCCESS)
    {
        fprintf(stderr, "priming encrypt failed\n");
        aes_free(ctx);
        free(plain);
        free(cipher);
        free(recovered);
        return 1;
    }

    clock_t dec_start = clock();
    for (size_t i = 0; i < BENCH_ITERS; i++)
    {
        size_t dec_len = out_cap;
        if (aes_decrypt(ctx, AES_MODE_ECB, NULL, cipher, cipher_len, recovered, &dec_len) != AES_SUCCESS)
        {
            fprintf(stderr, "decrypt failed\n");
            aes_free(ctx);
            free(plain);
            free(cipher);
            free(recovered);
            return 1;
        }
    }
    clock_t dec_end = clock();

    size_t verify_len = out_cap;
    if (aes_decrypt(ctx, AES_MODE_ECB, NULL, cipher, cipher_len, recovered, &verify_len) != AES_SUCCESS ||
        verify_len != BENCH_SIZE || memcmp(plain, recovered, BENCH_SIZE) != 0)
    {
        fprintf(stderr, "roundtrip verify failed\n");
        aes_free(ctx);
        free(plain);
        free(cipher);
        free(recovered);
        return 1;
    }

    double total_mib = (double)BENCH_SIZE * (double)BENCH_ITERS / (1024.0 * 1024.0);
    double enc_sec = Seconds(enc_start, enc_end);
    double dec_sec = Seconds(dec_start, dec_end);

    printf("ECB encrypt: %.2f MiB/s\n", total_mib / enc_sec);
    printf("ECB decrypt: %.2f MiB/s\n", total_mib / dec_sec);

    printf("Single ECB encrypt (32 bytes): %.2f ns\n", (enc_sec * 1e9) / BENCH_ITERS);
    printf("Single ECB decrypt (32 bytes): %.2f ns\n", (dec_sec * 1e9) / BENCH_ITERS);

    aes_free(ctx);
    free(plain);
    free(cipher);
    free(recovered);
    return 0;
}
