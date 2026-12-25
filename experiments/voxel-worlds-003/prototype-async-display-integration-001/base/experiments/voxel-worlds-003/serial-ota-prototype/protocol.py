"""Host-side framing and mock protocol for the CYD serial OTA candidate.

This module only encodes and decodes bounded protocol frames. It never opens a
serial port and cannot flash hardware. The OTA receiver remains compile-gated
to the explicit experimental PlatformIO environment.
"""

from __future__ import annotations

from dataclasses import dataclass
from hashlib import sha256
import struct
import zlib
from collections.abc import Iterator

MAGIC = b"CYDO"
VERSION = 2
MAX_DATA = 1024
MAX_PAYLOAD = MAX_DATA + 4  # DATA payload begins with a 32-bit file offset.
HEADER = struct.Struct("<4sBBHII")
CRC = struct.Struct("<I")
START = struct.Struct("<6sI32s20sB32s")
HELLO = struct.Struct("<6s16s20sII32s")
DATA_OFFSET = struct.Struct("<I")
END = struct.Struct("<I32s")
ACK = struct.Struct("<IB")
MAX_FRAME = HEADER.size + MAX_PAYLOAD + CRC.size
# Firmware inactivity bounds. The longer verified-state window is needed for
# the human COMMIT prompt; all active image transfer states remain at 10 s.
INACTIVITY_TIMEOUT_MS = 10_000
VERIFIED_CONFIRMATION_TIMEOUT_MS = 120_000
DEFAULT_SOURCE_TREE_SHA256 = "0123456789abcdef" * 4


class Kind:
    START = 1
    DATA = 2
    END = 3
    ABORT = 4
    COMMIT = 5
    HELLO = 0x81
    ACK = 0x82
    NAK = 0x83


class ProtocolError(ValueError):
    pass


@dataclass(frozen=True)
class Frame:
    kind: int
    sequence: int
    session: int
    payload: bytes


def encode(frame: Frame) -> bytes:
    if not 0 <= frame.kind <= 255:
        raise ProtocolError("kind is outside the one-byte range")
    if not 0 <= frame.sequence <= 0xFFFFFFFF or not 0 <= frame.session <= 0xFFFFFFFF:
        raise ProtocolError("sequence and session must be uint32")
    if len(frame.payload) > MAX_PAYLOAD:
        raise ProtocolError("payload exceeds the bounded frame size")
    header = HEADER.pack(MAGIC, VERSION, frame.kind, len(frame.payload), frame.sequence, frame.session)
    body = header + frame.payload
    return body + CRC.pack(zlib.crc32(body) & 0xFFFFFFFF)


def decode(raw: bytes) -> Frame:
    if len(raw) < HEADER.size + CRC.size:
        raise ProtocolError("truncated frame")
    magic, version, kind, length, sequence, session = HEADER.unpack_from(raw)
    if magic != MAGIC:
        raise ProtocolError("bad frame magic")
    if version != VERSION:
        raise ProtocolError("unsupported protocol version")
    if length > MAX_PAYLOAD:
        raise ProtocolError("declared payload exceeds the bounded frame size")
    expected_size = HEADER.size + length + CRC.size
    if len(raw) != expected_size:
        raise ProtocolError("frame length does not match its header")
    expected_crc = CRC.unpack_from(raw, expected_size - CRC.size)[0]
    actual_crc = zlib.crc32(raw[:-CRC.size]) & 0xFFFFFFFF
    if actual_crc != expected_crc:
        raise ProtocolError("frame CRC mismatch")
    return Frame(kind, sequence, session, raw[HEADER.size:-CRC.size])


class Decoder:
    """Bounded streaming decoder with magic resynchronization and CRC checks."""

    def __init__(self) -> None:
        self._buffer = bytearray()
        self.crc_errors = 0
        self.malformed = 0

    def feed(self, chunk: bytes) -> list[Frame]:
        if len(chunk) > MAX_FRAME:
            raise ProtocolError("feed chunks must not exceed MAX_FRAME")
        frames: list[Frame] = []
        view = memoryview(chunk)
        cursor = 0
        while cursor < len(view):
            room = MAX_FRAME - len(self._buffer)
            if room <= 0:
                # A legal maximum-size frame must be complete at MAX_FRAME.
                self._buffer.clear()
                self.malformed += 1
                room = MAX_FRAME
            take = min(room, len(view) - cursor)
            self._buffer.extend(view[cursor:cursor + take])
            cursor += take
            self._parse(frames)
        self._parse(frames)
        return frames

    def _parse(self, frames: list[Frame]) -> None:
        while True:
            start = self._buffer.find(MAGIC)
            if start < 0:
                # Retain only the suffix that could begin a split magic token.
                keep = min(len(MAGIC) - 1, len(self._buffer))
                if keep:
                    del self._buffer[:-keep]
                else:
                    self._buffer.clear()
                return
            if start:
                del self._buffer[:start]
                self.malformed += 1
            if len(self._buffer) < HEADER.size:
                return
            try:
                magic, version, _kind, length, _sequence, _session = HEADER.unpack_from(self._buffer)
                if magic != MAGIC or version != VERSION or length > MAX_PAYLOAD:
                    raise ProtocolError("invalid frame header")
            except (struct.error, ProtocolError):
                del self._buffer[0]
                self.malformed += 1
                continue
            frame_size = HEADER.size + length + CRC.size
            if len(self._buffer) < frame_size:
                return
            raw = bytes(self._buffer[:frame_size])
            del self._buffer[:frame_size]
            try:
                frames.append(decode(raw))
            except ProtocolError as error:
                if "CRC" in str(error):
                    self.crc_errors += 1
                else:
                    self.malformed += 1


def upload_frames(image: bytes, target_mac: str, source_commit: str, session: int,
                  chunk_size: int = MAX_DATA,
                  source_tree_sha256: str = DEFAULT_SOURCE_TREE_SHA256,
                  source_dirty: bool = False) -> Iterator[Frame]:
    """Produce START, sequential DATA chunks and END for protocol review/tests."""
    if not image:
        raise ProtocolError("empty firmware image")
    if not 1 <= chunk_size <= MAX_DATA:
        raise ProtocolError("chunk size must be 1..1024 bytes")
    try:
        mac = bytes.fromhex(target_mac.replace(":", ""))
        commit = bytes.fromhex(source_commit)
        tree = bytes.fromhex(source_tree_sha256)
    except ValueError as error:
        raise ProtocolError("MAC, source commit or source-tree SHA is not hexadecimal") from error
    if len(mac) != 6:
        raise ProtocolError("target MAC must contain six bytes")
    if len(commit) != 20:
        raise ProtocolError("source commit must be a full 20-byte SHA")
    if len(tree) != 32:
        raise ProtocolError("source-tree SHA-256 must contain 32 bytes")
    if not isinstance(source_dirty, bool):
        raise ProtocolError("source dirty state must be boolean")
    digest = sha256(image).digest()
    sequence = 0
    yield Frame(Kind.START, sequence, session,
                START.pack(mac, len(image), digest, commit, int(source_dirty), tree))
    sequence += 1
    for offset in range(0, len(image), chunk_size):
        block = image[offset:offset + chunk_size]
        yield Frame(Kind.DATA, sequence, session, DATA_OFFSET.pack(offset) + block)
        sequence += 1
    yield Frame(Kind.END, sequence, session, END.pack(len(image), digest))


def encode_ack(sequence: int, status: int, session: int) -> bytes:
    if not 0 <= status <= 255:
        raise ProtocolError("ACK status is outside the one-byte range")
    return encode(Frame(Kind.ACK, sequence, session, ACK.pack(sequence, status)))
