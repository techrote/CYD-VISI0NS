# Deterministic PRNG candidate — native only

This directory is outside `src`: it changes no current graphics firmware,
PlatformIO build inputs, image manifest or serial state. AES hardware timing
and all ESP32 execution remain **NOT RUN**. There is no RSA/SHA/RNG-peripheral
implementation here.

`prng_kernels.cpp` supplies xorshift32, xoshiro128++ and software AES128 with
a counter stream. AES was written directly from the FIPS197 transforms and
standard S-box; no AES library implementation was copied. xoshiro128++ is
the David Blackman/Sebastiano Vigna algorithm, whose reference is dedicated
to the public domain with permission to use/modify/distribute:
https://prng.di.unimi.it/xoshiro128plusplus.c . The CPU generators produce
different streams/quality from AES and are not exact-output AES competitors.

## Contracts and memory

| Candidate | State contract | RAM state |
| --- | --- | ---: |
| xorshift32 | shifts 13/17/5; zero seed maps to 0x6d2b79f5 | 4 bytes |
| xoshiro128++ | four words; explicit 32-bit seed expander; direct state must not be all zero | 16 bytes |
| Software AES128 CTR | 176-byte expanded key, 16-byte counter, 16-byte stream cache, size_t offset | 212 bytes on a normal 32-bit ABI; host sizeof 216 |

All mutable state is caller-owned, with one owner at a time. There are no heap
allocations or writable global tables. The 256-byte S-box is const; target ELF
placement still needs checking. Block encryption has 32 bytes of local arrays;
compiler spills/call frames add to actual stack use and must be measured.

CPU word streams are serialized little endian explicitly. Each fill consumes
ceil(bytes/4) words and discards unused bytes in its last word. This preserves
the 4/16-byte state budgets; odd-sized CPU fill calls do not necessarily match
one combined fill. Planned 32/256/2048-byte batches avoid that distinction.

AES CTR increments the entire 128-bit counter **big endian after generating
the block**, exactly as the installed `esp_aes_crypt_ctr` code does. It retains
offset and cached stream bytes, so arbitrary chunk splits reproduce one combined
call. `aes128CtrXor` accepts ordinary input or null for implicit zero bytes;
`aes128CtrFill` is the latter case. Zero length allows null buffers and does
not advance state. Exact in-place XOR is supported; partial overlap is not.
Use `aes128CtrXor` with the same prepared zero input as hardware when comparing
matched input-load/setup scope; implicit-zero fill omits those input loads.

The installed IDF 4.4.7 `esp_aes_context` header contains two uint8_t fields and
a 32-byte key: estimated sizeof 34 with alignment 1. A combined hardware CTR
state needs that context, 16-byte counter, 16-byte stream and 32-bit size_t offset.
With explicitly 4-byte-aligned counter/cache arrays, a typical layout is 72 bytes.
These are **header/ABI estimates, not target measurements**. Print target sizeof,
alignof and counter/cache addresses before timing: the classic backend uses
word accesses for these arrays. Public ECB calls reload the key and acquire the
hardware each time; one CTR call amortizes setup but holds the critical section
across its whole buffer. Keep those different scopes separate in results.

## Native qualification

Run from WSL:

```sh
cd /mnt/c/cyd-diviner/CYD-VISI0NS-physical-envelope-001/experiments/physical-envelope-001/research/prng-candidate
bash run_native.sh
```

The script builds O2/O3 with ASan/UBSan and strict warnings, writing
`native-o2.log` and `native-o3.log`. Tests include FIPS197 AES128 ECB, the zero
key/block vector, SP800-38A four-block CTR, in-place operation, partial-block
continuity, full counter carry, changed seeds/keys/counters, zero/odd lengths,
guard bytes and 2048-byte batch boundaries. Native timings are not ESP32 results;
statistical quality and hardware latency have not been assessed.

Primary vector/algorithm sources:
- https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.197-upd1.pdf
- https://nvlpubs.nist.gov/nistpubs/Legacy/SP/nistspecialpublication800-38a.pdf
- https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/port/aes/block/esp_aes.c
