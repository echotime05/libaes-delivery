#include "aes.h"

#include <immintrin.h>

static inline __m128i AESNI_LoadBlock(const AES_Block_t block) {
  return _mm_loadu_si128((const __m128i *)block);
}

static inline void AESNI_StoreBlock(AES_Block_t block, __m128i value) {
  _mm_storeu_si128((__m128i *)block, value);
}

static inline __m128i AESNI_ExpandKey128(__m128i key, __m128i assist) {
  assist = _mm_shuffle_epi32(assist, 0xff);
  key = _mm_xor_si128(key, _mm_slli_si128(key, 4));
  key = _mm_xor_si128(key, _mm_slli_si128(key, 4));
  key = _mm_xor_si128(key, _mm_slli_si128(key, 4));
  return _mm_xor_si128(key, assist);
}

void AES_KeySchedule128_AESNI(const AES_Key128_t key, AES_Block_t *encryptKeys, AES_Block_t *decryptKeys) {
  __m128i roundKey = _mm_loadu_si128((const __m128i *)key);
  AESNI_StoreBlock(encryptKeys[0], roundKey);

#define AESNI_EXPAND_ROUND(ROUND_INDEX, RCON)                                    \
  do {                                                                           \
    roundKey = AESNI_ExpandKey128(roundKey, _mm_aeskeygenassist_si128(roundKey, \
                                                                      RCON));    \
    AESNI_StoreBlock(encryptKeys[ROUND_INDEX], roundKey);                        \
  } while (0)

  AESNI_EXPAND_ROUND(1, 0x01);
  AESNI_EXPAND_ROUND(2, 0x02);
  AESNI_EXPAND_ROUND(3, 0x04);
  AESNI_EXPAND_ROUND(4, 0x08);
  AESNI_EXPAND_ROUND(5, 0x10);
  AESNI_EXPAND_ROUND(6, 0x20);
  AESNI_EXPAND_ROUND(7, 0x40);
  AESNI_EXPAND_ROUND(8, 0x80);
  AESNI_EXPAND_ROUND(9, 0x1b);
  AESNI_EXPAND_ROUND(10, 0x36);

#undef AESNI_EXPAND_ROUND

  AESNI_StoreBlock(decryptKeys[0], AESNI_LoadBlock(encryptKeys[NUM_ROUND_KEYS_128 - 1]));

  for (size_t i = 1; i < NUM_ROUND_KEYS_128 - 1; i++) {
    __m128i keyMaterial = AESNI_LoadBlock(encryptKeys[NUM_ROUND_KEYS_128 - 1 - i]);
    keyMaterial = _mm_aesimc_si128(keyMaterial);
    AESNI_StoreBlock(decryptKeys[i], keyMaterial);
  }

  AESNI_StoreBlock(decryptKeys[NUM_ROUND_KEYS_128 - 1], AESNI_LoadBlock(encryptKeys[0]));
}

void AES_EncryptBlock_AESNI(AES_Block_t state, const AES_Block_t *keySchedule) {
  __m128i roundState = AESNI_LoadBlock(state);
  roundState = _mm_xor_si128(roundState, AESNI_LoadBlock(keySchedule[0]));

  for (size_t i = 1; i < NUM_ROUND_KEYS_128 - 1; i++) {
    roundState = _mm_aesenc_si128(roundState, AESNI_LoadBlock(keySchedule[i]));
  }

  roundState = _mm_aesenclast_si128(roundState, AESNI_LoadBlock(keySchedule[NUM_ROUND_KEYS_128 - 1]));
  AESNI_StoreBlock(state, roundState);
}

void AES_DecryptBlock_AESNI(AES_Block_t state, const AES_Block_t *keySchedule) {
  __m128i roundState = AESNI_LoadBlock(state);
  roundState = _mm_xor_si128(roundState, AESNI_LoadBlock(keySchedule[0]));

  for (size_t i = 1; i < NUM_ROUND_KEYS_128 - 1; i++) {
    roundState = _mm_aesdec_si128(roundState, AESNI_LoadBlock(keySchedule[i]));
  }

  roundState = _mm_aesdeclast_si128(roundState, AESNI_LoadBlock(keySchedule[NUM_ROUND_KEYS_128 - 1]));
  AESNI_StoreBlock(state, roundState);
}
