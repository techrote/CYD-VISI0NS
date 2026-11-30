#!/usr/bin/env python3
"""Exhaustively verify channel-separable LUTs for the current 1bpp operators.

This is a host-only exactness experiment. It does not model target cycle cost,
cache placement, concurrency, display transfer, or image quality.
"""

from __future__ import annotations

import hashlib
import json

import numpy as np


TINTS_565 = (0xF800, 0x07E0, 0x001F, 0xFFE0,
             0xF81F, 0x07FF, 0xFFFF, 0x8410)
CHANNELS = ((11, 31), (5, 63), (0, 31))  # (RGB565 shift, channel maximum)
WORD_COUNT = 1 << 16
PATTERN_COUNT = 1 << 8


def channel_tint(layer: int, channel: int) -> int:
    shift, maximum = CHANNELS[channel]
    return (TINTS_565[layer] >> shift) & maximum


def channel_op(value: np.ndarray, layer: int, channel: int) -> np.ndarray:
    """Apply one selected source operator to one RGB565 channel."""
    maximum = CHANNELS[channel][1]
    op = layer & 3
    if op == 0:  # RGB565 bitwise complement, confined to this channel.
        return maximum - value
    if op == 1:  # independent floor-halfshade
        return value >> 1
    if op == 2:  # floor-rounded 50% tint, channel space
        return (value + channel_tint(layer, channel)) >> 1
    if channel == 1:  # RGB565 green-channel XOR; other channels are unchanged.
        return maximum - value
    return value


def build_group_tables(first_layer: int, layer_count: int) -> tuple[np.ndarray, ...]:
    """Build [selection pattern, input channel value] uint8 tables."""
    patterns = 1 << layer_count
    result = []
    for channel, (_, maximum) in enumerate(CHANNELS):
        table = np.empty((patterns, maximum + 1), dtype=np.uint8)
        initial = np.arange(maximum + 1, dtype=np.uint8)
        for pattern in range(patterns):
            value = initial
            for bit in range(layer_count):
                if pattern & (1 << bit):
                    value = channel_op(value, first_layer + bit, channel)
            table[pattern] = value
        result.append(table)
    return tuple(result)


def build_eight_layer_tables() -> tuple[np.ndarray, ...]:
    return build_group_tables(0, 8)


def reference_rgb565(words: np.ndarray, pattern: int) -> np.ndarray:
    """Independent word-level model of applyMaskPlanesReference()."""
    pixel = words.copy()
    for layer in range(8):
        if not (pattern & (1 << layer)):
            continue
        operation = layer & 3
        if operation == 0:
            pixel ^= np.uint16(0xFFFF)
        elif operation == 1:
            red = ((pixel >> 11) & 31) >> 1
            green = ((pixel >> 5) & 63) >> 1
            blue = (pixel & 31) >> 1
            pixel = ((red << 11) | (green << 5) | blue).astype(np.uint16)
        elif operation == 2:
            tint = TINTS_565[layer]
            red = (((pixel >> 11) & 31) + ((tint >> 11) & 31)) >> 1
            green = (((pixel >> 5) & 63) + ((tint >> 5) & 63)) >> 1
            blue = ((pixel & 31) + (tint & 31)) >> 1
            pixel = ((red << 11) | (green << 5) | blue).astype(np.uint16)
        else:
            pixel ^= np.uint16(0x07E0)
    return pixel


def table_rgb565(words: np.ndarray, pattern: int,
                 tables: tuple[np.ndarray, ...]) -> np.ndarray:
    red = ((words >> 11) & 31).astype(np.uint8)
    green = ((words >> 5) & 63).astype(np.uint8)
    blue = (words & 31).astype(np.uint8)
    out_red = tables[0][pattern, red]
    out_green = tables[1][pattern, green]
    out_blue = tables[2][pattern, blue]
    return ((out_red.astype(np.uint16) << 11) |
            (out_green.astype(np.uint16) << 5) |
            out_blue.astype(np.uint16))


def grouped_rgb565(words: np.ndarray, pattern: int,
                   first: tuple[np.ndarray, ...],
                   second: tuple[np.ndarray, ...]) -> np.ndarray:
    red = ((words >> 11) & 31).astype(np.uint8)
    green = ((words >> 5) & 63).astype(np.uint8)
    blue = (words & 31).astype(np.uint8)

    red_mid = first[0][pattern & 15, red]
    green_mid = first[1][pattern & 15, green]
    blue_mid = first[2][pattern & 15, blue]
    red_out = second[0][(pattern >> 4) & 15, red_mid]
    green_out = second[1][(pattern >> 4) & 15, green_mid]
    blue_out = second[2][(pattern >> 4) & 15, blue_mid]
    return ((red_out.astype(np.uint16) << 11) |
            (green_out.astype(np.uint16) << 5) |
            blue_out.astype(np.uint16))


def table_bytes(tables: tuple[np.ndarray, ...]) -> bytes:
    # Serialization order is channel-major: red, green, blue, C row-major.
    return b"".join(table.tobytes(order="C") for table in tables)


def hand_checks() -> None:
    samples = np.array([0x0000, 0xFFFF, 0xF800, 0x07E0, 0x001F], dtype=np.uint16)
    cases = (
        (0x00, [0x0000, 0xFFFF, 0xF800, 0x07E0, 0x001F]),
        (0x01, [0xFFFF, 0x0000, 0x07FF, 0xF81F, 0xFFE0]),
        (0x02, [0x0000, 0x7BEF, 0x7800, 0x03E0, 0x000F]),
        (0x04, [0x000F, 0x7BFF, 0x780F, 0x03EF, 0x001F]),
        (0x08, [0x07E0, 0xF81F, 0xFFE0, 0x0000, 0x07FF]),
        (0x40, [0x7BEF, 0xFFFF, 0xFBEF, 0x7FEF, 0x7BFF]),
    )
    for pattern, expected in cases:
        got = reference_rgb565(samples, pattern)
        if got.tolist() != expected:
            raise AssertionError(
                f"hand vector mismatch pattern=0x{pattern:02x}: "
                f"{got.tolist()} != {expected}")


def main() -> None:
    hand_checks()
    words = np.arange(WORD_COUNT, dtype=np.uint16)

    four_low = build_group_tables(0, 4)
    four_high = build_group_tables(4, 4)
    eight = build_eight_layer_tables()

    grouped_matches = 0
    full_matches = 0
    total = 0
    for pattern in range(PATTERN_COUNT):
        expected = reference_rgb565(words, pattern)
        grouped = grouped_rgb565(words, pattern, four_low, four_high)
        full = table_rgb565(words, pattern, eight)
        if not np.array_equal(grouped, expected):
            mismatch = int(np.flatnonzero(grouped != expected)[0])
            raise AssertionError(
                f"grouped LUT mismatch pattern=0x{pattern:02x}, "
                f"RGB565=0x{mismatch:04x}, "
                f"got=0x{int(grouped[mismatch]):04x}, "
                f"expected=0x{int(expected[mismatch]):04x}")
        if not np.array_equal(full, expected):
            mismatch = int(np.flatnonzero(full != expected)[0])
            raise AssertionError(
                f"8-layer LUT mismatch pattern=0x{pattern:02x}, "
                f"RGB565=0x{mismatch:04x}, "
                f"got=0x{int(full[mismatch]):04x}, "
                f"expected=0x{int(expected[mismatch]):04x}")
        grouped_matches += WORD_COUNT
        full_matches += WORD_COUNT
        total += WORD_COUNT

    low_payload = len(table_bytes(four_low))
    high_payload = len(table_bytes(four_high))
    grouped_payload = low_payload + high_payload
    full_payload = len(table_bytes(eight))
    result = {
        "status": "PASS",
        "model": "ordered current applyMaskPlanesReference RGB565 operations",
        "selection_patterns": PATTERN_COUNT,
        "input_words_per_pattern": WORD_COUNT,
        "grouped_cases_checked": grouped_matches,
        "full_8_pattern_cases_checked": full_matches,
        "all_reference_outputs_checked": total,
        "tables": {
            "four_layer_group_bytes": low_payload,
            "two_four_layer_groups_bytes": grouped_payload,
            "two_group_sha256": hashlib.sha256(
                table_bytes(four_low) + table_bytes(four_high)).hexdigest(),
            "full_eight_layer_bytes": full_payload,
            "full_eight_layer_sha256": hashlib.sha256(
                table_bytes(eight)).hexdigest(),
        },
        "memory_note": "uint8 channel maps; hashes cover channel-major C-order bytes",
        "target_timings": "NOT RUN",
        "firmware_or_hardware_changes": "NONE",
    }
    print(json.dumps(result, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
