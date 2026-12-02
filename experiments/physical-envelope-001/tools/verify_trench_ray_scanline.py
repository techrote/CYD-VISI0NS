#!/usr/bin/env python3
"""Exhaustively check the trench scanline quotient/remainder ray stepper."""


def trunc_div(numerator, denominator):
    quotient = abs(numerator) // denominator
    return -quotient if numerator < 0 else quotient


def stepped_rays(x0, width, center, dy):
    rays = [None] * width
    step_whole, step_remainder = divmod(120, dy)
    right_start = max(x0, center)
    if right_start < x0 + width:
        numerator = (right_start - center) * 120
        ray_x, remainder = divmod(numerator, dy)
        for col in range(right_start - x0, width):
            rays[col] = ray_x
            ray_x += step_whole
            remainder += step_remainder
            if remainder >= dy:
                ray_x += 1
                remainder -= dy

    left_start = min(x0 + width - 1, center - 1)
    if left_start >= x0:
        numerator = (center - left_start) * 120
        ray_x = -(numerator // dy)
        remainder = numerator % dy
        for col in range(left_start - x0, -1, -1):
            rays[col] = ray_x
            ray_x -= step_whole
            remainder += step_remainder
            if remainder >= dy:
                ray_x -= 1
                remainder -= dy
    return rays


def verify_tile(x0, width, center, dy):
    actual = stepped_rays(x0, width, center, dy)
    expected = [trunc_div((x0 + col - center) * 120, dy)
                for col in range(width)]
    return actual == expected


def main():
    cases = 0
    for dy in range(3, 138):
        for center in range(136, 185):
            if not verify_tile(0, 320, center, dy):
                raise SystemExit(f"full-row mismatch: dy={dy}, center={center}")
            cases += 1
            starts = {0, 1, 67, 143, 319, center - 1, center, center + 1}
            widths = {1, 2, 7, 16, 64, 97, 143, 319, 320}
            for x0 in starts:
                for width in widths:
                    if x0 >= 0 and width > 0 and x0 + width <= 320:
                        if not verify_tile(x0, width, center, dy):
                            raise SystemExit(
                                f"crop mismatch: dy={dy}, center={center}, "
                                f"x0={x0}, width={width}")
                        cases += 1
    print(f"PASS: {cases} full-row and crop cases; all ray values match C++ truncating division")


if __name__ == "__main__":
    main()
