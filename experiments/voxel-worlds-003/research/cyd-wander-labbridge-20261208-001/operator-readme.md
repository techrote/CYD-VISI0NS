# CYD-WANDER lab bridge

This opt-in environment builds an app image for the existing 4 MiB dual-OTA
profile. It is an application-only audition candidate. It does not make or run
a flash command and must not be used with the standard flash scripts.

The installed resident stays in app0 (0x10000). The candidate image is staged
in app1 (0x190000), with the existing partition table and bootloader retained.
The app reports a CYD_WANDER_BUILD:<commit>:<tree-sha256> marker derived from
clean, committed WANDER source, plus the exact firmware-input fingerprint from
the verified PlatformIO receipt. The package gate requires the exact board MAC,
current clean WANDER tree, full firmware-input manifest and image hashes, and
retained app0 identity.
The retained identity uses two named domains: the full 986,112-byte binary
file hash of the retained qualified source244 package's firmware.bin (A6...),
and the embedded verified image digest returned by ESP-IDF
esp_partition_get_sha256(APP) (66a...). The private factory backup predates
that A6 installation and does not establish its identity. The runtime return
guard compares only the embedded digest; it never compares it to a full-file
hash.
The generated partitions.bin is 3,072 bytes and has its own separate build hash.
The expected device-table digest is SHA-256 of that verified table followed by
1,024 erased 0xFF bytes (e119...). It is derived build evidence and explicitly
not a host readback. The lab firmware reads and hashes all 4,096 bytes at 0x8000
on the device before reporting LAB_READY.

The resident serial receiver has a legacy marker check. The lab image therefore
also embeds VISIONS_BUILD:<WANDER commit12>:clean:<WANDER tree> as a transport
compatibility token. Its manifest labels this token as protocol-only; the actual
app provenance remains CYD_WANDER_BUILD and CYD_WANDER_INPUTS. The ordinary
VISI0NS uploader does not accept this package type; use the separate guarded
WANDER adapter.

The lab-only b serial command rejects the running PENDING_VERIFY candidate and
restarts through the bootloader rollback path to app0. The Arduino rollback hook
keeps the candidate pending throughout the audition; this candidate has no
confirmation path. After the first presented frame, LAB_READY requires the
expected running and selected app1 offsets, a 320x240 display, ready touch
input, valid app0 with the pinned embedded digest, and the live 4,096-byte table
digest. A failed check rejects the pending image. A reset during the pending
audition also relies on bootloader rollback. A physical serial audition uses
the separate WANDER-only adapter; it preflights the live app0 identity and
verifies that HELLO advertises only the expected OTA1 slot before starting an
upload.

Build, package and inspect locally:

    python -m platformio run -e cyd-labbridge
    python tools/package_labbridge.py --target-mac MAC
    python tools/wander_ota_adapter.py --package build/labbridge/CYD-WANDER-LABBRIDGE-COMMIT.zip --expected-mac MAC --port COM28 --inspect-only

The package ZIP contains only firmware/firmware.bin and its manifest. The
adapter validates the archive, current source tree, build-input map, embedded
markers, hashes and board profile before it opens COM28; it then requires live
app0 VALID/source status and HELLO's exact app1 offset/capacity. Its default
action stages and aborts. --commit asks for the exact
COMMIT WANDER <MAC> <archive SHA-256> <image SHA-256> token, waits for a matching
LAB_READY while the image is still PENDING_VERIFY, then offers serial b rollback,
one validated RTS reset, or leaving it pending. The tool keeps DTR/RTS low until
the explicitly selected one-shot RTS reset and writes a raw UART/session receipt.
This package is not physically qualified or pushed by this workflow.
