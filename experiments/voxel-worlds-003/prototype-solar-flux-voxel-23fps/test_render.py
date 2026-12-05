import importlib.util
from pathlib import Path

from PIL import ImageChops

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("solar_flux_voxel", HERE / "render.py")
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)

for preset in range(3):
    first, count = mod.render(0, preset)
    repeated, repeated_count = mod.render(0, preset)
    later, later_count = mod.render(9, preset)
    assert first.size == (320, 240), first.size
    assert first.mode == "RGB"
    assert first.tobytes() == repeated.tobytes(), f"preset {preset} is not deterministic"
    assert count == repeated_count
    assert later.size == (320, 240)
    assert first.getpixel((0, 0)) == (0, 0, 0)
    assert first.getpixel((319, 0)) == (0, 0, 0)
    assert first.getpixel((0, 239)) == (0, 0, 0)
    assert first.getpixel((319, 239)) == (0, 0, 0)
    assert all(first.getpixel((x, 0)) == (0, 0, 0) for x in range(320)), "star/noise pixels on top edge"
    assert all(first.getpixel((x, 239)) == (0, 0, 0) for x in range(320)), "unexpected bottom overlay"
    assert all(first.getpixel((x, y)) == (0, 0, 0) for y in range(220, 240) for x in range(320)), "content bounds extend below row 219"
    difference = ImageChops.difference(first, later)
    changed = sum(1 for pixel in difference.get_flattened_data() if pixel != (0, 0, 0))
    assert changed > 500, f"preset {preset} animation is too static: {changed} changed pixels"
    assert count["native_pixels"] == 76800
    assert count["voxel_candidates"] == 4800
    assert count["filament_paths"] == 4
    assert count["estimated_target_state_bytes"] == 5232
    assert count["fps_target_interval_us"] == 50000
    print(f"preset {preset}: deterministic, native 320x240, black empty field, {changed} changed pixels/9 frames, {count['voxel_cells_drawn']} voxels")

counts = [mod.render(0, p)[1] for p in range(3)]
den = mod.RADIUS_X**2 * mod.RADIUS_Y**2
for gy in range(mod.GRID_H):
    py = gy * mod.VOXEL + mod.VOXEL // 2
    dy = py - mod.CENTER_Y
    for gx in range(mod.GRID_W):
        px = gx * mod.VOXEL + mod.VOXEL // 2
        dx = px - mod.CENTER_X
        exact = (dx * dx * mod.RADIUS_Y**2 + dy * dy * mod.RADIUS_X**2) * 256 // den
        noise = int(mod.mix32(gx * 0x9E3779B1 ^ gy * 0x85EBCA77 ^ 0xC001D00D) & 3) - 1
        assert mod.INSIDE_MASK[gy][gx] == (exact <= 256 + noise)
for field in ("native_pixels", "voxel_candidates", "filament_paths", "front_pixel_test_worst_case", "estimated_target_state_bytes"):
    assert len({row[field] for row in counts}) == 1, f"preset changes worst-case work budget: {field}"
print("all presets preserve the same bounded geometry and filament work")
