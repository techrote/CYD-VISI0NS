# EXOTIC-COMPUTE — repository comment snapshot

Source: https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7288127937

Posted: 2026-11-30T18:37:37Z; captured from PR conversation on 2026-11-30.
This is a historical snapshot; the live repository comment is authoritative.

**EXOTIC-COMPUTE: AES/SHA/RSA/RNG as graphics resources on classic ESP32**

The useful candidates are reproducible noise/hash-driven visuals and one bounded large-integer convolution experiment. These peripherals are fixed-function engines, not a second programmable SIMD processor. **No accelerator graphics benchmark or firmware implementation was run in this investigation.** COM28, the endurance capture and mission source were left unchanged.

**Version and available paths**

The installed SDK identifies IDF 4.4.7 at [`38eeba213aa695aabfd6d89aa9f5078dbe5a94c3`](https://github.com/espressif/esp-idf/tree/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3); installed Mbed TLS headers identify 2.28.7. Its sdkconfig enables `CONFIG_MBEDTLS_HARDWARE_AES`, `HARDWARE_SHA` and `HARDWARE_MPI`. Local archive symbol inspection confirms AES ECB/CTR, SHA block/engine locking, MPI hardware multiplication and the corresponding public Mbed TLS functions are present. The inspected `libmbedcrypto.a` is 4,246,928 bytes, SHA256 `ff3db61c6a07f31958b2199a39e876d35a6254032c7aa0c2d90d1002bd3890e9`.

For classic ESP32 the [build selects](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/CMakeLists.txt) **block-register AES and parallel-engine SHA**, not the AES/SHA DMA paths selected on later targets. Current [Mbed TLS documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/protocols/mbedtls.html) describes a newer library/API environment; do not mix its headers or target-specific DMA assumptions with this precompiled 2.28.7 archive. The [classic TRM](https://documentation.espressif.com/esp32_technical_reference_manual_en.pdf) remains the hardware reference.

| Resource | Real operation and access | Plausible visual use | Main limitation |
|---|---|---|---|
| AES | Fixed 16-byte AES block transform with 128/192/256-bit RAM key; `esp_aes_crypt_ecb/ctr`, also aliased by installed Mbed TLS AES API | Counter-derived noise, reproducible particle seeds, avalanche/feedback textures | CPU loads/stores registers and manages stream modes; not an arbitrary multiply, blend, S-box-only instruction or shader |
| SHA | SHA1/256/384/512 compression/digests; prefer Mbed TLS start/update/finish API | Coordinate/time hashes, reproducible noise tiles, optional tile signatures | Fixed round function and state rules; short independent hashes pay padding, lock and state-read costs |
| RSA/MPI | Large integer multiply, modular multiply/exponentiation through Mbed TLS MPI and target backend | Packed polynomial convolution; modular dynamical pictures as a separate effect | Wide integers with carries and expensive setup, not independent pixel lanes |
| RNG | `esp_random()` 32-bit words; `esp_fill_random()` loops over it | One-time captured seeds or stochastic visual injection | RF-off entropy conditions and non-reproducible streams; API polling/reads are CPU work |

**AES: deterministic noise is plausible; amortization has a scheduling cost**

Use an ordinary fixed test key and a documented coordinate/frame/counter encoding. AES output bytes can index a palette or seed an existing feedback field. For a 160×120 indexed field, producing every byte means 1,200 AES blocks; full-screen RGB565 transmission still sends 153,600 bytes. Spatial smoothing or interpolation remains CPU work. A block-avalanche visualization, comparing nearby inputs, is another meaningful effect, but does not accelerate the current matched plasma or stencil.

The installed [block implementation](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/port/aes/block/esp_aes.c) enters a spinlock/critical section, enables the peripheral, reloads the key and runs the operation. Public CTR/CBC calls hold that ownership across the whole buffer; the surrounding mode loops and XORs run on the CPU. A large batch amortizes setup while extending the interrupt-masked interval. Benchmark bounded 16/64/256/512-byte calls before considering a whole-field call. Retain the SDK's validation and completion behavior. Source comments containing cycle estimates are not measurements on this CYD.

The exact comparison is hardware AES versus an independently compiled software AES with identical key, counters, byte order and chunk-continuation state. Merely calling `mbedtls_aes_crypt_ctr` versus `esp_aes_crypt_ctr` is not two backends: the installed header aliases them. Compare a cheap integer PRNG/hash separately as a different output/quality choice.

**SHA: distinguish independent hashes from streaming state**

A SHA256 digest supplies 32 bytes, so 600 independent digests could fill a 160×120 byte field. A compact 16-byte counter message still needs a padded 64-byte SHA256 block. That is an operation-count/traffic observation, not a speed estimate. Chaining a digest into the next input gives a different, serial visual process.

Classic hardware has one active state per algorithm family; SHA384/512 share an engine, and all SHA engines share the text-memory interface. Hardware state can be read but cannot be restored arbitrarily, so this is not a general programmable rotate/add engine. The [low-level header](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/port/include/sha/sha_parallel_engine.h) documents engine ownership and the early-return block operation; the [implementation](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/port/sha/parallel_engine/sha.c) serializes the shared memory.

The [Mbed TLS SHA256 port](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/port/sha/parallel_engine/esp_sha256.c) tries hardware on the first block and falls back to software when unavailable; SHA224 uses software in this path. Finish/free releases ownership. A benchmark must record which backend actually ran. Do not hold a digest session open across unrelated display/queue waits. Hardware SHA may be worth testing for large tile signatures, but the current FNV inspection is deliberately outside frame timing; a stronger digest is not automatically a useful renderer optimization.

**RSA: a concrete convolution experiment, mathematically checked on the host**

The [classic backend](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/port/esp32/bignum.c) rounds operands to 512-bit hardware units, acquires a global MPI lock, enables/clears the engine, copies limbs to peripheral memory, starts it, polls completion and reads the result. The [public MPI wrapper](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/mbedtls/port/esp_bignum.c) uses ordinary multiplication for factors up to 2048 bits with a result up to 4096 bits; larger cases use different paths. Modular operations additionally need modulus-dependent preparation. Two cores cannot simultaneously own the same multiplier.

A bounded proposal is Kronecker-style packing of **nonnegative** samples and coefficients into digits of base `B=2^20`:

```text
A = sum(a[i] * B^i)       H = sum(h[j] * B^j)
P = A * H
c[k] = (P >> (20*k)) & (B-1)
```

For 64 byte samples and 16 byte coefficients, every convolution coefficient is at most `16*255*255=1,040,400 < 2^20`. Therefore digits cannot carry into one another, and the 79 extracted values equal the ordinary integer convolution exactly. The packed operands fit within 1280/320 bits, below the normal hardware factor limit. This is a derived use of ordinary multiplication, **not** modular multiplication or independent SIMD lanes.

A host BigInt check compared 100 deterministic cases, including zero and maximum-value inputs, covering 7,900 output coefficients; all matched the direct sum, with maximum 1,040,400. This validates the packing identity only. **ESP32 packing, hardware execution, timing, display and repeated qualification are NOT RUN.**

Measure complete pack/import/multiply/export/unpack cost against a scalar 16-tap convolution and a MAC16 competitor. Include halos, coefficient reversal, output quantization, limb allocation and the 512-bit rounding. Preallocated MPI objects can remove repeated growth where supported, but import/export can still dominate. Signed filters need a separately proved encoding/carry bound; this proposal must not be relabelled as the existing five-point feedback kernel.

**RNG with networking off**

Both [IDF 4.4.7](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/system/random.html) and [current guidance](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/random.html) require an active RF or internal entropy source for a continuous true-random stream. The normal bootloader disables its temporary source before the app. In this networking-off lab, ordinary runtime output must therefore be described as **pseudo-random**, unless an entropy source is explicitly enabled.

On classic ESP32, [`bootloader_random_enable`](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/bootloader_support/src/bootloader_random_esp32.c) configures SAR ADC and I2S0 internals. It is not a free entropy toggle and must be disabled before ADC/I2S/RF use. No such change is proposed for the frozen graphics profile. Capturing a seed once and expanding it with a deterministic CPU PRNG is the simpler reproducible visual experiment.

The [installed RNG implementation](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/esp_hw_support/hw_random.c) waits against CPU/APB cycles and XORs register reads; `esp_fill_random` adds per-word copying. Current [source at 63cfb033](https://github.com/espressif/esp-idf/blob/63cfb033de58a1436ca6311704ac0d6b4269fe99/components/esp_hw_support/hw_random.c) has additional target-specific/mixing logic. Do not transfer another target's 15–75 kHz documentation note into an asserted classic throughput limit; benchmark the installed API. Hardware RNG cannot be compared bit-for-bit with a deterministic PRNG: compare time and declared visual/statistical properties, not identical bytes or entropy claims.

**Contracts and acceptance gate**

Use word-aligned internal byte-addressable buffers for register-fed paths; AES needs full 16-byte blocks or correctly retained CTR counter/offset/stream state, SHA needs its exact padding/endian conventions, and MPI needs explicit limb/import/export representation. Classic AES/SHA do not require LCD-style DMA buffers, and they do not eliminate CPU transfers. Use task context and supported ownership APIs; direct register access bypasses library locks and can interfere with another task even with networking disabled. Measure critical-section duration, worst-case display latency, allocations and contention, not just bulk bytes/s.

| Candidate | Next bounded comparison | Physical status |
|---|---|---|
| AES noise/avalanche field | Same AES software oracle; then separate integer-PRNG visual alternative | **NOT RUN** |
| SHA coordinate noise/tile signatures | Same SHA software digest; separate short-message and streaming cases, backend recorded | **NOT RUN** |
| Packed RSA convolution | Same integer convolution, then MAC16; full packing/memory cost included | **NOT RUN**; host identity only |
| RNG injection/seeding | RF-off API versus captured-seed PRNG, with reproducibility and entropy labels | **NOT RUN** |

Any accepted candidate needs a new image/source receipt, exact-output oracle where applicable, raw isolated timing distributions, representative visuals, displayed-frame timing and repeated qualification. The existing O3 image `7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0`, frozen source `c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13`, contains none of these proposed accelerator graphical paths. No speedup, entropy certification or renderer replacement is claimed here.

