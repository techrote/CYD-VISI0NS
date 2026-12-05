from pathlib import Path
import importlib.util
import json
from PIL import Image

here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("solar_flux_voxel", here / "render.py")
mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
frames=[]
counts=[]
for preset in range(3):
    image, count = mod.render(0, preset)
    image.save(here / f"preset-{preset}.png", optimize=True)
    frames.append(image)
    counts.append(count)
sheet = Image.new("RGB", (320 * 3, 240), (0,0,0))
for preset, image in enumerate(frames): sheet.paste(image, (preset * 320, 0))
sheet.save(here / "preset-atlas.png", optimize=True)
(here / "work-counts-presets.json").write_text(json.dumps({
    "scope": "single-frame native host counts; not ESP32 cycle timing",
    "presets": counts,
    "common_bounds": {
        "native_pixels": 76800,
        "voxel_candidates": 4800,
        "filament_paths": 4,
        "front_pixel_test_worst_case": 76800 * 4,
        "estimated_target_state_bytes": 5232,
        "fps_target_interval_us": 50000,
        "read_only_silhouette_mask_bytes": (80 * 60 + 7) // 8,
        "read_only_scene_tables_bytes": 3673,
    },
}, indent=2) + "\n", encoding="utf-8")
print("wrote 3 native-resolution preset frames and a 960x240 comparison atlas")
