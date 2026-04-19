#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
#include <openssl/provider.h>
#endif

#define MB (1024 * 1024)

double get_time_ms(void)
{
    return (double)clock() / (double)CLOCKS_PER_SEC * 1000.0;
}

void test_openssl_performance(const EVP_CIPHER *cipher, const char *mode_name)
{
    const size_t data_size = 8 * MB;
    printf("\n[Testing OpenSSL %s Mode - 8MB Data]\n", mode_name);
    printf("Data size: %.2f MB (%zu bytes)\n", (double)data_size / MB, data_size);
    fflush(stdout);

    uint8_t *plaintext = malloc(data_size);
    memset(plaintext, 0xAB, data_size);

    int key_len = EVP_CIPHER_key_length(cipher);
    int iv_len = EVP_CIPHER_iv_length(cipher);

    uint8_t *key = malloc(key_len);
    memset(key, 0x12, key_len);

    uint8_t *iv = NULL;
    if (iv_len > 0)
    {
        iv = malloc(iv_len);
        memset(iv, 0x34, iv_len);
    }

    size_t out_buf_size = data_size + EVP_CIPHER_block_size(cipher);
    uint8_t *ciphertext = malloc(out_buf_size);
    uint8_t *decrypted = malloc(out_buf_size);

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    assert(ctx != NULL);

    // ================= 加密 =================
    int len;
    int ciphertext_len;

    double start_enc = get_time_ms();

    if (EVP_EncryptInit_ex(ctx, cipher, NULL, key, iv) != 1)
    {
        printf("EVP_EncryptInit_ex failed\n");
    }
    if (EVP_EncryptUpdate(ctx, ciphertext, &len, plaintext, data_size) != 1)
    {
        printf("EVP_EncryptUpdate failed\n");
    }
    ciphertext_len = len;
    if (EVP_EncryptFinal_ex(ctx, ciphertext + len, &len) != 1)
    {
        printf("EVP_EncryptFinal_ex failed\n");
    }
    ciphertext_len += len;

    double enc_time = get_time_ms() - start_enc;

    printf("Encrypted size: %d bytes\n", ciphertext_len);
    printf("Encryption time: %.2f ms\n", enc_time);
    if (enc_time > 0)
    {
        printf("Encryption speed: %.2f MB/s\n", (double)data_size / MB / (enc_time / 1000.0));
    }
    else
    {
        printf("Encryption speed: > 8000 MB/s (Too fast to measure with clock())\n");
    }

    // ================= 解密 =================
    int decrypted_len;

    double start_dec = get_time_ms();

    if (EVP_DecryptInit_ex(ctx, cipher, NULL, key, iv) != 1)
    {
        printf("EVP_DecryptInit_ex failed\n");
    }
    if (EVP_DecryptUpdate(ctx, decrypted, &len, ciphertext, ciphertext_len) != 1)
    {
        printf("EVP_DecryptUpdate failed\n");
    }
    decrypted_len = len;
    int ret = EVP_DecryptFinal_ex(ctx, decrypted + len, &len);
    if (ret != 1)
    {
        printf("EVP_DecryptFinal_ex failed\n");
    }
    decrypted_len += len;

    double dec_time = get_time_ms() - start_dec;

    printf("Decrypted size: %d bytes\n", decrypted_len);
    printf("Decryption time: %.2f ms\n", dec_time);
    if (dec_time > 0)
    {
        printf("Decryption speed: %.2f MB/s\n", (double)data_size / MB / (dec_time / 1000.0));
    }
    else
    {
        printf("Decryption speed: > 8000 MB/s (Too fast to measure with clock())\n");
    }

    if (decrypted_len != data_size)
    {
        printf("[FAIL] Data length mismatch: expected %zu, got %d\n", data_size, decrypted_len);
    }
    else if (memcmp(plaintext, decrypted, data_size) != 0)
    {
        printf("[FAIL] Data content mismatch!\n");
    }
    else
    {
        printf("[PASS] Data integrity verified\n");
    }

    EVP_CIPHER_CTX_free(ctx);
    free(key);
    free(iv);
    free(plaintext);
    free(ciphertext);
    free(decrypted);
}

int main()
{
    printf("--- OpenSSL Crypto Performance Test ---\n");

#if OPENSSL_VERSION_NUMBER >= 0x30000000L
    // 加载 OpenSSL 3.x 中的 legacy provider 以支持单 DES
    OSSL_PROVIDER_load(NULL, "legacy");
    OSSL_PROVIDER_load(NULL, "default");
#endif

    // --- AES 测试 ---
    test_openssl_performance(EVP_aes_128_ecb(), "AES-128-ECB");
    test_openssl_performance(EVP_aes_128_cbc(), "AES-128-CBC");

    // --- DES 测试 ---
    test_openssl_performance(EVP_des_ecb(), "DES-ECB");
    test_openssl_performance(EVP_des_cbc(), "DES-CBC");

    // --- 3DES (Triple DES) 测试 ---
    test_openssl_performance(EVP_des_ede3_ecb(), "3DES-ECB");
    test_openssl_performance(EVP_des_ede3_cbc(), "3DES-CBC");

    printf("\n--- All performance tests completed! ---\n");

    return 0;
}
