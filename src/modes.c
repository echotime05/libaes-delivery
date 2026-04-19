#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "aes_lib.h"
#include "aes.h"

#if defined(_WIN32)
#include <windows.h>
#include <bcrypt.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#endif

struct aes_context {
    bool use_aesni;
    AES_Block_t encryptKeySchedule[NUM_ROUND_KEYS_128];
    AES_Block_t decryptKeySchedule[NUM_ROUND_KEYS_128];
};

static size_t FillBlock(AES_Block_t block, const uint8_t* data, size_t bytesLeftInput) {
    if (bytesLeftInput >= 16) {
        memcpy(block, data, 16);
        return 16;
    }

    memcpy(block, data, bytesLeftInput);
    size_t bytesToPad = 16 - bytesLeftInput;
    for (size_t i = bytesLeftInput; i < 16; i++) {
        ((uint8_t*)(block))[i] = (uint8_t)bytesToPad;
    }
    return bytesLeftInput;
}

aes_status_t aes_init(aes_context_t** ctx, const uint8_t* key) {
    if (!ctx || !key) return AES_ERR_INVALID_PARAM;

    *ctx = (aes_context_t*)malloc(sizeof(aes_context_t));
    if (!*ctx) return AES_ERR_OUT_OF_MEMORY;

    memset(*ctx, 0, sizeof(aes_context_t));
    (*ctx)->use_aesni = AES_HasAESNI();

#if AES_CAN_USE_AESNI
    if ((*ctx)->use_aesni) {
        AES_KeySchedule128_AESNI(key, (*ctx)->encryptKeySchedule, (*ctx)->decryptKeySchedule);
        return AES_SUCCESS;
    }
#endif

    AES_KeySchedule128(key, (*ctx)->encryptKeySchedule);
    return AES_SUCCESS;
}

void aes_free(aes_context_t* ctx) {
    if (ctx) free(ctx);
}

size_t aes_get_padded_len(size_t in_len) {
    size_t bytesToPad = 16 - (in_len % 16);
    if (bytesToPad == 0) bytesToPad = 16;
    return in_len + bytesToPad;
}

void aes_generate_iv(uint8_t* iv) {
    if (!iv) return;

#if defined(_WIN32)
    if (BCryptGenRandom(NULL, iv, 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
        memset(iv, 0, 16);
    }
#else
    FILE* fp = fopen("/dev/urandom", "rb");
    if (!fp) {
        memset(iv, 0, 16);
        return;
    }

    size_t bytesRead = fread(iv, 1, 16, fp);
    fclose(fp);
    if (bytesRead != 16) {
        memset(iv, 0, 16);
    }
#endif
}

aes_status_t aes_encrypt(aes_context_t* ctx, aes_mode_t mode, const uint8_t* iv, 
                         const uint8_t* in, size_t in_len, uint8_t* out, size_t* out_len) {
    if (!ctx || !in || !out || !out_len) return AES_ERR_INVALID_PARAM;
    if (mode == AES_MODE_CBC && !iv) return AES_ERR_INVALID_PARAM;

    size_t required_len = aes_get_padded_len(in_len);
    if (*out_len < required_len) return AES_ERR_BUFFER_TOO_SMALL;

    *out_len = required_len;
    size_t bytesLeft = in_len;
    const uint8_t* inPtr = in;
    uint8_t* outPtr = out;
    uint8_t prevState[16];

    if (mode == AES_MODE_CBC) {
        memcpy(prevState, iv, 16);
    }

    AES_Block_t state;
    while (bytesLeft > 0 || (bytesLeft == 0 && required_len > (size_t)(outPtr - out))) {
        size_t filled = FillBlock(state, inPtr, bytesLeft);
        bytesLeft -= (filled > bytesLeft) ? bytesLeft : filled;
        inPtr += filled;

        if (mode == AES_MODE_CBC) {
            for (int i = 0; i < 16; i++) ((uint8_t*)state)[i] ^= prevState[i];
        }

        if (ctx->use_aesni) {
#if AES_CAN_USE_AESNI
            AES_EncryptBlock_AESNI(state, ctx->encryptKeySchedule);
#else
            AES_EncryptBlock(state, ctx->encryptKeySchedule);
#endif
        } else {
            AES_EncryptBlock(state, ctx->encryptKeySchedule);
        }
        memcpy(outPtr, state, 16);

        if (mode == AES_MODE_CBC) {
            memcpy(prevState, outPtr, 16);
        }
        outPtr += 16;

        if (bytesLeft == 0 && (size_t)(outPtr - out) == required_len) break;
    }

    return AES_SUCCESS;
}

aes_status_t aes_decrypt(aes_context_t* ctx, aes_mode_t mode, const uint8_t* iv, 
                         const uint8_t* in, size_t in_len, uint8_t* out, size_t* out_len) {
    if (!ctx || !in || !out || !out_len || (in_len % 16 != 0)) return AES_ERR_INVALID_PARAM;
    if (mode == AES_MODE_CBC && !iv) return AES_ERR_INVALID_PARAM;

    size_t bytesLeft = in_len;
    const uint8_t* inPtr = in;
    uint8_t* outPtr = out;
    uint8_t prevState[16];
    uint8_t nextPrevState[16];

    if (mode == AES_MODE_CBC) {
        memcpy(prevState, iv, 16);
    }

    AES_Block_t state;
    while (bytesLeft > 0) {
        if (mode == AES_MODE_CBC) {
            memcpy(nextPrevState, inPtr, 16);
        }

        memcpy(state, inPtr, 16);
        if (ctx->use_aesni) {
#if AES_CAN_USE_AESNI
            AES_DecryptBlock_AESNI(state, ctx->decryptKeySchedule);
#else
            AES_DecryptBlock(state, ctx->encryptKeySchedule);
#endif
        } else {
            AES_DecryptBlock(state, ctx->encryptKeySchedule);
        }

        if (mode == AES_MODE_CBC) {
            for (int i = 0; i < 16; i++) ((uint8_t*)state)[i] ^= prevState[i];
            memcpy(prevState, nextPrevState, 16);
        }

        memcpy(outPtr, state, 16);
        inPtr += 16;
        outPtr += 16;
        bytesLeft -= 16;
    }

    // Handle Padding
    uint8_t paddingVal = *(outPtr - 1);
    if (paddingVal == 0 || paddingVal > 16) return AES_ERR_INVALID_PADDING;
    
    for (int i = 1; i <= paddingVal; i++) {
        if (*(outPtr - i) != paddingVal) return AES_ERR_INVALID_PADDING;
    }

    *out_len = in_len - paddingVal;
    return AES_SUCCESS;
}
