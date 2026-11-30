#pragma once
#include <cstddef>
#include <cstdint>

// Graphics-lab candidates; no heap, target intrinsics, radios or peripheral use.
// Each mutable state has one owner. CPU PRNGs have different output/quality
// contracts from AES. The software AES implementation is written from FIPS197;
// xoshiro128++ follows Blackman/Vigna's public-domain reference algorithm:
// https://prng.di.unimi.it/xoshiro128plusplus.c
namespace vl { namespace prng {

struct XorShift32 { uint32_t state; };          // Exactly 4 state bytes.
struct Xoshiro128pp { uint32_t state[4]; };     // Exactly 16 state bytes.
void seedXorShift32(XorShift32 &state, uint32_t seed); // Zero maps to a fixed nonzero seed.
void seedXoshiro128pp(Xoshiro128pp &state, uint32_t seed); // 32-bit seed expands deterministically.
uint32_t nextXorShift32(XorShift32 &state);
uint32_t nextXoshiro128pp(Xoshiro128pp &state);
// Word output is serialized low byte first, independently of host endianness.
// Each call consumes ceil(bytes/4) words; unused tail bytes are discarded.
// Thus arbitrary odd-sized CPU-PRNG calls need not match one combined call.
void fillXorShift32(XorShift32 &state, uint8_t *output, size_t bytes);
void fillXoshiro128pp(Xoshiro128pp &state, uint8_t *output, size_t bytes);

struct Aes128Key { uint8_t round_keys[176]; };  // Expanded once; 176 RAM bytes.
struct Aes128Ctr {
    Aes128Key key;
    uint8_t counter[16];
    uint8_t stream[16];
    size_t offset;
}; // 208 bytes of arrays + sizeof(size_t): 212 on a normal 32-bit ABI; 216 on host 64.

void aes128SetKey(Aes128Key &state, const uint8_t key[16]);
// One encryption block; exact input==output aliasing supported. Key is immutable.
void aes128EncryptBlock(const Aes128Key &state, const uint8_t input[16], uint8_t output[16]);
void aes128CtrInit(Aes128Ctr &state, const uint8_t key[16], const uint8_t counter[16]);
// Increment the entire 128-bit counter big endian AFTER generating each block,
// matching installed esp_aes_crypt_ctr. offset retains partial-block progress.
// input==nullptr means zeros; exact input==output works; partial overlap forbidden.
// bytes==0 permits null buffers and does not advance state. Otherwise output
// and any non-null input must each address bytes valid bytes. Initialize first.
void aes128CtrXor(Aes128Ctr &state, const uint8_t *input, uint8_t *output, size_t bytes);
void aes128CtrFill(Aes128Ctr &state, uint8_t *output, size_t bytes);

} } // namespace vl::prng
