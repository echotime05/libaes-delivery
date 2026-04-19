#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aes.h"

#define BENCH_SIZE (32u)
#define BENCH_ITERS (1000000u)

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

static void EncryptBlocksSoft(const uint8_t *in, uint8_t *out, size_t len, const AES_Block_t *keys)
{
    for (size_t offset = 0; offset < len; offset += 16)
    {
        AES_Block_t block;
        memcpy(block, in + offset, 16);
        AES_EncryptBlock(block, keys);
        memcpy(out + offset, block, 16);
    }
}

static void DecryptBlocksSoft(const uint8_t *in, uint8_t *out, size_t len, const AES_Block_t *keys)
{
    for (size_t offset = 0; offset < len; offset += 16)
    {
        AES_Block_t block;
        memcpy(block, in + offset, 16);
        AES_DecryptBlock(block, keys);
        memcpy(out + offset, block, 16);
    }
}

int main(void)
{
    const uint8_t key[16] = {
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c};

    size_t len = BENCH_SIZE;
    uint8_t *plain = (uint8_t *)malloc(len);
    uint8_t *cipher = (uint8_t *)malloc(len);
    uint8_t *recovered = (uint8_t *)malloc(len);
    if (!plain || !cipher || !recovered)
    {
        fprintf(stderr, "malloc failed\n");
        free(plain);
        free(cipher);
        free(recovered);
        return 1;
    }

    FillPattern(plain, len);

    AES_Block_t encKeys[NUM_ROUND_KEYS_128];
    AES_Block_t decKeys[NUM_ROUND_KEYS_128];
    AES_KeySchedule128(key, encKeys);
    AES_KeySchedule128(key, decKeys);

    clock_t enc_start = clock();
    for (size_t i = 0; i < BENCH_ITERS; i++)
    {
        EncryptBlocksSoft(plain, cipher, len, encKeys);
    }
    clock_t enc_end = clock();

    clock_t dec_start = clock();
    for (size_t i = 0; i < BENCH_ITERS; i++)
    {
        DecryptBlocksSoft(cipher, recovered, len, decKeys);
    }
    clock_t dec_end = clock();

    EncryptBlocksSoft(plain, cipher, len, encKeys);
    DecryptBlocksSoft(cipher, recovered, len, decKeys);
    if (memcmp(plain, recovered, len) != 0)
    {
        fprintf(stderr, "roundtrip verify failed\n");
        free(plain);
        free(cipher);
        free(recovered);
        return 1;
    }

    double total_mib = (double)len * (double)BENCH_ITERS / (1024.0 * 1024.0);
    double enc_sec = Seconds(enc_start, enc_end);
    double dec_sec = Seconds(dec_start, dec_end);

    printf("software encrypt: %.2f MiB/s\n", total_mib / enc_sec);
    printf("software decrypt: %.2f MiB/s\n", total_mib / dec_sec);

    printf("Single software encrypt (32 bytes): %.2f ns\n", (enc_sec * 1e9) / BENCH_ITERS);
    printf("Single software decrypt (32 bytes): %.2f ns\n", (dec_sec * 1e9) / BENCH_ITERS);

    free(plain);
    free(cipher);
    free(recovered);
    return 0;
}
