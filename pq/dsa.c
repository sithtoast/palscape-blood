// ML-DSA-65 (FIPS 204) with an empty context, from mldsa-native. 0 means it worked.
#include <stddef.h>
#include <stdint.h>
#pragma clang diagnostic ignored "-Wunused-function"
#define MLD_CONFIG_PARAMETER_SET 65
#define MLD_CONFIG_NAMESPACE_PREFIX palscape_mldsa
#define MLD_CONFIG_NO_RANDOMIZED_API
#define MLD_CONFIG_EXTERNAL_API_QUALIFIER static
#define MLD_CONFIG_FILE "../mldsa_native_config.h"
#include "../pkg/mldsa-native/mldsa/mldsa_native.c"

// What goes before a message signed whole: 0, and the length of the context.
static const uint8_t before[2] = {0, 0};

// pk 1952 bytes, sk 4032, seed 32.
int32_t palscape_dsa_keypair(uint8_t *pk, uint8_t *sk, const uint8_t *seed) { return palscape_mldsa_keypair_internal(pk, sk, seed); }
// sig 3309 bytes, rnd 32 random ones.
int32_t palscape_dsa_sign(uint8_t *sig, const uint8_t *m, size_t n, const uint8_t *rnd, const uint8_t *sk) {
    return palscape_mldsa_signature_internal(sig, m, n, before, sizeof before, rnd, sk, 0);
}
int32_t palscape_dsa_verify(const uint8_t *sig, const uint8_t *m, size_t n, const uint8_t *pk) {
    return palscape_mldsa_verify_internal(sig, m, n, before, sizeof before, pk, 0);
}
