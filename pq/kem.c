// ML-KEM-768 (FIPS 203), from mlkem-native. Its functions stay in this file but for these three, which
// take their randomness from the caller. 0 means it worked.
#include <stdint.h>
#pragma clang diagnostic ignored "-Wunused-function"
#define MLK_CONFIG_PARAMETER_SET 768
#define MLK_CONFIG_NAMESPACE_PREFIX palscape_mlkem
#define MLK_CONFIG_NO_RANDOMIZED_API
#define MLK_CONFIG_EXTERNAL_API_QUALIFIER static
#define MLK_CONFIG_FILE "../mlkem_native_config.h"
#include "../pkg/mlkem-native/mlkem/mlkem_native.c"

// pk 1184 bytes, sk 2400, seed 64.
int32_t palscape_kem_keypair(uint8_t *pk, uint8_t *sk, const uint8_t *seed) { return palscape_mlkem_keypair_derand(pk, sk, seed); }
// ct 1088 bytes, ss 32, coins 32. Refuses a public key that isn't one.
int32_t palscape_kem_enc(uint8_t *ct, uint8_t *ss, const uint8_t *pk, const uint8_t *coins) { return palscape_mlkem_enc_derand(ct, ss, pk, coins); }
int32_t palscape_kem_dec(uint8_t *ss, const uint8_t *ct, const uint8_t *sk) { return palscape_mlkem_dec(ss, ct, sk); }
