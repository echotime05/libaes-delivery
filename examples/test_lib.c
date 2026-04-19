#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "aes_lib.h"

void print_hex(const char* label, const uint8_t* data, size_t len) {
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++) {
        printf("%02x", data[i]);
    }
    printf("\n");
}

int main() {
    printf("--- AES Library Simple Test ---\n");

    const uint8_t key[16] = {
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
    };
    const char* plaintext = "Hello, AES Library! This is a test.";
    size_t in_len = strlen(plaintext);
    
    aes_context_t* ctx;
    if (aes_init(&ctx, key) != AES_SUCCESS) {
        printf("Failed to init AES context\n");
        return 1;
    }

    // 1. ECB Test
    printf("\n[Testing ECB Mode]\n");
    size_t out_len = aes_get_padded_len(in_len);
    uint8_t* ciphertext = malloc(out_len);
    
    if (aes_encrypt(ctx, AES_MODE_ECB, NULL, (uint8_t*)plaintext, in_len, ciphertext, &out_len) != AES_SUCCESS) {
        printf("ECB Encryption failed\n");
        return 1;
    }
    print_hex("Ciphertext", ciphertext, out_len);

    uint8_t* decrypted = malloc(out_len);
    size_t dec_len = out_len;
    if (aes_decrypt(ctx, AES_MODE_ECB, NULL, ciphertext, out_len, decrypted, &dec_len) != AES_SUCCESS) {
        printf("ECB Decryption failed\n");
        return 1;
    }
    decrypted[dec_len] = '\0';
    printf("Decrypted: %s\n", decrypted);
    assert(strcmp(plaintext, (char*)decrypted) == 0);

    // 2. CBC Test
    printf("\n[Testing CBC Mode]\n");
    uint8_t iv[16];
    aes_generate_iv(iv);
    print_hex("IV", iv, 16);

    out_len = aes_get_padded_len(in_len);
    if (aes_encrypt(ctx, AES_MODE_CBC, iv, (uint8_t*)plaintext, in_len, ciphertext, &out_len) != AES_SUCCESS) {
        printf("CBC Encryption failed\n");
        return 1;
    }
    print_hex("Ciphertext", ciphertext, out_len);

    dec_len = out_len;
    if (aes_decrypt(ctx, AES_MODE_CBC, iv, ciphertext, out_len, decrypted, &dec_len) != AES_SUCCESS) {
        printf("CBC Decryption failed\n");
        return 1;
    }
    decrypted[dec_len] = '\0';
    printf("Decrypted: %s\n", decrypted);
    assert(strcmp(plaintext, (char*)decrypted) == 0);

    printf("\n--- All tests passed! ---\n");

    aes_free(ctx);
    free(ciphertext);
    free(decrypted);

    return 0;
}
