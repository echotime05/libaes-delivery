#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#include "aes_lib.h"

#define MB (1024 * 1024)

double get_time_ms(void)
{
    return (double)clock() / (double)CLOCKS_PER_SEC * 1000.0;
}

void test_8mb_performance(aes_context_t *ctx, int mode, const char *mode_name);

void print_hex(const char *label, const uint8_t *data, size_t len)
{
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++)
    {
        printf("%02x", data[i]);
    }
    printf("\n");
}

int main()
{
    printf("--- AES Library Simple Test ---\n");

    const uint8_t key[16] = {
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c};
    const char *plaintext = "Hello, AES Library! This is a test.";
    size_t in_len = strlen(plaintext);

    aes_context_t *ctx;
    if (aes_init(&ctx, key) != AES_SUCCESS)
    {
        printf("Failed to init AES context\n");
        return 1;
    }

    // 1. ECB Test
    printf("\n[Testing ECB Mode]\n");
    size_t out_len = aes_get_padded_len(in_len);
    uint8_t *ciphertext = malloc(out_len);

    if (aes_encrypt(ctx, AES_MODE_ECB, NULL, (uint8_t *)plaintext, in_len, ciphertext, &out_len) != AES_SUCCESS)
    {
        printf("ECB Encryption failed\n");
        return 1;
    }
    print_hex("Ciphertext", ciphertext, out_len);

    uint8_t *decrypted = malloc(out_len);
    size_t dec_len = out_len;
    if (aes_decrypt(ctx, AES_MODE_ECB, NULL, ciphertext, out_len, decrypted, &dec_len) != AES_SUCCESS)
    {
        printf("ECB Decryption failed\n");
        return 1;
    }
    decrypted[dec_len] = '\0';
    printf("Decrypted: %s\n", decrypted);
    assert(strcmp(plaintext, (char *)decrypted) == 0);

    // 2. CBC Test
    printf("\n[Testing CBC Mode]\n");
    uint8_t iv[16];
    aes_generate_iv(iv);
    print_hex("IV", iv, 16);

    out_len = aes_get_padded_len(in_len);
    if (aes_encrypt(ctx, AES_MODE_CBC, iv, (uint8_t *)plaintext, in_len, ciphertext, &out_len) != AES_SUCCESS)
    {
        printf("CBC Encryption failed\n");
        return 1;
    }
    print_hex("Ciphertext", ciphertext, out_len);

    dec_len = out_len;
    if (aes_decrypt(ctx, AES_MODE_CBC, iv, ciphertext, out_len, decrypted, &dec_len) != AES_SUCCESS)
    {
        printf("CBC Decryption failed\n");
        return 1;
    }
    decrypted[dec_len] = '\0';
    printf("Decrypted: %s\n", decrypted);
    assert(strcmp(plaintext, (char *)decrypted) == 0);

    printf("\n--- All tests passed! ---\n");

    // 3. Performance Test - 8MB ECB
    test_8mb_performance(ctx, AES_MODE_ECB, "ECB");

    // 4. Performance Test - 8MB CBC
    test_8mb_performance(ctx, AES_MODE_CBC, "CBC");

    printf("\n--- All performance tests completed! ---\n");

    aes_free(ctx);
    free(ciphertext);
    free(decrypted);

    return 0;
}

void test_8mb_performance(aes_context_t *ctx, int mode, const char *mode_name)
{
    const size_t data_size = 8 * MB;
    printf("\n[Testing %s Mode - 8MB Data]\n", mode_name);
    printf("Data size: %.2f MB (%zu bytes)\n", (double)data_size / MB, data_size);

    uint8_t *plaintext = malloc(data_size);
    memset(plaintext, 0xAB, data_size);

    uint8_t iv[16];
    if (mode == AES_MODE_CBC)
    {
        aes_generate_iv(iv);
        print_hex("IV", iv, 16);
    }

    size_t out_len = aes_get_padded_len(data_size);
    uint8_t *ciphertext = malloc(out_len);
    uint8_t *decrypted = malloc(out_len);

    double start_enc = get_time_ms();
    if (aes_encrypt(ctx, mode, mode == AES_MODE_CBC ? iv : NULL, plaintext, data_size, ciphertext, &out_len) != AES_SUCCESS)
    {
        printf("Encryption failed\n");
        free(plaintext);
        free(ciphertext);
        free(decrypted);
        return;
    }
    double enc_time = get_time_ms() - start_enc;
    printf("Encrypted size: %zu bytes\n", out_len);
    printf("Encryption time: %.2f ms\n", enc_time);
    printf("Encryption speed: %.2f MB/s\n", (double)data_size / MB / (enc_time / 1000.0));

    size_t dec_len = out_len;
    double start_dec = get_time_ms();
    if (aes_decrypt(ctx, mode, mode == AES_MODE_CBC ? iv : NULL, ciphertext, out_len, decrypted, &dec_len) != AES_SUCCESS)
    {
        printf("Decryption failed\n");
        free(plaintext);
        free(ciphertext);
        free(decrypted);
        return;
    }
    double dec_time = get_time_ms() - start_dec;
    printf("Decrypted size: %zu bytes\n", dec_len);
    printf("Decryption time: %.2f ms\n", dec_time);
    printf("Decryption speed: %.2f MB/s\n", (double)data_size / MB / (dec_time / 1000.0));

    assert(dec_len == data_size);
    assert(memcmp(plaintext, decrypted, data_size) == 0);
    printf("[PASS] Data integrity verified\n");

    free(plaintext);
    free(ciphertext);
    free(decrypted);
}
