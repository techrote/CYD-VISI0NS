#pragma once

#include <cstddef>
#include <cstdint>

// Deterministic test double for the receiver's mbedTLS boundary. This lets the
// native harness execute the real receiver/parser and hash-flow checks without
// claiming to qualify mbedTLS itself.
struct mbedtls_sha256_context {
  uint32_t state;
  uint64_t size;
};

void mbedtls_sha256_init(mbedtls_sha256_context* context);
int mbedtls_sha256_starts_ret(mbedtls_sha256_context* context, int is224);
int mbedtls_sha256_update_ret(mbedtls_sha256_context* context,
                              const unsigned char* input, size_t size);
int mbedtls_sha256_finish_ret(mbedtls_sha256_context* context,
                              unsigned char output[32]);
void mbedtls_sha256_free(mbedtls_sha256_context* context);
