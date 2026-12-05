import hashlib
from pathlib import Path
import unittest

from protocol import (
    ACK, DATA_OFFSET, END, HEADER, INACTIVITY_TIMEOUT_MS, VERIFIED_CONFIRMATION_TIMEOUT_MS,
    START, Kind, MAX_DATA, Decoder, Frame, ProtocolError,
    decode, encode, upload_frames,
)

ROOT = Path(__file__).resolve().parents[3]


class MockReceiver:
    """Small host oracle for the future C++ state machine; it never writes flash."""

    ACCEPTED = 0
    VERIFIED = 1
    COMMIT_SELECTED = 2
    ABORTED = 3
    WRONG_MAC = 6
    NO_SLOT = 7
    OVERSIZE = 8
    BAD_SEQUENCE = 4
    BAD_CRC = 2
    BAD_OFFSET = 9
    BAD_IMAGE = 13

    def __init__(self, mac, capacity, session):
        self.mac = bytes.fromhex(mac.replace(":", ""))
        self.capacity = capacity
        self.session = session
        self.next_sequence = 0
        self.state = "waiting"
        self.staged = bytearray()
        self.expected_size = 0
        self.expected_digest = b""
        self.source_commit = b""
        self.source_tree_sha256 = b""
        self.source_dirty = False
        self.boot_selected = False
        self.last_activity_ms = 0

    def poll_timeout(self, now_ms):
        if self.state not in ("waiting", "receiving", "verified"):
            return False
        limit = (VERIFIED_CONFIRMATION_TIMEOUT_MS if self.state == "verified"
                 else INACTIVITY_TIMEOUT_MS)
        if now_ms - self.last_activity_ms <= limit:
            return False
        self.state = "error"
        self.staged.clear()
        return True

    def _ack(self, sequence, status, kind=Kind.ACK):
        return encode(Frame(kind, sequence, self.session, ACK.pack(sequence, status)))

    def receive(self, wire):
        self.last_activity_ms += 1
        try:
            frame = decode(wire)
        except ProtocolError as error:
            sequence = HEADER.unpack_from(wire)[4] if len(wire) >= HEADER.size else 0
            reason = self.BAD_CRC if "CRC" in str(error) else self.BAD_IMAGE
            self.state = "error"
            self.staged.clear()
            return self._ack(sequence, reason, Kind.NAK)
        if frame.session != self.session:
            self.state = "error"
            return self._ack(frame.sequence, self.BAD_IMAGE, Kind.NAK)
        if frame.sequence != self.next_sequence:
            self.state = "error"
            self.staged.clear()
            return self._ack(frame.sequence, self.BAD_SEQUENCE, Kind.NAK)

        if frame.kind == Kind.START:
            mac, size, digest, source, dirty, source_tree = START.unpack(frame.payload)
            if mac != self.mac:
                self.state = "error"
                return self._ack(frame.sequence, self.WRONG_MAC, Kind.NAK)
            if not self.capacity:
                self.state = "error"
                return self._ack(frame.sequence, self.NO_SLOT, Kind.NAK)
            if size == 0 or size > self.capacity:
                self.state = "error"
                return self._ack(frame.sequence, self.OVERSIZE, Kind.NAK)
            if dirty not in (0, 1):
                self.state = "error"
                return self._ack(frame.sequence, self.BAD_IMAGE, Kind.NAK)
            self.expected_size, self.expected_digest, self.source_commit = size, digest, source
            self.source_tree_sha256, self.source_dirty = source_tree, bool(dirty)
            self.state = "receiving"
            self.next_sequence += 1
            return self._ack(frame.sequence, self.ACCEPTED)
        if frame.kind == Kind.DATA and self.state == "receiving":
            if len(frame.payload) <= 4:
                self.state = "error"
                return self._ack(frame.sequence, self.BAD_OFFSET, Kind.NAK)
            offset = DATA_OFFSET.unpack_from(frame.payload)[0]
            block = frame.payload[4:]
            if offset != len(self.staged) or len(self.staged) + len(block) > self.expected_size:
                self.state = "error"
                self.staged.clear()
                return self._ack(frame.sequence, self.BAD_OFFSET, Kind.NAK)
            self.staged.extend(block)
            self.next_sequence += 1
            return self._ack(frame.sequence, self.ACCEPTED)
        if frame.kind == Kind.END and self.state == "receiving":
            size, digest = END.unpack(frame.payload)
            build_state = b"dirty" if self.source_dirty else b"clean"
            marker = (b"VISIONS_BUILD:" + self.source_commit.hex()[:12].encode() +
                      b":" + build_state + b":" + self.source_tree_sha256.hex().encode())
            if (size != self.expected_size or len(self.staged) != size or
                    digest != self.expected_digest or hashlib.sha256(self.staged).digest() != digest or
                    marker not in self.staged):
                self.state = "error"
                self.staged.clear()
                return self._ack(frame.sequence, self.BAD_IMAGE, Kind.NAK)
            self.state = "verified"
            self.next_sequence += 1
            return self._ack(frame.sequence, self.VERIFIED)
        if frame.kind == Kind.ABORT and self.state in ("waiting", "receiving", "verified"):
            self.staged.clear()
            self.state = "aborted"
            self.next_sequence += 1
            return self._ack(frame.sequence, self.ABORTED)
        if frame.kind == Kind.COMMIT and self.state == "verified":
            self.boot_selected = True
            self.state = "restart-ready"
            self.next_sequence += 1
            return self._ack(frame.sequence, self.COMMIT_SELECTED)
        self.state = "error"
        self.staged.clear()
        return self._ack(frame.sequence, self.BAD_IMAGE, Kind.NAK)


class SerialOtaProtocolTests(unittest.TestCase):
    def setUp(self):
        self.image = bytes((i * 73 + 19) & 255 for i in range(4097))
        self.frames = list(upload_frames(
            self.image,
            "b8:bb:11:82:b2:24",
            "0123456789abcdef0123456789abcdef01234567",
            session=0x13579BDF,
        ))

    def test_frame_round_trip_and_upload_reassembly(self):
        decoded = [decode(encode(frame)) for frame in self.frames]
        self.assertEqual(decoded, self.frames)
        self.assertEqual(decoded[0].kind, Kind.START)
        self.assertEqual(decoded[-1].kind, Kind.END)
        rebuilt = bytearray()
        for frame in decoded[1:-1]:
            offset = DATA_OFFSET.unpack_from(frame.payload)[0]
            self.assertEqual(offset, len(rebuilt))
            rebuilt.extend(frame.payload[DATA_OFFSET.size:])
        self.assertEqual(bytes(rebuilt), self.image)
        size, digest = END.unpack(decoded[-1].payload)
        self.assertEqual(size, len(self.image))
        self.assertEqual(digest, hashlib.sha256(self.image).digest())
        self.assertTrue(all(len(frame.payload) <= MAX_DATA + 4 for frame in decoded))

    def test_stream_decoder_accepts_arbitrary_split_boundaries(self):
        wire = b"noise" + b"".join(encode(frame) for frame in self.frames)
        decoder = Decoder()
        found = []
        widths = (1, 3, 17, 64, 257, 1024)
        offset = 0
        i = 0
        while offset < len(wire):
            width = widths[i % len(widths)]
            found.extend(decoder.feed(wire[offset:offset + width]))
            offset += width
            i += 1
        self.assertEqual(found, self.frames)
        self.assertEqual(len(decoder._buffer), 0)

    def test_crc_error_is_counted_and_dropped(self):
        damaged = bytearray(encode(self.frames[1]))
        damaged[-1] ^= 0x80
        decoder = Decoder()
        self.assertEqual(decoder.feed(bytes(damaged)), [])
        self.assertEqual(decoder.crc_errors, 1)

    def test_invalid_header_resynchronizes_to_next_valid_frame(self):
        invalid = bytearray(encode(Frame(Kind.ABORT, 77, 9, b"")))
        invalid[6:8] = (MAX_DATA + 5).to_bytes(2, "little")
        wire = bytes(invalid) + encode(self.frames[0])
        decoder = Decoder()
        self.assertEqual(decoder.feed(wire), [self.frames[0]])
        self.assertGreater(decoder.malformed, 0)

    def test_payload_and_stream_bounds_are_enforced(self):
        with self.assertRaises(ProtocolError):
            encode(Frame(Kind.DATA, 0, 0, b"x" * (MAX_DATA + 5)))
        decoder = Decoder()
        with self.assertRaises(ProtocolError):
            decoder.feed(b"x" * (MAX_DATA + 25))
        with self.assertRaises(ProtocolError):
            list(upload_frames(self.image, "00:11", "0" * 40, 1))
        with self.assertRaisesRegex(ProtocolError, "full 20-byte SHA"):
            list(upload_frames(self.image, "b8:bb:11:82:b2:24", "0" * 24, 1))

    def _valid_mock_image(self):
        commit = "0123456789abcdef0123456789abcdef01234567"
        tree = "0123456789abcdef" * 4
        marker = b"VISIONS_BUILD:" + commit[:12].encode() + b":clean:" + tree.encode()
        return commit, b"\xe9" + bytes(range(128)) + marker + bytes(range(64))

    def test_mock_receiver_rejects_wrong_mac_and_oversize_before_writing(self):
        commit, image = self._valid_mock_image()
        frames = list(upload_frames(image, "00:00:00:00:00:01", commit, 11))
        wrong_mac = MockReceiver("b8:bb:11:82:b2:24", 4096, 11)
        response = decode(wrong_mac.receive(encode(frames[0])))
        self.assertEqual(response.kind, Kind.NAK)
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.WRONG_MAC)
        self.assertEqual(wrong_mac.staged, b"")

        oversized = list(upload_frames(image, "b8:bb:11:82:b2:24", commit, 12))
        tiny_slot = MockReceiver("b8:bb:11:82:b2:24", len(image) - 1, 12)
        response = decode(tiny_slot.receive(encode(oversized[0])))
        self.assertEqual(response.kind, Kind.NAK)
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.OVERSIZE)
        self.assertEqual(tiny_slot.staged, b"")

        no_slot = MockReceiver("b8:bb:11:82:b2:24", 0, 16)
        no_slot_frames = list(upload_frames(image, "b8:bb:11:82:b2:24", commit, 16))
        response = decode(no_slot.receive(encode(no_slot_frames[0])))
        self.assertEqual(response.kind, Kind.NAK)
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.NO_SLOT)
        self.assertEqual(no_slot.staged, b"")

    def test_mock_receiver_rejects_bad_sequence_and_crc(self):
        commit, image = self._valid_mock_image()
        frames = list(upload_frames(image, "b8:bb:11:82:b2:24", commit, 13))
        bad_sequence = MockReceiver("b8:bb:11:82:b2:24", 4096, 13)
        wrong = Frame(Kind.START, 1, 13, frames[0].payload)
        response = decode(bad_sequence.receive(encode(wrong)))
        self.assertEqual(response.kind, Kind.NAK)
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.BAD_SEQUENCE)

        bad_crc = MockReceiver("b8:bb:11:82:b2:24", 4096, 13)
        wire = bytearray(encode(frames[0]))
        wire[-1] ^= 1
        response = decode(bad_crc.receive(bytes(wire)))
        self.assertEqual(response.kind, Kind.NAK)
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.BAD_CRC)
        self.assertEqual(bad_crc.staged, b"")

    def test_mock_receiver_abort_leaves_old_boot_selection(self):
        commit, image = self._valid_mock_image()
        frames = list(upload_frames(image, "b8:bb:11:82:b2:24", commit, 14, chunk_size=16))
        receiver = MockReceiver("b8:bb:11:82:b2:24", 4096, 14)
        self.assertEqual(ACK.unpack(decode(receiver.receive(encode(frames[0]))).payload)[1], MockReceiver.ACCEPTED)
        self.assertEqual(ACK.unpack(decode(receiver.receive(encode(frames[1]))).payload)[1], MockReceiver.ACCEPTED)
        abort = Frame(Kind.ABORT, 2, 14, b"")
        response = decode(receiver.receive(encode(abort)))
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.ABORTED)
        self.assertEqual(receiver.state, "aborted")
        self.assertEqual(receiver.staged, b"")
        self.assertFalse(receiver.boot_selected)


    def test_mock_receiver_rejects_bad_digest_and_missing_source_marker(self):
        commit, image = self._valid_mock_image()
        missing_marker = image.replace(b":clean", b":dirty")
        scenarios = [
            list(upload_frames(missing_marker, "b8:bb:11:82:b2:24", commit, 17, chunk_size=64)),
            list(upload_frames(image, "b8:bb:11:82:b2:24", commit, 17, chunk_size=64)),
        ]
        bad_digest_frames = scenarios[1]
        good_end = bad_digest_frames[-1]
        size, _ = END.unpack(good_end.payload)
        bad_digest_frames[-1] = Frame(Kind.END, good_end.sequence, good_end.session,
                                      END.pack(size, bytes(32)))
        for frames in scenarios:
            receiver = MockReceiver("b8:bb:11:82:b2:24", 4096, 17)
            response = None
            for frame in frames:
                response = decode(receiver.receive(encode(frame)))
                if response.kind == Kind.NAK:
                    break
            self.assertIsNotNone(response)
            self.assertEqual(response.kind, Kind.NAK)
            self.assertFalse(receiver.boot_selected)

    def test_mock_receiver_success_requires_commit_after_verified_ack(self):
        commit, image = self._valid_mock_image()
        frames = list(upload_frames(image, "b8:bb:11:82:b2:24", commit, 15, chunk_size=64))
        receiver = MockReceiver("b8:bb:11:82:b2:24", 4096, 15)
        for frame in frames:
            response = decode(receiver.receive(encode(frame)))
            self.assertEqual(response.kind, Kind.ACK)
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.VERIFIED)
        self.assertEqual(receiver.state, "verified")
        self.assertFalse(receiver.boot_selected)
        commit_frame = Frame(Kind.COMMIT, frames[-1].sequence + 1, 15, b"")
        response = decode(receiver.receive(encode(commit_frame)))
        self.assertEqual(ACK.unpack(response.payload)[1], MockReceiver.COMMIT_SELECTED)
        self.assertEqual(receiver.state, "restart-ready")
        self.assertTrue(receiver.boot_selected)
        self.assertEqual(bytes(receiver.staged), image)

    def test_verified_state_allows_human_confirmation_but_times_out_safely(self):
        commit, image = self._valid_mock_image()
        frames = list(upload_frames(image, "b8:bb:11:82:b2:24", commit, 18, chunk_size=64))
        receiver = MockReceiver("b8:bb:11:82:b2:24", 4096, 18)
        for frame in frames:
            self.assertEqual(decode(receiver.receive(encode(frame))).kind, Kind.ACK)
        self.assertEqual(receiver.state, "verified")
        self.assertFalse(receiver.poll_timeout(receiver.last_activity_ms + VERIFIED_CONFIRMATION_TIMEOUT_MS))
        self.assertTrue(receiver.poll_timeout(receiver.last_activity_ms + VERIFIED_CONFIRMATION_TIMEOUT_MS + 1))
        self.assertEqual(receiver.state, "error")
        self.assertEqual(receiver.staged, b"")
        self.assertFalse(receiver.boot_selected)


class TargetRuntimeContractTests(unittest.TestCase):
    def test_receiver_hello_gets_full_commit_not_marker_prefix(self):
        main_cpp = (ROOT / "src/platform/esp32/main.cpp").read_text(encoding="utf-8")
        pio_hook = (ROOT / "tools/pio_version.py").read_text(encoding="utf-8")
        receiver = (ROOT / "src/platform/esp32/serial_ota.cpp").read_text(encoding="utf-8")
        self.assertIn("VISIONS_SOURCE_COMMIT,VISIONS_SOURCE_TREE_SHA256", main_cpp)
        self.assertNotIn('begin(Serial,"ESP32-2432S028R",VISIONS_SOURCE_SHA', main_cpp)
        self.assertIn('("VISIONS_SOURCE_COMMIT"', pio_hook)
        self.assertIn('["git", "-C", str(project), "rev-parse", "HEAD"]', pio_hook)
        self.assertIn("std::strlen(text) != 40", receiver)

if __name__ == "__main__":
    unittest.main()
