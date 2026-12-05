#!/usr/bin/env python3
"""Build a reproducible native-frame FX atlas from retained CYD-VISI0NS evidence.

The atlas keeps source screenshots in their existing evidence packages and
links to them. Missing host previews are rendered only with the repository's
offline native checkers. Contact sheets are the only scaled images; family
pages embed every selected 320x240 frame at source resolution.

Run from the repository root:
    python tools/build_fx_atlas.py
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from typing import Any

from PIL import Image, ImageDraw, ImageFont, ImageOps


ROOT = Path(__file__).resolve().parents[1]
ATLAS = ROOT / "docs" / "fx-atlas"
WIDTH, HEIGHT = 320, 240
TICK = 17


def project_root() -> Path:
    """Locate the physical-envelope source package or the merged root tree."""
    candidates = [ROOT, ROOT / "experiments" / "physical-envelope-001"]
    for candidate in candidates:
        if (candidate / "src" / "retro_showcase_dispatch.cpp").exists():
            return candidate
    raise FileNotFoundError("Could not locate src/retro_showcase_dispatch.cpp")


PROJECT = project_root()
EVIDENCE = PROJECT / "evidence"
SRC = PROJECT / "src"
TOOLS = PROJECT / "tools"
ROOT_TOOLS = ROOT / "tools"


def rel(path: Path) -> str:
    return path.resolve().relative_to(ROOT.resolve()).as_posix()


def md_rel(from_file: Path, target: Path) -> str:
    return Path(os.path.relpath(target.resolve(), from_file.parent.resolve())).as_posix()


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def parse_ppm(path: Path) -> Image.Image:
    with Image.open(path) as image:
        return image.convert("RGB")


def ppm_to_png(source: Path, target: Path) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    image = parse_ppm(source)
    image.save(target, optimize=True)


def rgb565le_to_png(source: Path, target: Path, width: int = WIDTH, height: int = HEIGHT) -> None:
    raw = source.read_bytes()
    expected = width * height * 2
    if len(raw) != expected:
        raise ValueError(f"{source}: expected {expected} RGB565 bytes, found {len(raw)}")
    pixels = Image.new("RGB", (width, height))
    data = []
    for i in range(0, len(raw), 2):
        value = raw[i] | (raw[i + 1] << 8)
        r = (value >> 11) & 31
        g = (value >> 5) & 63
        b = value & 31
        data.append(((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)))
    pixels.putdata(data)
    target.parent.mkdir(parents=True, exist_ok=True)
    pixels.save(target, optimize=True)


def compiler() -> str:
    options = [
        shutil.which("clang++"),
        r"C:\Program Files\LLVM\bin\clang++.exe",
        shutil.which("g++"),
    ]
    for option in options:
        if option and (Path(option).exists() or shutil.which(option)):
            return str(option)
    raise FileNotFoundError("clang++ or g++ is required to render missing host previews")


def run(command: list[str], *, cwd: Path = ROOT, timeout: int = 600) -> str:
    result = subprocess.run(command, cwd=cwd, text=True, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, timeout=timeout)
    if result.returncode:
        raise RuntimeError("Command failed ({}):\n{}".format(
            result.returncode, " ".join(command) + "\n" + result.stdout[-12000:]))
    return result.stdout


def compile_cpp(output: Path, sources: list[Path], defines: list[str] | None = None,
                includes: list[Path] | None = None) -> str:
    command = [compiler(), "-std=c++17", "-O2", "-DNDEBUG"]
    for include in includes or []:
        command.extend(["-I", str(include)])
    command.extend(defines or [])
    command.extend(str(source) for source in sources)
    command.extend(["-o", str(output)])
    return run(command, timeout=600)


def make_host_compat(work: Path) -> Path:
    """Supply POSIX strings.h's one function needed by the Windows host compiler."""
    directory = work / "host-compat"
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "strings.h").write_text(r'''#pragma once
#include <cctype>
inline int strcasecmp(const char* a, const char* b) {
  while (*a && *b) { const int x=std::tolower(static_cast<unsigned char>(*a));
    const int y=std::tolower(static_cast<unsigned char>(*b)); if(x!=y)return x-y; ++a;++b; }
  return std::tolower(static_cast<unsigned char>(*a))-std::tolower(static_cast<unsigned char>(*b));
}
''', encoding="utf-8")
    return directory


def make_base_retro_previews(work: Path) -> dict[int, tuple[str, Path]]:
    """Render the 140-scene base catalog with its existing checker."""
    checker = TOOLS / "retro_catalog_check.cpp"
    if not checker.exists():
        checker = ROOT / "experiments" / "physical-envelope-001" / "tools" / "retro_catalog_check.cpp"
    if not checker.exists():
        return {}
    output = work / "retro-base-ppm"
    output.mkdir(parents=True, exist_ok=True)
    binary = work / "retro_catalog_check.exe"
    compile_cpp(binary, [checker, SRC / "retro_showcase_dispatch.cpp", SRC / "retro24_fields.cpp",
                        SRC / "retro24_masks.cpp", SRC / "retro30_pack.cpp", SRC / "retro18_pack.cpp",
                        SRC / "retro26_pack.cpp", SRC / "retro32_pack.cpp"],
                ["-DVLAB_RETRO_CATALOG=1"], [SRC])
    run([str(binary), str(output)], cwd=PROJECT, timeout=600)
    assets = ATLAS / "assets" / "retro"
    result: dict[int, tuple[str, Path]] = {}
    for ppm in sorted(output.glob("retro-*.ppm")):
        match = re.match(r"retro-(\d+)-(.+)\.ppm$", ppm.name)
        if not match:
            continue
        scene = int(match.group(1))
        name = match.group(2)
        png = assets / f"retro-{scene:03d}-{name}.png"
        ppm_to_png(ppm, png)
        result[scene] = (name, png)
    return result


def make_material_previews(work: Path) -> dict[str, Path]:
    """Render current material names; reuse retained gallery images where present."""
    gallery_tool = TOOLS / "material_gallery.cpp"
    required = [SRC / name for name in (
        "material_dispatch.cpp", "material_thermal.cpp", "material_vapour.cpp",
        "material_fluids.cpp", "material_wires.cpp", "material_signal.cpp",
        "material_nature.cpp", "material_caustics.cpp", "material_prismatic.cpp")]
    if not gallery_tool.exists() or not all(path.exists() for path in required):
        return {}
    output = work / "material-gallery"
    output.mkdir(parents=True, exist_ok=True)
    binary = work / "material_gallery.exe"
    compile_cpp(binary, [gallery_tool, *required], includes=[SRC])
    run([str(binary), str(output)], cwd=PROJECT, timeout=1200)
    generated: dict[str, Path] = {}
    for raw in output.glob("*-t017.rgb565le"):
        name = raw.name.removesuffix("-t017.rgb565le")
        png = ATLAS / "assets" / "materials" / f"{name}-frame17.png"
        rgb565le_to_png(raw, png)
        generated[name] = png
    portrait_source = work / "material_portrait_atlas.cpp"
    portrait_source.write_text(r'''#include "material_dispatch.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
int main(int argc,char**argv){if(argc!=2)return 2;std::vector<uint16_t> frame(240u*320u);
  const unsigned effects[]={vl::kMaterialSmoke,vl::kMaterialSteam};
  for(unsigned effect:effects){vl::prepareMaterialFx(17u,effect);
    for(int y=0;y<320;y+=16)vl::renderMaterialFxViewport(frame.data()+static_cast<size_t>(y)*240u,
      0,y,240,16,17u,effect,{240,320});
    const std::string name=std::string(argv[1])+"/"+vl::materialFxName(effect)+"-portrait.rgb565le";
    FILE*f=fopen(name.c_str(),"wb");if(!f)return 3;
    for(uint16_t p:frame){const uint8_t b[2]={static_cast<uint8_t>(p),static_cast<uint8_t>(p>>8)};
      if(fwrite(b,1,2,f)!=2){fclose(f);return 4;}}
    if(fclose(f)!=0)return 5;
  }return 0;}
''', encoding="utf-8")
    portrait_binary = work / "material_portrait_atlas.exe"
    compile_cpp(portrait_binary, [portrait_source, *required], includes=[SRC])
    run([str(portrait_binary), str(output)], cwd=PROJECT, timeout=1200)
    for name in ("smoke", "steam"):
        source = output / f"{name}-portrait.rgb565le"
        png = ATLAS / "assets" / "materials-portrait" / f"{name}-portrait.png"
        rgb565le_to_png(source, png, 240, 320)
        generated[f"{name}-portrait"] = png
        with Image.open(png) as image:
            flipped = ImageOps.flip(ImageOps.mirror(image))
            flip_path = ATLAS / "assets" / "materials-portrait" / f"{name}-portrait-flipped.png"
            flip_path.parent.mkdir(parents=True, exist_ok=True)
            flipped.save(flip_path, optimize=True)
            generated[f"{name}-portrait-flipped"] = flip_path
    return generated


def make_composite_previews(work: Path) -> dict[str, Path]:
    tool = TOOLS / "composite_check.cpp"
    if not tool.exists():
        return {}
    binary = work / "composite_check.exe"
    compile_cpp(binary, [tool, SRC / "composite_kernels.cpp"], includes=[SRC])
    ppm = work / "composite-contact.ppm"
    run([str(binary), "--preview", str(ppm)], cwd=PROJECT, timeout=600)
    image = parse_ppm(ppm)
    names = ["dual-field", "masked-field", "layered-four-layer", "binary-argb1555",
             "rgb222-coverage", "rgba2222-four", "rgb222-invert"]
    results: dict[str, Path] = {}
    for index, name in enumerate(names):
        col = index % 4
        row = index // 4
        crop = image.crop((col * WIDTH, row * HEIGHT, (col + 1) * WIDTH, (row + 1) * HEIGHT))
        target = ATLAS / "assets" / "composites" / f"{name}-frame17.png"
        target.parent.mkdir(parents=True, exist_ok=True)
        crop.save(target, optimize=True)
        results[name] = target
    return results


def make_mask_previews(work: Path) -> dict[int, Path]:
    """Render plasma plus the four supported one-bit modifier-plane counts."""
    harness = work / "mask_atlas.cpp"
    harness.write_text(r'''#include "lab_kernels.h"
#include "mask_kernels.h"
#include <array>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
static bool ppm(const std::string& p,const std::vector<uint16_t>& a){
  std::ofstream o(p,std::ios::binary); if(!o)return false;
  o<<"P6\n320 240\n255\n";
  for(uint16_t q:a){ unsigned r=(q>>11)&31,g=(q>>5)&63,b=q&31;
    char c[3]={char((r<<3)|(r>>2)),char((g<<2)|(g>>4)),char((b<<3)|(b>>2))}; o.write(c,3); }
  return bool(o);
}
int main(int argc,char**argv){if(argc!=2)return 2; std::vector<uint16_t>b(320*240),d(b.size());
  vl::renderDirectMath(b.data(),0,0,320,240,17);
  for(int layers: {1,2,4,8}){
    std::array<std::vector<uint8_t>,8> storage; std::array<uint8_t*,8> p{};
    std::array<const uint8_t*,8> cp{};
    for(int i=0;i<layers;++i){storage[i].resize(vl::kMaskFrameBytes);p[i]=storage[i].data();cp[i]=p[i];}
    vl::fillMaskPlanes(p.data(),layers,17);
    vl::applyMaskPlanesReference(b.data(),d.data(),cp.data(),0,b.size(),layers);
    if(!ppm(std::string(argv[1])+"/mask-"+std::to_string(layers)+".ppm",d))return 3;
  } return 0; }
''', encoding="utf-8")
    binary = work / "mask_atlas.exe"
    compat = make_host_compat(work)
    compile_cpp(binary, [harness, SRC / "lab_kernels.cpp", SRC / "life_bits.cpp", SRC / "mask_kernels.cpp"],
                ["-DVLAB_HOST=1"], [compat, SRC])
    run([str(binary), str(work)], cwd=PROJECT)
    results: dict[int, Path] = {}
    for layers in (1, 2, 4, 8):
        target = ATLAS / "assets" / "masks" / f"mask-{layers}-frame17.png"
        ppm_to_png(work / f"mask-{layers}.ppm", target)
        results[layers] = target
    return results


def make_lab_previews(work: Path) -> dict[str, Path]:
    """Render the original plasma/interference/Life/feedback demonstration scenes."""
    harness = work / "lab_atlas.cpp"
    harness.write_text(r'''#include "lab_kernels.h"
#include <cstdint>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
static bool ppm(const std::string&p,const std::vector<uint16_t>&a){
  std::ofstream o(p,std::ios::binary);if(!o)return false;o<<"P6\n320 240\n255\n";
  for(uint16_t q:a){unsigned r=(q>>11)&31,g=(q>>5)&63,b=q&31;char c[3]={char((r<<3)|(r>>2)),char((g<<2)|(g>>4)),char((b<<3)|(b>>2))};o.write(c,3);}return bool(o);}
int main(int argc,char**argv){if(argc!=2)return 2;vl::initTables();std::vector<uint16_t>p(320*240);vl::DemoState s{};
  for(auto item:{std::pair<const char*,vl::Scene>("plasma",vl::Scene::Plasma),{"interference",vl::Scene::Interference},{"life",vl::Scene::Cellular},{"feedback",vl::Scene::Feedback}}){
    if(item.second==vl::Scene::Cellular||item.second==vl::Scene::Feedback){if(!vl::allocateDemoState(&s,item.second))return 3;vl::resetDemoState(&s,0x1234u);for(int i=0;i<17;++i)vl::advanceDemoState(&s,item.second);}
    vl::renderRgb565(p.data(),0,0,320,240,item.second,&s,17);if(!ppm(std::string(argv[1])+"/lab-"+item.first+".ppm",p))return 4;vl::releaseDemoState(&s);
  }return 0;}
''', encoding="utf-8")
    binary = work / "lab_atlas.exe"
    compat = make_host_compat(work)
    compile_cpp(binary, [harness, SRC / "lab_kernels.cpp", SRC / "life_bits.cpp"],
                ["-DVLAB_HOST=1"], [compat, SRC])
    run([str(binary), str(work)], cwd=PROJECT)
    names = {"plasma": "plasma", "interference": "interference", "life": "cellular-life", "feedback": "feedback"}
    results: dict[str, Path] = {}
    for name, label in names.items():
        target = ATLAS / "assets" / "lab" / f"{label}-frame17.png"
        ppm_to_png(work / f"lab-{name}.ppm", target)
        results[label] = target
    return results


def make_flight_previews(work: Path) -> dict[str, Path]:
    """Render the independent DeltaV-style world and cockpit scenes."""
    trench = SRC / "material_trench.cpp"
    cockpit = SRC / "material_cockpit.cpp"
    if not trench.exists() or not cockpit.exists():
        return {}
    harness = work / "flight_atlas.cpp"
    harness.write_text(r'''#include "material_trench.h"
#include "material_cockpit.h"
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
static bool ppm(const std::string&p,const std::vector<uint16_t>&a){
  std::ofstream o(p,std::ios::binary);if(!o)return false;o<<"P6\n320 240\n255\n";
  for(uint16_t q:a){unsigned r=(q>>11)&31,g=(q>>5)&63,b=q&31;char c[3]={char((r<<3)|(r>>2)),char((g<<2)|(g>>4)),char((b<<3)|(b>>2))};o.write(c,3);}return bool(o);}
int main(int argc,char**argv){if(argc!=2)return 2;std::vector<uint16_t>p(320*240);
  vl::renderTrenchFlight(p.data(),0,0,320,240,17u);if(!ppm(std::string(argv[1])+"/deltav-world.ppm",p))return 3;
  vl::renderCockpitScene(p.data(),0,0,320,240,17u);if(!ppm(std::string(argv[1])+"/deltav-cockpit.ppm",p))return 4;return 0;}
''', encoding="utf-8")
    binary = work / "flight_atlas.exe"
    compile_cpp(binary, [harness, trench, cockpit], includes=[SRC])
    run([str(binary), str(work)], cwd=PROJECT)
    results: dict[str, Path] = {}
    for label, scene in (("DeltaV world", "deltav-world"), ("Cockpit", "deltav-cockpit")):
        target = ATLAS / "assets" / "game-scenes" / f"{scene}-frame17.png"
        ppm_to_png(work / f"{scene}.ppm", target)
        results[label] = target
    return results


def save_palette_png(source: Path, target: Path) -> dict[str, Any]:
    """Losslessly save low-colour RGB565 frames as indexed PNG when possible."""
    image = parse_ppm(source)
    image_bytes = image.tobytes()
    indexed = image.quantize(colors=256, method=Image.Quantize.FASTOCTREE,
                             dither=Image.Dither.NONE)
    if indexed.convert("RGB").tobytes() != image_bytes:
        indexed.close()
        indexed = image
        encoding = "RGB PNG (palette exceeded exact 8-bit indexed representation)"
    else:
        image.close()
        encoding = "lossless indexed PNG"
    target.parent.mkdir(parents=True, exist_ok=True)
    indexed.save(target, optimize=True)
    with Image.open(target) as saved:
        if saved.convert("RGB").tobytes() != image_bytes:
            raise ValueError(f"PNG round-trip changed pixels: {target}")
        distinct = len(saved.getcolors(maxcolors=257) or [])
        mode = saved.mode
    indexed.close()
    return {"encoding": encoding, "mode": mode, "distinct_colours": distinct,
            "png_bytes": target.stat().st_size}


def make_artist_pack_previews(work: Path, limit_per_pack: int | None = None) -> list[dict[str, Any]]:
    """Render all artist-pack catalogs at native resolution and retain compact lossless PNGs."""
    artist_src = ROOT / "experiments" / "artist-packs-001" / "src"
    headers = [artist_src / f"retro{fps}_art_pack.h" for fps in (29, 30, 31)]
    sources = [artist_src / f"retro{fps}_art_pack.cpp" for fps in (29, 30, 31)]
    holo_header = artist_src / "material_holocraft.h"
    holo_source = artist_src / "material_holocraft.cpp"
    if not all(path.exists() for path in [*headers, *sources, holo_header, holo_source]):
        return []
    build_started = time.perf_counter()
    input_sources = [*headers, *sources, holo_header, holo_source]
    output = work / "artist-pack-ppm"
    output.mkdir(parents=True, exist_ok=True)
    harness = work / "artist_pack_atlas.cpp"
    harness.write_text(r'''#include "retro29_art_pack.h"
#include "retro30_art_pack.h"
#include "retro31_art_pack.h"
#include "material_holocraft.h"
#include <cstdint>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
using Render = void (*)(uint16_t*,int,int,int,int,uint32_t,unsigned);
using Name = const char* (*)(unsigned);
using Count = unsigned (*)();
using Fps = uint8_t (*)(unsigned);
static bool ppm(const std::string& path,const std::vector<uint16_t>& pixels){
  std::ofstream out(path,std::ios::binary); if(!out)return false;
  out<<"P6\n320 240\n255\n";
  for(uint16_t p:pixels){const unsigned r=(p>>11)&31U,g=(p>>5)&63U,b=p&31U;
    const char rgb[3]={char((r<<3)|(r>>2)),char((g<<2)|(g>>4)),char((b<<3)|(b>>2))};
    out.write(rgb,3);} return bool(out);
}
struct Pack{unsigned fps;Render render;Name name;Count count;Fps target;};
int main(int argc,char**argv){if(argc!=3)return 2;
  const Pack packs[]={{29,vl::renderRetro29ArtPack,vl::retro29ArtPackName,vl::retro29ArtPackCount,vl::retro29ArtPackTargetFps},
                      {30,vl::renderRetro30ArtPack,vl::retro30ArtPackName,vl::retro30ArtPackCount,vl::retro30ArtPackTargetFps},
                      {31,vl::renderRetro31ArtPack,vl::retro31ArtPackName,vl::retro31ArtPackCount,vl::retro31ArtPackTargetFps}};
  const unsigned limit=static_cast<unsigned>(std::stoul(argv[2]));
  std::ofstream metadata(std::string(argv[1])+"/artist.tsv"); if(!metadata)return 3;
  std::vector<uint16_t> frame(320U*240U);
  for(const Pack&p:packs){if(p.count()!=512U)return 4;const unsigned count=limit?std::min(limit,p.count()):p.count();
    for(unsigned i=0;i<count;++i){p.render(frame.data(),0,0,320,240,17U,i);
      char file[48];std::snprintf(file,sizeof(file),"retro%u-%03u.ppm",p.fps,i);
      if(!ppm(std::string(argv[1])+"/"+file,frame))return 5;
      metadata<<p.fps<<'\t'<<i<<'\t'<<p.name(i)<<'\t'<<unsigned(p.target(i))<<'\n';
    }}
  vl::renderHoloCraft(frame.data(),0,0,320,240,17U);
  if(!ppm(std::string(argv[1])+"/holocraft-ship.ppm",frame))return 6;
  vl::renderHoloCraftRunFrame(frame.data(),0,0,320,240,17U,128U,0);
  if(!ppm(std::string(argv[1])+"/holocraft-run-frame.ppm",frame))return 7;
  return 0;
}
''', encoding="utf-8")
    binary = work / "artist_pack_atlas.exe"
    compile_started = time.perf_counter()
    compile_cpp(binary, [harness, *sources, holo_source], includes=[artist_src])
    compile_seconds = time.perf_counter() - compile_started
    render_started = time.perf_counter()
    run([str(binary), str(output), str(limit_per_pack or 0)], cwd=ROOT, timeout=1800)
    render_seconds = time.perf_counter() - render_started
    metadata: dict[tuple[int, int], tuple[str, int]] = {}
    with (output / "artist.tsv").open("r", encoding="utf-8") as rows:
        for line in rows:
            fps, index, name, target_fps = line.rstrip("\n").split("\t", 3)
            metadata[(int(fps), int(index))] = (name, int(target_fps))
    results: list[dict[str, Any]] = []
    for (fps, index), (name, target_fps) in sorted(metadata.items()):
        slug = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-") or f"scene-{index:03d}"
        source = output / f"retro{fps}-{index:03d}.ppm"
        target = ATLAS / "assets" / "artist-packs" / f"retro{fps}" / f"retro{fps}-{index:03d}-{slug}.png"
        encoded = save_palette_png(source, target)
        results.append({"id": index, "name": name, "pack_fps": fps,
                        "target_fps": target_fps, "image": target,
                        "provenance": "Native-resolution host render from the recovered artist-pack renderer; target FPS is an unqualified design goal",
                        "evidence": sources[(fps - 29)], "tick": TICK,
                        "params": {"local_scene": index, "tick": TICK},
                        "metadata": {**encoded, "qualification": "design target only; no performance measurement or physical LCD qualification"}})
        source.unlink()
    if len(metadata) != 3 * (limit_per_pack if limit_per_pack is not None else 512):
        raise ValueError(f"Artist pack enumeration mismatch: rendered {len(metadata)} entries")
    for name in ("holocraft-ship", "holocraft-run-frame"):
        source = output / f"{name}.ppm"
        target = ATLAS / "assets" / "holocraft" / f"{name}-frame17.png"
        encoded = save_palette_png(source, target)
        index = 0 if name == "holocraft-ship" else 1
        results.append({"id": index, "name": name.replace("-", " ").title(), "image": target,
                        "provenance": "Native-resolution offline host render from the HoloCraft implementation; not a physical capture",
                        "evidence": holo_source, "tick": TICK,
                        "params": {"tick": TICK} if index == 0 else {"tick": TICK, "progress": 128, "pilot_offset": 0},
                        "metadata": encoded})
        source.unlink()
    source_hashes = {rel(path): sha256(path) for path in input_sources}
    build_record = {"compiler": compiler(), "compiler_version": run([compiler(), "--version"], cwd=ROOT).splitlines()[0],
                    "renderer_executable_sha256": sha256(binary),
                    "renderer_harness_sha256": sha256(harness), "input_source_sha256": source_hashes,
                    "atlas_builder_sha256": sha256(Path(__file__).resolve()),
                    "input_scene_count": len(metadata), "output_frame_count": len(results),
                    "render_count": len(metadata) + 2, "compile_seconds": round(compile_seconds, 3),
                    "render_seconds": round(render_seconds, 3),
                    "total_seconds": round(time.perf_counter() - build_started, 3),
                    "retained_png_bytes": sum(item.get("metadata", {}).get("png_bytes", 0) for item in results),
                    "qualification": "Renderer previews at tick 17; target FPS classes are design goals, not measured results."}
    manifest_path = ATLAS / "assets" / "artist-packs" / "manifest.json"
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    manifest = []
    for item in results:
        manifest.append({"id": item["id"], "name": item["name"], "image": rel(item["image"]),
                         "pack_fps": item.get("pack_fps"), "target_fps": item.get("target_fps"),
                         "provenance": item["provenance"], "evidence": rel(item["evidence"]),
                         "tick": item.get("tick"), "params": item.get("params"),
                         "metadata": item.get("metadata", {})})
    manifest_path.write_text(json.dumps({"schema": "cyd-visions-artist-previews-v1",
                                         "renderer_tick": TICK,
                                         "qualification": "artist-pack FPS values are design targets, not measurements",
                                         "rendered_count": len(metadata), "build": build_record, "items": manifest},
                                        indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return results


def load_artist_pack_previews() -> list[dict[str, Any]]:
    manifest = ATLAS / "assets" / "artist-packs" / "manifest.json"
    if not manifest.exists():
        return []
    data = load_json(manifest)
    result = []
    for item in data.get("items", []):
        image = ROOT / item["image"]
        evidence = ROOT / item["evidence"]
        if not image.exists():
            continue
        result.append({**item, "image": image, "evidence": evidence})
    return result


def refresh_artist_pack_builder_hash() -> None:
    """Tie the generated render receipt to the current atlas builder source."""
    manifest = ATLAS / "assets" / "artist-packs" / "manifest.json"
    if not manifest.exists():
        return
    data = load_json(manifest)
    build = data.get("build")
    if not isinstance(build, dict):
        return
    build["atlas_builder_sha256"] = sha256(Path(__file__).resolve())
    manifest.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def artist_pack_batch_pages(name: str, title: str, items: list[dict[str, Any]],
                            sheets: list[Path]) -> tuple[Path, list[Path]]:
    """Write one pack index and compact pages of 64 native-size effect captures."""
    directory = ATLAS / "families" / name
    directory.mkdir(parents=True, exist_ok=True)
    index = ATLAS / "families" / f"{name}.md"
    batches: list[Path] = []
    lines = [f"# {title}", "", f"**Coverage:** {len(items)} native-resolution host previews.", "",
             "The nominal FPS in these pack names is an artist target only. This atlas renders one deterministic frame at tick 17; it does not measure or claim that frame rate on the CYD. Every detail page shows original 320×240 output; contact sheets are scaled, lossy WebP quality 90.", "",
             "## Contact sheets", ""]
    for sheet in sheets:
        lines.extend([f"![{title} contact sheet]({md_rel(index, sheet)})", ""])
    lines.extend(["## Native-resolution frame pages", ""])
    for start in range(0, len(items), 64):
        batch = items[start:start + 64]
        path = directory / f"frames-{start:03d}-{start + len(batch) - 1:03d}.md"
        batches.append(path)
        lines.append(f"- [{batch[0]['id']:03d}–{batch[-1]['id']:03d}]({md_rel(index, path)})")
        detail = [f"# {title}: frames {batch[0]['id']:03d}–{batch[-1]['id']:03d}", "",
                  "All captures below are native 320×240 host-rendered RGB565 output. The target FPS remains an unqualified design target.", ""]
        for item in batch:
            detail.extend([f"## {item['id']:03d} · {item['name']}", "",
                           f"![{item['name']}]({md_rel(path, item['image'])})", "",
                           f"- Target class: `{item['target_fps']} fps` (artist target, not qualified).",
                           f"- Tick: `{item['tick']}`; source: {markdown_link(item['evidence'], path, rel(item['evidence']))}.",
                           f"- PNG encoding: `{item.get('metadata', {}).get('encoding', 'lossless')}`, `{item.get('metadata', {}).get('distinct_colours', 'unknown')}` colours.", ""])
        path.write_text("\n".join(detail), encoding="utf-8")
    index.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return index, batches


def make_foundation_gallery(executable: Path | None) -> dict[str, Any]:
    """Use the existing native gallery builder when a verified local executable is supplied."""
    output = ATLAS / "assets" / "foundation-gallery"
    manifest_path = output / "manifest.json"
    if executable is not None:
        gallery_tool = ROOT_TOOLS / "gallery.py"
        if not gallery_tool.exists():
            raise FileNotFoundError(f"Foundation gallery tool not found: {gallery_tool}")
        output.mkdir(parents=True, exist_ok=True)
        run([sys.executable, str(gallery_tool), "--exe", str(executable.resolve()), "--out", str(output),
             "--steps", "240", "--no-animation"], cwd=ROOT, timeout=3600)
    if not manifest_path.exists():
        return {}
    manifest = load_json(manifest_path)
    scene_by_id = {scene["id"]: scene for scene in manifest.get("scenes", [])}
    result = []
    for receipt in manifest.get("frames", []):
        scene_id = receipt.get("scene")
        if scene_id not in scene_by_id:
            continue
        scene = scene_by_id[scene_id]
        preset_index = int(receipt.get("preset", 0))
        presets = scene.get("presets", [])
        preset_name = presets[preset_index] if preset_index < len(presets) else str(preset_index)
        image = output / receipt.get("file", "")
        if image.exists():
            result.append({"id": len(result), "name": f"{scene.get('name', scene_id)} — {preset_name}",
                           "image": image, "provenance": "Native-host rendering from the retained foundation renderer; physical qualification pending",
                           "evidence": manifest_path, "tick": receipt.get("frames"),
                           "scene_id": scene_id, "preset": preset_index, "preset_name": preset_name,
                           "metadata": receipt})
    return {"manifest": manifest_path, "items": result, "scenes": manifest.get("scenes", []),
            "source": manifest.get("source"), "source_dirty": manifest.get("source_dirty")}


def image_dimensions(path: Path) -> tuple[int, int]:
    with Image.open(path) as image:
        return image.size


def load_json(path: Path) -> dict[str, Any]:
    return json.loads(path.read_text(encoding="utf-8"))


def markdown_link(path: Path, from_file: Path, label: str) -> str:
    if not path.exists():
        return f"{label} (missing: `{rel(path)}`)"
    return f"[{label}]({md_rel(from_file, path)})"


def capture_kind(item: dict[str, Any]) -> str:
    """Return a small explicit provenance enum, recognizing only known positive receipts."""
    explicit = item.get("capture_kind")
    if explicit in ("lcd-gram", "host"):
        return explicit
    provenance = str(item.get("provenance", ""))
    if provenance in ("LCD controller GRAM readback; not a camera photograph",
                      "Retained physical LCD GRAM capture (index manifest)"):
        return "lcd-gram"
    return "host"


def collect_retro(base_previews: dict[int, tuple[str, Path]]) -> list[dict[str, Any]]:
    family: list[dict[str, Any]] = []
    for scene, (name, image) in sorted(base_previews.items()):
        target = (24 if scene < 16 else 30 if scene < 32 else 18 if scene < 68 else
                  26 if scene < 104 else 32 if scene < 140 else
                  30 if scene < 164 else 16 if scene < 188 else 32)
        family.append({"id": scene, "name": name, "target_fps": target, "image": image,
                       "provenance": "Offline host RGB565 renderer output (retro catalog checker)",
                       "evidence": TOOLS / "retro_catalog_check.cpp", "tick": TICK})
    preview_dirs = [EVIDENCE / "retro-hq-candidate-001" / "previews",
                    EVIDENCE / "retro-hq-candidate-002" / "previews"]
    for directory in preview_dirs:
        if not directory.exists():
            continue
        for image in directory.glob("retro-*.png"):
            match = re.match(r"retro-(\d+)-(.+)\.png$", image.name)
            if not match:
                continue
            scene = int(match.group(1))
            if scene < 140 or scene >= 212:
                continue
            if any(item["id"] == scene for item in family):
                continue
            target = 30 if scene < 164 else 16 if scene < 188 else 32
            family.append({"id": scene, "name": match.group(2), "target_fps": target,
                           "image": image, "provenance": "Offline host preview from retained HQ candidate",
                           "evidence": directory.parent / "build-manifest.json", "tick": TICK})
    family = sorted(family, key=lambda item: item["id"])
    # Promote a screenshot to the primary view only when its sidecar explicitly says LCD GRAM.
    for sidecar in EVIDENCE.rglob("*.json"):
        try:
            metadata = load_json(sidecar)
        except Exception:
            continue
        if not isinstance(metadata, dict):
            continue
        context = metadata.get("context", {})
        if not isinstance(context, dict):
            context = {}
        classification = str(metadata.get("classification", ""))
        if "LCD" not in classification and context.get("source") != "lcd-gram":
            continue
        try:
            frame = int(metadata.get("frame", context.get("frame", TICK)))
        except (TypeError, ValueError):
            frame = TICK
        if frame != TICK:
            continue
        shot_name = str(metadata.get("scene") or metadata.get("name") or context.get("scene") or sidecar.stem).lower()
        image_name = metadata.get("png")
        screenshot = sidecar.parent / image_name if image_name else sidecar.with_suffix(".png")
        if not screenshot.exists() or image_dimensions(screenshot) != (WIDTH, HEIGHT):
            continue
        for item in family:
            scene_name = str(item["name"]).lower()
            if shot_name == scene_name or shot_name in scene_name or scene_name in shot_name:
                item["alternate"] = item["image"]
                item["image"] = screenshot
                item["provenance"] = "LCD controller GRAM readback; not a camera photograph"
                item["evidence"] = sidecar
                item["metadata"] = metadata
                break
    return family


def sidecar_provenance(image: Path) -> tuple[str, Path | None, dict[str, Any]]:
    sidecar = image.with_suffix(".json")
    if sidecar.exists():
        data = load_json(sidecar)
        classification = str(data.get("classification", ""))
        context = data.get("context", {})
        if "LCD" in classification or context.get("source") == "lcd-gram":
            return "LCD controller GRAM readback; not a camera photograph", sidecar, data
        return classification or "Host rendering (sidecar retained)", sidecar, data
    return "Host preview; no physical capture claim", None, {}


def collect_richer() -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    lineup = EVIDENCE / "richer-effects-004" / "lineup-host"
    manifest_path = lineup / "frames-manifest.json"
    scenes: list[dict[str, Any]] = []
    if manifest_path.exists():
        data = load_json(manifest_path)
        entries = data.get("frames", [])
        for entry in entries:
            ident = int(entry.get("id", entry.get("scene_id", -1)))
            if ident not in list(range(36)) + list(range(108, 114)):
                continue
            name = str(entry.get("name", f"scene-{ident}"))
            candidates = [lineup / f"id{ident:03d}-{name}-frame17.png",
                          lineup / f"id{ident:03d}-{name}-frame17.png"]
            image = next((p for p in candidates if p.exists()), None)
            if image is None:
                match = next(iter(lineup.glob(f"id{ident:03d}-*-frame17.png")), None)
                image = match
            if image is None:
                continue
            physical = (EVIDENCE / ("richer-effects-002/physical-new600-snapshots-001/snapshots"
                                    if ident < 36 else
                                    "richer-effects-004/physical-derivatives-600-001/snapshots") /
                        f"scene-{ident}-kernel-2-tick-17.png")
            chosen = physical if physical.exists() else image
            provenance, sidecar, metadata = sidecar_provenance(chosen)
            scenes.append({"id": ident, "name": name, "image": chosen,
                           "host_image": image, "provenance": provenance if chosen == physical else "Offline host renderer; paired physical capture exists only when noted",
                           "evidence": sidecar or image.parent / "frames-manifest.json", "tick": TICK,
                           "alternate": image if chosen == physical else None})
    base = sorted([item for item in scenes if item["id"] < 36], key=lambda item: item["id"])
    derivatives = sorted([item for item in scenes if item["id"] >= 108], key=lambda item: item["id"])
    return base, derivatives


def collect_materials(generated: dict[str, Path]) -> list[dict[str, Any]]:
    index_path = EVIDENCE / "material-gallery-002" / "index.json"
    retained = EVIDENCE / "material-gallery-002"
    names: list[str] = []
    if index_path.exists():
        data = load_json(index_path)
        names = list(data.get("effects", {}).keys())
    # The current source registry is authoritative when the physical package is stale.
    dispatch = SRC / "material_dispatch.cpp"
    if dispatch.exists():
        text = dispatch.read_text(encoding="utf-8", errors="replace")
        found = re.search(r"names\[kMaterialFxCount\]\s*=\s*\{([^}]+)\}", text, re.S)
        if found:
            names = re.findall(r'"([^"]+)"', found.group(1))
    result = []
    for index, name in enumerate(names):
        retained_png = retained / f"{name}-frame17.png"
        generated_png = generated.get(name) or (ATLAS / "assets" / "materials" / f"{name}-frame17.png")
        image = retained_png if retained_png.exists() else generated_png
        if image is None or not image.exists():
            continue
        result.append({"id": index, "name": name, "image": image,
                       "provenance": "Native host RGB565 output; appearance preview only, not physical evidence",
                       "evidence": index_path if index_path.exists() else SRC / "material_dispatch.cpp",
                       "tick": TICK})
    return result


def collect_portrait_vapours(generated: dict[str, Path]) -> list[dict[str, Any]]:
    result = []
    for effect in ("smoke", "steam"):
        for flipped in (False, True):
            suffix = "-portrait-flipped" if flipped else "-portrait"
            name = effect + suffix
            image = generated.get(name) or (ATLAS / "assets" / "materials-portrait" / f"{name}.png")
            if image.exists() and image_dimensions(image) == (240, 320):
                result.append({"id": len(result), "name": f"{effect} / portrait" + (" / 180° flip" if flipped else ""),
                               "image": image,
                               "provenance": "Offline host RGB565 output from native 240x320 portrait renderer; not LCD capture",
                               "evidence": SRC / "material_dispatch.cpp", "tick": TICK,
                               "native_size": [240, 320],
                               "params": {"effect": effect, "orientation": "portrait", "flip_180": flipped}})
    return result


def collect_composites(generated: dict[str, Path]) -> list[dict[str, Any]]:
    names = ["dual-field", "masked-field", "layered-four-layer", "binary-argb1555",
             "rgb222-coverage", "rgba2222-four", "rgb222-invert"]
    result = []
    for index, name in enumerate(names):
        image = generated.get(name) or (ATLAS / "assets" / "composites" / f"{name}-frame17.png")
        if image and image.exists():
            result.append({"id": index, "name": name, "image": image,
                           "provenance": "Offline host renderer output from composite_check --preview",
                           "evidence": TOOLS / "composite_check.cpp", "tick": TICK})
    return result


def collect_masks(generated: dict[int, Path]) -> list[dict[str, Any]]:
    result = []
    for layers in (1, 2, 4, 8):
        image = generated.get(layers) or (ATLAS / "assets" / "masks" / f"mask-{layers}-frame17.png")
        if not image.exists():
            continue
        result.append({"id": layers, "name": f"{layers}-layer-mask", "image": image,
             "provenance": "Offline host rendering: plasma base plus packed 1bpp mask planes",
             "evidence": SRC / "mask_kernels.cpp", "tick": TICK})
    return result


def collect_lab(generated: dict[str, Path]) -> list[dict[str, Any]]:
    names = ["plasma", "interference", "cellular-life", "feedback"]
    result = []
    for index, name in enumerate(names):
        image = generated.get(name) or (ATLAS / "assets" / "lab" / f"{name}-frame17.png")
        if image.exists():
            result.append({"id": index, "name": name, "image": image,
             "provenance": "Offline host RGB565 renderer; deterministic seed, frame 17",
             "evidence": SRC / "lab_kernels.cpp", "tick": TICK})
    return result


def collect_oil() -> list[dict[str, Any]]:
    options = [
        ("oil", EVIDENCE / "oil-physical-o3-shot17" / "oil.png", 0),
        ("oil2", EVIDENCE / "oil-flow-lcd-o3" / "oil2.png", 1),
        ("oil3", EVIDENCE / "oil-flow-lcd-o3" / "oil3.png", 2),
        ("oil4", EVIDENCE / "oil-flow-lcd-o3" / "oil4.png", 3),
    ]
    result = []
    for name, image, index in options:
        if image.exists():
            provenance, sidecar, data = sidecar_provenance(image)
            if not sidecar:
                index_json = image.parent / "index.json"
                sidecar = index_json if index_json.exists() else None
                provenance = "Retained physical LCD GRAM capture (index manifest)"
            result.append({"id": index, "name": name, "image": image,
                           "provenance": provenance, "evidence": sidecar or image,
                           "tick": TICK, "metadata": data})
    return result


def make_renaissance_oil_presets() -> list[dict[str, Any]]:
    """Losslessly crop the 3-preset x 4-tick native oil grid into 12 320x240 stills."""
    evidence = EVIDENCE / "visual-compute-renaissance-001"
    grid_path = evidence / "oil-rich-motion-grid.png"
    if not grid_path.exists():
        return []
    with Image.open(grid_path) as source:
        source = source.convert("RGB")
        if source.size != (1280, 840):
            raise ValueError(f"Unexpected Renaissance oil grid dimensions: {source.size}")
        presets = ["Marbled film", "Broad slick", "Fine eddies"]
        ticks = [17, 62, 107, 152]
        result = []
        for row, preset in enumerate(presets):
            for column, tick in enumerate(ticks):
                left = column * WIDTH
                top = 30 + row * 270
                box = (left, top, left + WIDTH, top + HEIGHT)
                crop = source.crop(box)
                target = ATLAS / "assets" / "renaissance-oil" / f"p{row}-tick{tick}.png"
                target.parent.mkdir(parents=True, exist_ok=True)
                crop.save(target, optimize=True)
                result.append({"id": len(result), "name": f"{preset} / tick {tick}",
                               "image": target,
                               "provenance": "Native-size host frame cropped without resampling from the retained PR13 comparison grid; physical NOT RUN",
                               "evidence": evidence / "oil-native-quality.json", "tick": tick,
                               "params": {"preset": row, "preset_name": preset, "grid_crop_box": list(box)},
                               "crop": {"source": grid_path, "box": list(box), "operation": "Pillow RGB crop; no resampling"}})
        return result


def collect_block2_variants() -> list[dict[str, Any]]:
    base = EVIDENCE / "cyd-24fps-performance-001" / "block2"
    sidecar = base / "block2-evidence.json"
    metadata = load_json(sidecar) if sidecar.exists() else {}
    result = []
    for effect in metadata.get("supported_effects", ["ice", "lava", "mercury"]):
        image = base / f"{effect}-block2-t017.png"
        if image.exists() and image_dimensions(image) == (WIDTH, HEIGHT):
            result.append({"id": len(result), "name": f"{effect} / BLOCK2", "image": image,
                           "provenance": metadata.get("classification", "Host-only BLOCK2 quality proxy; physical target NOT RUN"),
                           "evidence": sidecar if sidecar.exists() else image, "tick": TICK,
                           "params": {"quality": "BLOCK2", "source_effect": effect}, "metadata": metadata})
    return result


def collect_pfx() -> list[dict[str, Any]]:
    base = EVIDENCE / "retro-pfx-lowwork-002"
    plans = [
        ("workload-screen-layers-001", "layer"),
        ("workload-screen-blend-001", "blend"),
        ("workload-screen-detail-001", "detail"),
    ]
    candidates: list[dict[str, Any]] = []
    for directory, dimension in plans:
        for image in sorted((base / directory / "snapshots").glob("cfg-*.png")):
            if image.name.endswith("-before.png"):
                continue
            sidecar = image.with_suffix(".json")
            metadata = load_json(sidecar) if sidecar.exists() else {}
            params = metadata.get("params", {})
            if not params:
                match = re.search(r"layers-(\d+)-blend-(\d+)-detail-(\d+)", image.name)
                if not match:
                    continue
                params = {"layers": int(match.group(1)), "blend": int(match.group(2)),
                          "detail": int(match.group(3))}
            candidates.append({"id": len(candidates), "name": f"{dimension}-{params.get(dimension + 's', params.get(dimension, '?'))}",
                               "image": image, "provenance": metadata.get("classification", "LCD GRAM snapshot; see sidecar"),
                               "evidence": sidecar if sidecar.exists() else image,
                               "tick": metadata.get("frame", TICK), "metadata": metadata,
                               "params": params})
    unique: dict[str, dict[str, Any]] = {}
    for item in candidates:
        digest = sha256(item["image"])
        if digest not in unique:
            unique[digest] = item
    result = list(unique.values())
    for index, item in enumerate(result):
        item["id"] = index
        p = item.get("params", {})
        item["name"] = f"layers-{p.get('layers','?')}_blend-{p.get('blend','?')}_detail-{p.get('detail','?')}"
    return result


def collect_foundation() -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    """Discover merged foundation evidence from retained screenshot sidecars."""
    results: list[dict[str, Any]] = []
    roots = [ROOT / "evidence", PROJECT / "evidence", ROOT / "experiments"]
    seen: set[Path] = set()
    for root in roots:
        if not root.exists():
            continue
        for sidecar in root.rglob("*.json"):
            lower = sidecar.as_posix().lower()
            if "foundation" not in lower or any(part in lower for part in (".pio", "node_modules", ".git")):
                continue
            try:
                data = load_json(sidecar)
            except Exception:
                continue
            image_name = data.get("png")
            image = sidecar.parent / image_name if image_name else sidecar.with_suffix(".png")
            if not image.exists() or image in seen:
                continue
            seen.add(image)
            results.append({"id": len(results), "name": str(data.get("scene") or data.get("name") or image.stem),
                            "image": image, "provenance": str(data.get("classification") or "See retained foundation sidecar"),
                            "evidence": sidecar, "tick": data.get("frame")})
    gaps = []
    expected = {"foundation-18": 18, "foundation-54": 54}
    for label, count in expected.items():
        actual = len([item for item in results if label in item["name"].lower()])
        if actual < count:
            gaps.append({"family": label, "expected": count, "found": actual,
                         "remedy": "Rerun this builder after the Foundation9 evidence/source merge; retain LCD/host PNGs with sidecars."})
    return results, gaps


def fit_contact(image: Image.Image, size: tuple[int, int]) -> Image.Image:
    thumb = image.copy()
    thumb.thumbnail(size, Image.Resampling.LANCZOS)
    canvas = Image.new("RGB", size, (22, 24, 30))
    canvas.paste(thumb, ((size[0] - thumb.width) // 2, (size[1] - thumb.height) // 2))
    return canvas


def make_contact_sheet(name: str, items: list[dict[str, Any]], out_dir: Path,
                       chunk_size: int = 60) -> list[Path]:
    paths: list[Path] = []
    if not items:
        return paths
    out_dir.mkdir(parents=True, exist_ok=True)
    chunk_count = (len(items) + chunk_size - 1) // chunk_size
    for chunk_index in range(chunk_count):
        chunk = items[chunk_index * chunk_size:(chunk_index + 1) * chunk_size]
        columns = 6
        cell_w, cell_h = 160, 150
        rows = (len(chunk) + columns - 1) // columns
        sheet = Image.new("RGB", (columns * cell_w, rows * cell_h), (20, 22, 28))
        draw = ImageDraw.Draw(sheet)
        for local_index, item in enumerate(chunk):
            x = (local_index % columns) * cell_w
            y = (local_index // columns) * cell_h
            image = fit_contact(Image.open(item["image"]).convert("RGB"), (cell_w, 120))
            sheet.paste(image, (x, y))
            label = f"{item.get('id','')} {item['name']}".replace("—", "/").replace("–", "-")
            draw.rectangle((x, y + 120, x + cell_w - 1, y + cell_h - 1), fill=(30, 33, 40))
            draw.text((x + 5, y + 123), label[:24], fill=(233, 237, 244), font=ImageFont.load_default())
            provenance = str(item.get("provenance", ""))
            short = "LCD GRAM" if capture_kind(item) == "lcd-gram" else "HOST"
            draw.text((x + 5, y + 136), short, fill=(120, 192, 255), font=ImageFont.load_default())
        if chunk_count == 1:
            filename = f"{name}.webp"
        else:
            first = chunk[0].get("id", chunk_index * chunk_size)
            last = chunk[-1].get("id", chunk_index * chunk_size + len(chunk) - 1)
            filename = f"{name}-{first}-{last}.webp"
        target = out_dir / filename
        target.parent.mkdir(parents=True, exist_ok=True)
        sheet.save(target, format="WEBP", quality=90, method=6)
        paths.append(target)
    return paths


def page_for_family(name: str, title: str, items: list[dict[str, Any]], gaps: list[dict[str, Any]]) -> Path:
    page = ATLAS / "families" / f"{name}.md"
    page.parent.mkdir(parents=True, exist_ok=True)
    lines = [f"# {title}", "", f"**Coverage:** {len(items)} selected frames.",
             "", "Every image below is the original 320×240 RGB565-derived frame. Contact sheets are scaled, lossy WebP quality 90 for browsing.", ""]
    for gap in gaps:
        lines.extend([f"> Coverage gap: {gap['family']} has {gap['found']}/{gap['expected']} images. {gap['remedy']}", ""])
    for item in items:
        ident = item.get("id")
        heading = f"{ident:03d} · {item['name']}" if isinstance(ident, int) else str(item["name"])
        lines.extend([f"## {heading}", "", f"![{item['name']} — {item.get('provenance','')}]({md_rel(page, item['image'])})", "",
                      f"- Provenance: {item.get('provenance','not recorded')}."])
        if item.get("tick") is not None:
            lines.append(f"- Frame/tick: `{item['tick']}`.")
        if item.get("native_size"):
            lines.append(f"- Native viewport: `{item['native_size'][0]}×{item['native_size'][1]}` (not scaled).")
        if item.get("target_fps") is not None:
            lines.append(f"- Original target class: `{item['target_fps']} fps`.")
        if item.get("params"):
            lines.append(f"- Parameters: `{json.dumps(item['params'], sort_keys=True)}`.")
        if item.get("alternate") and item["alternate"].exists():
            lines.append(f"- Host renderer comparison: {markdown_link(item['alternate'], page, 'host RGB565 preview')}.")
        if item.get("evidence"):
            lines.append(f"- Evidence/source: {markdown_link(item['evidence'], page, rel(item['evidence']))}.")
        if item.get("metadata", {}).get("firmware_sha256"):
            lines.append(f"- Firmware SHA-256: `{item['metadata']['firmware_sha256']}`.")
        lines.append("")
    page.write_text("\n".join(lines), encoding="utf-8")
    return page


def collect_optical() -> list[dict[str, Any]]:
    """Select one canonical native preview for each of the independent 18 scenes."""
    root = PROJECT / "optical-illusion-lab"
    if not root.exists():
        return []
    canonical = [
        ("Geometric", "cafe-wall", "geometric/previews/cafe-wall.png", "geometric/README.md"),
        ("Geometric", "zollner", "geometric/previews/zollner.png", "geometric/README.md"),
        ("Geometric", "poggendorff", "geometric/previews/poggendorff.png", "geometric/README.md"),
        ("Geometric", "moire-bitplanes", "geometric/previews/moire-bitplanes.png", "geometric/README.md"),
        ("Motion", "luminance-drift", "motion/previews/luminance_drift.png", "motion/README.md"),
        ("Motion", "radial-sequence", "motion/previews/radial_sequence.png", "motion/README.md"),
        ("Motion", "counterphase-moire", "motion/previews/counterphase_moire.png", "motion/README.md"),
        ("Motion", "cafe-wall-shear", "motion/previews/cafe_wall.png", "motion/README.md"),
        ("Contrast", "invert-mix-midpoint", "contrast-inversion/previews/invert_mix_128.png", "contrast-inversion/README.md"),
        ("Contrast", "scintillating-grid", "contrast-inversion/previews/scintillating_grid.png", "contrast-inversion/README.md"),
        ("Contrast", "simultaneous-contrast", "contrast-inversion/previews/simultaneous_contrast.png", "contrast-inversion/README.md"),
        ("Contrast", "cornsweet-edge", "contrast-inversion/previews/cornsweet_edge.png", "contrast-inversion/README.md"),
        ("Shader textures", "silk-flow-frame91-hue19", "shader-textures/flow/previews/silk_flow_frame091_hue19.png", "shader-textures/README.md"),
        ("Shader textures", "braided-currents-frame91-hue19", "shader-textures/flow/previews/braided_currents_frame091_hue19.png", "shader-textures/README.md"),
        ("Shader textures", "pool-caustics-frame47", "shader-textures/caustics/previews/pool_caustics-frame47.png", "shader-textures/README.md"),
        ("Shader textures", "turbulent-marble-frame47", "shader-textures/caustics/previews/turbulent_marble-frame47.png", "shader-textures/README.md"),
        ("Shader textures", "liquid-crystal-phase96", "shader-textures/optics/previews/liquid_crystal_096.png", "shader-textures/README.md"),
        ("Shader textures", "thin-film-moire-phase96", "shader-textures/optics/previews/thin_film_moire_096.png", "shader-textures/README.md"),
    ]
    result = []
    for index, (category, name, relative_image, relative_readme) in enumerate(canonical):
        image = root / relative_image
        if image.exists() and image_dimensions(image) == (WIDTH, HEIGHT):
            result.append({"id": index, "name": f"{category} / {name}", "image": image,
                           "provenance": "Native-resolution host preview; no optical-pack LCD GRAM PNGs are retained",
                           "evidence": root / relative_readme, "tick": None})
    return result


def collect_optical_variants() -> list[dict[str, Any]]:
    """Retain meaningful inversion levels, hue/phase states and optical-field variants."""
    root = PROJECT / "optical-illusion-lab"
    selections = [
        ("invert-mix", "strength-000", "contrast-inversion/previews/invert_mix_000.png", "contrast-inversion/README.md"),
        ("invert-mix", "strength-064", "contrast-inversion/previews/invert_mix_064.png", "contrast-inversion/README.md"),
        ("invert-mix", "strength-192", "contrast-inversion/previews/invert_mix_192.png", "contrast-inversion/README.md"),
        ("invert-mix", "strength-255", "contrast-inversion/previews/invert_mix_255.png", "contrast-inversion/README.md"),
        ("silk-flow", "frame000-hue00", "shader-textures/flow/previews/silk_flow_frame000_hue00.png", "shader-textures/README.md"),
        ("braided-currents", "frame000-hue00", "shader-textures/flow/previews/braided_currents_frame000_hue00.png", "shader-textures/README.md"),
        ("liquid-crystal", "phase000", "shader-textures/optics/previews/liquid_crystal_000.png", "shader-textures/README.md"),
        ("liquid-crystal", "phase224", "shader-textures/optics/previews/liquid_crystal_224.png", "shader-textures/README.md"),
        ("thin-film-moire", "phase000", "shader-textures/optics/previews/thin_film_moire_000.png", "shader-textures/README.md"),
        ("thin-film-moire", "phase224", "shader-textures/optics/previews/thin_film_moire_224.png", "shader-textures/README.md"),
    ]
    result = []
    for effect, variant, relative_image, relative_readme in selections:
        image = root / relative_image
        if image.exists() and image_dimensions(image) == (WIDTH, HEIGHT):
            result.append({"id": len(result), "name": f"{effect} / {variant}", "image": image,
                           "provenance": "Native-resolution host parameter/phase variant; not LCD GRAM evidence",
                           "evidence": root / relative_readme,
                           "params": {"effect": effect, "variant": variant}})
    return result


def write_inventory(families: dict[str, list[dict[str, Any]]], gaps: list[dict[str, Any]],
                    pages: dict[str, Path], sheets: dict[str, list[Path]]) -> dict[str, Any]:
    records = []
    unique_hashes: dict[str, str] = {}
    for family, items in families.items():
        for item in items:
            path = item["image"]
            if not path.exists():
                gaps.append({"family": family, "effect": item["name"], "remedy": f"Missing file {rel(path)}"})
                continue
            digest = sha256(path)
            width, height = image_dimensions(path)
            duplicate_of = unique_hashes.get(digest)
            unique_hashes.setdefault(digest, f"{family}:{item.get('id', item['name'])}")
            metadata = item.get("metadata", {})
            raw_candidates = [path.with_suffix(".rgb565le"), path.with_suffix(".rgb565")]
            if item.get("evidence") and Path(item["evidence"]).is_file():
                try:
                    sidecar = load_json(Path(item["evidence"]))
                    raw_name = sidecar.get("rgb565le") or sidecar.get("raw_rgb565")
                    if raw_name:
                        raw_candidates.insert(0, Path(item["evidence"]).parent / raw_name)
                except (json.JSONDecodeError, OSError):
                    pass
            raw_path = next((candidate for candidate in raw_candidates
                             if candidate.is_file() and candidate.resolve().is_relative_to(ROOT.resolve())), None)
            crop_record = item.get("crop")
            if crop_record and crop_record.get("source"):
                crop_record = dict(crop_record)
                crop_record["source"] = rel(Path(crop_record["source"]))
            pixel_digest = hashlib.sha256()
            with Image.open(path) as selected_image:
                pixel_digest.update(selected_image.convert("RGB").tobytes())
            records.append({"family": family, "id": item.get("id"), "name": item["name"],
                            "image": rel(path), "image_sha256": digest, "width": width, "height": height,
                            "pixel_rgb_sha256": pixel_digest.hexdigest(),
                            "capture_kind": capture_kind(item),
                            "provenance": item.get("provenance", "unknown"),
                            "tick": item.get("tick"), "target_fps": item.get("target_fps"),
                            "evidence": rel(item["evidence"]) if item.get("evidence") and Path(item["evidence"]).exists() else None,
                            "evidence_sha256": sha256(Path(item["evidence"])) if item.get("evidence") and Path(item["evidence"]).is_file() else None,
                            "alternate": rel(item["alternate"]) if item.get("alternate") and Path(item["alternate"]).exists() else None,
                            "duplicate_of": duplicate_of,
                            "parameters": item.get("params"),
                            "crop": crop_record,
                            "render_metadata": metadata,
                            "raw_rgb565_path": rel(raw_path) if raw_path else None,
                            "raw_rgb565_sha256": sha256(raw_path) if raw_path else metadata.get("rgb565le_sha256"),
                            "firmware_sha256": metadata.get("firmware_sha256")})
            required_size = tuple(item.get("native_size", [WIDTH, HEIGHT]))
            if (width, height) != required_size:
                gaps.append({"family": family, "effect": item["name"],
                             "found_dimensions": [width, height], "required_dimensions": list(required_size),
                             "remedy": "Replace with the effect’s declared native viewport; do not scale the source image."})
    counts = {name: len(items) for name, items in families.items()}
    expected_counts = {"retro-212": 212, "richer-36": 36, "derivatives-6": 6,
                       "materials-26": 26, "smoke-steam-portrait-variants": 4,
                       "lab-core": 4, "compositors-7": 7, "mask-planes-4": 4,
                       "optical-examples": 18, "optical-variants": 10, "oil-4": 4,
                       "renaissance-oil-presets-12": 12, "block2-quality-variants": 3,
                       "pfx-presets": 10, "game-world-scenes": 2,
                       "foundation-96": 96, "artist-pack-29": 512,
                       "artist-pack-30": 512, "artist-pack-31": 512, "holocraft-scenes": 2}
    result = {"schema": "cyd-visions-fx-atlas-v1", "built_from": rel(PROJECT),
              "frame_size": {"width": WIDTH, "height": HEIGHT},
              "native_dimensions_supported": [[WIDTH, HEIGHT], [240, 320]], "frame_tick": TICK,
              "counts": counts, "expected_counts": expected_counts,
              "total_entries": len(records),
              "unique_image_hashes": len(set(record["image_sha256"] for record in records)),
              "duplicates_removed_from_primary_selection": sum(1 for r in records if r["duplicate_of"]),
              "gaps": gaps, "pages": {name: rel(path) for name, path in pages.items()},
              "contact_sheets": {name: [rel(path) for path in paths] for name, paths in sheets.items()},
              "effects": records}
    (ATLAS / "inventory.json").write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return result


def build_readme(families: dict[str, list[dict[str, Any]]], pages: dict[str, Path],
                 sheets: dict[str, list[Path]], gaps: list[dict[str, Any]], inventory: dict[str, Any]) -> None:
    readme = ATLAS / "README.md"
    lines = ["# CYD-VISI0NS FX atlas", "",
             "A source-linked catalogue of native-resolution 320×240 CYD effects. Original evidence files stay in their evidence packages; this atlas links to them and records hashes. Contact sheets are scaled lossy WebP quality 90; native frame PNGs remain lossless source views. Family pages embed each selected source frame at its original resolution.", "",
             "## Coverage", "",
             f"This build contains **{inventory['total_entries']} effect and variant entries** across **{len(families)} families**, with **{inventory['unique_image_hashes']} distinct PNG hashes**.", "",
             "The 1,536 artist-pack frames are three 512-variant catalogs; their 29/30/31 fps values are design targets only, not measured performance claims. Entry count includes parameter and preset variants, not a count of independent rendering engines.", "",
             "| Family | Frames | Contact sheets | Individual frames |", "|---|---:|---|---|"]
    for family, items in families.items():
        family_sheets = sheets.get(family, [])
        if family.startswith("artist-pack-") and family_sheets:
            contacts = markdown_link(family_sheets[0], readme, family_sheets[0].name) + " (all sheets on family page)"
        else:
            contacts = ", ".join(markdown_link(path, readme, path.name) for path in family_sheets) or "—"
        page = pages.get(family)
        individual = markdown_link(page, readme, "open family page") if page else "—"
        lines.append(f"| {family.replace('-', ' ').title()} | {len(items)} | {contacts} | {individual} |")
    lines.extend(["", "## Selected contact sheets", ""])
    for family, paths in sheets.items():
        if not paths:
            continue
        lines.extend([f"### {family.replace('-', ' ').title()}", ""])
        selected_paths = paths[:1] if family.startswith("artist-pack-") else paths
        for path in selected_paths:
            lines.extend([f"![{family} contact sheet]({md_rel(readme, path)})", ""])
        if family.startswith("artist-pack-") and len(paths) > 1:
            page = pages.get(family)
            if page:
                lines.extend([f"[Open the family index for the remaining {len(paths) - 1} contact sheets and all batched native-frame pages]({md_rel(readme, page)}).", ""])
    lines.extend(["## Provenance", "",
                  "- **LCD GRAM**: controller memory readback from the CYD display. It is a digital panel buffer capture, not a camera photograph.",
                  "- **Host**: deterministic RGB565 output from the native host renderer. It is not a physical hardware capture.",
                  "- **Host comparison**: same retained host frame linked alongside physical screenshots where available.",
                  "- Scaled, lossy WebP quality 90 derivatives appear only in contact sheets; family pages use original evidence PNGs or PNGs converted directly from existing RGB565 renderer output.",
                  "", "## Coverage gaps", ""])
    if gaps:
        for gap in gaps:
            lines.append(f"- **{gap.get('family','unknown')}**: {gap.get('found','0')}/{gap.get('expected','?')} — {gap.get('remedy','No remedy recorded.')}")
    else:
        lines.append("No missing assets were detected for the currently configured families.")
    lines.extend(["", "## Evidence limitations", ""])
    limitations = inventory.get("evidence_limitations", [])
    if limitations:
        for limitation in limitations:
            lines.append(f"- **{limitation.get('family', 'unspecified')}**: {limitation.get('status', 'No detail recorded.')}")
    else:
        lines.append("No additional evidence limitations are recorded.")
    lines.extend(["", "## Rebuild", "", "From the repository root, run:", "", "```powershell", "python tools/build_fx_atlas.py", "```", "",
                  "The builder uses the retained offline C++ checkers to render only missing host previews, creates Pillow contact sheets, hashes selected PNGs and validates local links. The machine-readable record is [inventory.json](inventory.json).", ""])
    readme.write_text("\n".join(lines), encoding="utf-8")


def verify_links() -> list[str]:
    errors: list[str] = []
    for page in [ATLAS / "README.md", *sorted((ATLAS / "families").rglob("*.md"))]:
        text = page.read_text(encoding="utf-8")
        for link in re.findall(r"\]\(([^)]+)\)", text):
            if re.match(r"(?:https?:|#|mailto:)", link):
                continue
            target = (page.parent / link.split("#", 1)[0]).resolve()
            if not target.exists():
                errors.append(f"{rel(page)} -> {link}")
    return errors


def verify_existing_atlas() -> int:
    """Fast, read-only CI check for retained files, exact hashes, provenance, and count coverage."""
    inventory_path = ATLAS / "inventory.json"
    if not inventory_path.exists():
        print(json.dumps({"ok": False, "error": "inventory.json is missing"}, indent=2))
        return 1
    inventory = load_json(inventory_path)
    errors: list[str] = []
    for family, expected in inventory.get("expected_counts", {}).items():
        found = inventory.get("counts", {}).get(family)
        if found != expected:
            errors.append(f"{family}: expected {expected}, found {found}")
    seen_counts: dict[str, int] = {}
    for record in inventory.get("effects", []):
        family = record.get("family", "unknown")
        seen_counts[family] = seen_counts.get(family, 0) + 1
        if record.get("capture_kind") not in ("lcd-gram", "host"):
            errors.append(f"{family}/{record.get('name')}: invalid capture_kind {record.get('capture_kind')!r}")
        image = ROOT / record.get("image", "")
        if not image.is_file():
            errors.append(f"{family}/{record.get('name')}: missing image {record.get('image')}")
            continue
        if sha256(image) != record.get("image_sha256"):
            errors.append(f"{family}/{record.get('name')}: PNG SHA-256 mismatch")
        with Image.open(image) as selected:
            pixel_sha = hashlib.sha256(selected.convert("RGB").tobytes()).hexdigest()
        if pixel_sha != record.get("pixel_rgb_sha256"):
            errors.append(f"{family}/{record.get('name')}: decoded RGB SHA-256 mismatch")
        evidence = record.get("evidence")
        if evidence:
            source = ROOT / evidence
            if not source.is_file():
                errors.append(f"{family}/{record.get('name')}: missing provenance source {evidence}")
            elif sha256(source) != record.get("evidence_sha256"):
                errors.append(f"{family}/{record.get('name')}: provenance source SHA-256 mismatch")
    for family, expected in inventory.get("expected_counts", {}).items():
        if seen_counts.get(family, 0) != expected:
            errors.append(f"inventory effects: {family} expected {expected}, found {seen_counts.get(family, 0)}")
    artist_build = inventory.get("artist_pack_build") or {}
    for source_name, expected_hash in artist_build.get("input_source_sha256", {}).items():
        source = ROOT / source_name
        if not source.is_file():
            errors.append(f"artist renderer source missing: {source_name}")
        elif sha256(source) != expected_hash:
            errors.append(f"artist renderer source SHA-256 mismatch: {source_name}")
    builder_hash = artist_build.get("atlas_builder_sha256")
    if builder_hash and sha256(Path(__file__).resolve()) != builder_hash:
        errors.append("atlas builder SHA-256 differs from artist renderer build receipt")
    links = verify_links()
    errors.extend(f"broken link: {link}" for link in links)
    result = {"ok": not errors, "errors": errors, "counts": inventory.get("counts"),
              "total_entries": len(inventory.get("effects", [])),
              "unique_image_hashes": inventory.get("unique_image_hashes"),
              "validation": "read-only; checked files, PNG/pixel/source/builder hashes, exact counts, capture enums, and Markdown links"}
    print(json.dumps(result, indent=2, ensure_ascii=False))
    return 0 if not errors else 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--no-render", action="store_true", help="do not compile or generate missing host previews")
    parser.add_argument("--visions-exe", type=Path, default=None,
                        help="optional native Foundation renderer executable; builds the 32 x 3 preset gallery")
    parser.add_argument("--artist-limit", type=int, default=None,
                        help="development only: render at most N scenes per artist FPS pack")
    parser.add_argument("--verify-only", action="store_true",
                        help="read-only validation of the existing atlas inventory, image/source hashes, counts, and links")
    args = parser.parse_args()
    if args.verify_only:
        return verify_existing_atlas()
    ATLAS.mkdir(parents=True, exist_ok=True)
    for directory in (ATLAS / "assets", ATLAS / "contact-sheets", ATLAS / "families"):
        directory.mkdir(parents=True, exist_ok=True)
    for old_contact in (ATLAS / "contact-sheets").glob("*.png"):
        old_contact.unlink()

    with tempfile.TemporaryDirectory(prefix="fx-atlas-", dir=ATLAS) as temporary:
        work = Path(temporary)
        base_retro = make_base_retro_previews(work) if not args.no_render else {}
        if not base_retro:
            for image in (ATLAS / "assets" / "retro").glob("retro-*.png"):
                match = re.match(r"retro-(\d+)-(.+)\.png$", image.name)
                if match:
                    base_retro[int(match.group(1))] = (match.group(2), image)
        retro = collect_retro(base_retro)
        if args.no_render:
            materials_generated: dict[str, Path] = {}
            composites_generated: dict[str, Path] = {}
            masks_generated: dict[int, Path] = {}
            lab_generated: dict[str, Path] = {}
            flight_generated: dict[str, Path] = {}
            artist_generated: list[dict[str, Any]] = []
        else:
            materials_generated = make_material_previews(work)
            composites_generated = make_composite_previews(work)
            masks_generated = make_mask_previews(work)
            lab_generated = make_lab_previews(work)
            flight_generated = make_flight_previews(work)
            artist_generated = make_artist_pack_previews(work, args.artist_limit)

    if args.no_render:
        refresh_artist_pack_builder_hash()
        artist_generated = load_artist_pack_previews()
        for label, filename in (("DeltaV world", "deltav-world-frame17.png"),
                                ("Cockpit", "deltav-cockpit-frame17.png")):
            candidate = ATLAS / "assets" / "game-scenes" / filename
            if candidate.exists():
                flight_generated[label] = candidate

    richer, derivatives = collect_richer()
    foundation_gallery = make_foundation_gallery(args.visions_exe)
    materials = collect_materials(materials_generated)
    vapour_portraits = collect_portrait_vapours(materials_generated)
    composites = collect_composites(composites_generated)
    masks = collect_masks(masks_generated)
    lab = collect_lab(lab_generated)
    games = [{"id": index, "name": name.lower().replace(" ", "-"), "image": image,
              "provenance": "Offline host renderer output from the native-resolution DeltaV/Cockpit source",
              "evidence": SRC / ("material_trench.cpp" if "DeltaV" in name else "material_cockpit.cpp"),
              "tick": TICK}
             for index, (name, image) in enumerate(flight_generated.items())]
    artist_packs = {fps: [item for item in artist_generated if item.get("pack_fps") == fps]
                    for fps in (29, 30, 31)}
    holocraft = [item for item in artist_generated if item.get("pack_fps") is None]
    oil = collect_oil()
    renaissance_presets = make_renaissance_oil_presets()
    block2 = collect_block2_variants()
    pfx = collect_pfx()
    optical = collect_optical()
    optical_variants = collect_optical_variants()
    foundation = foundation_gallery.get("items", [])

    families = {
        "retro-212": retro,
        "richer-36": richer,
        "derivatives-6": derivatives,
        "materials-26": materials,
        "smoke-steam-portrait-variants": vapour_portraits,
        "lab-core": lab,
        "compositors-7": composites,
        "mask-planes-4": masks,
        "optical-examples": optical,
        "optical-variants": optical_variants,
        "oil-4": oil,
        "renaissance-oil-presets-12": renaissance_presets,
        "block2-quality-variants": block2,
        "pfx-presets": pfx,
        "game-world-scenes": games,
        "foundation-96": foundation,
        "artist-pack-29": artist_packs[29],
        "artist-pack-30": artist_packs[30],
        "artist-pack-31": artist_packs[31],
        "holocraft-scenes": holocraft,
    }

    expected = {"retro-212": 212, "richer-36": 36, "derivatives-6": 6,
                "materials-26": 26, "lab-core": 4, "compositors-7": 7,
                "smoke-steam-portrait-variants": 4,
                "mask-planes-4": 4, "oil-4": 4, "game-world-scenes": 2,
                "foundation-96": 96, "optical-examples": 18,
                "renaissance-oil-presets-12": 12, "block2-quality-variants": 3,
                "artist-pack-29": 512, "artist-pack-30": 512,
                "artist-pack-31": 512, "holocraft-scenes": 2}
    gaps: list[dict[str, Any]] = []
    for family, count in expected.items():
        found = len(families.get(family, []))
        if found != count:
            gaps.append({"family": family, "expected": count, "found": found,
                         "remedy": "Rerun after required source/evidence merge or restore the missing host frame from its retained renderer/checker."})
    foundation_scene_count = len({item.get("scene_id") for item in foundation if item.get("scene_id")})
    if foundation_scene_count < 32:
        gaps.append({"family": "foundation-scenes-32", "expected": 32, "found": foundation_scene_count,
                     "remedy": "Pass the native Foundation renderer using --visions-exe; it renders five kernel scenes and all 27 population scenes."})
    if not optical:
        gaps.append({"family": "optical-examples", "expected": 18, "found": 0,
                     "remedy": "Import the filtered optical-illusion-lab source and physical/host previews, then rerun this builder."})
    vapour_variant_paths = [path for path in EVIDENCE.rglob("*.png")
                            if any(token in path.as_posix().lower() for token in ("smoke", "steam", "vapour", "vapor"))
                            and any(token in path.as_posix().lower() for token in ("portrait", "flipped", "no-pan", "fixed-camera", "single-stream", "two-stream"))]
    evidence_limitations = []
    if not vapour_variant_paths:
        evidence_limitations.append({"family": "smoke-steam-audition-variants",
                                     "status": "The canonical smoke/steam scenes and portrait/flipped host views are included; no retained physical screenshots were found for fixed-camera/no-pan or single/two-stream auditions."})

    page_titles = {
        "retro-212": "Retro showcase catalog (IDs 0–211)",
        "richer-36": "Richer effects (IDs 0–35)",
        "derivatives-6": "Richer derivatives (IDs 108–113)",
        "materials-26": "Material effects (26)",
        "smoke-steam-portrait-variants": "Smoke and steam portrait variants",
        "lab-core": "Original lab fields", "compositors-7": "RGB565 compositors (7)",
        "mask-planes-4": "Packed 1bpp mask planes (1/2/4/8)",
        "optical-examples": "Optical and shader texture examples (18)",
        "optical-variants": "Optical inversion, hue and phase variants",
        "oil-4": "Oil and flow variants", "pfx-presets": "PFX parameter presets",
        "renaissance-oil-presets-12": "PR13 oil presets and temporal stills (3 × 4)",
        "block2-quality-variants": "BLOCK2 quality variants (host only)",
        "game-world-scenes": "DeltaV world and cockpit", "foundation-96": "Foundation scenes and presets (32 × 3)",
        "artist-pack-29": "Retro 29 FPS artist pack (design target only)",
        "artist-pack-30": "Retro 30 FPS artist pack (design target only)",
        "artist-pack-31": "Retro 31 FPS artist pack (design target only)",
        "holocraft-scenes": "HoloCraft standalone and run-frame scenes",
    }
    pages: dict[str, Path] = {}
    sheets: dict[str, list[Path]] = {}
    artist_batches: dict[str, list[Path]] = {}
    for family, items in families.items():
        sheets[family] = make_contact_sheet(family, items, ATLAS / "contact-sheets",
                                            chunk_size=60 if family == "retro-212" else 60)
        if family.startswith("artist-pack-"):
            pages[family], artist_batches[family] = artist_pack_batch_pages(
                family, page_titles[family], items, sheets[family])
        else:
            pages[family] = page_for_family(family, page_titles[family], items,
                                            [gap for gap in gaps if gap.get("family") == family])
    if holocraft:
        pages["holocraft-scenes"] = page_for_family("holocraft-scenes", page_titles["holocraft-scenes"],
                                                       holocraft, [])

    inventory = write_inventory(families, gaps, pages, sheets)
    inventory["evidence_limitations"] = evidence_limitations
    inventory["artist_pack_batch_pages"] = {
        family: [rel(path) for path in paths] for family, paths in artist_batches.items()
    }
    artist_manifest_path = ATLAS / "assets" / "artist-packs" / "manifest.json"
    inventory["artist_pack_build"] = (load_json(artist_manifest_path).get("build")
                                      if artist_manifest_path.exists() else None)
    inventory["foundation"] = {"scenes": foundation_scene_count, "presets": len(foundation),
                               "source": foundation_gallery.get("source"),
                               "source_dirty": foundation_gallery.get("source_dirty"),
                               "renderer_manifest": rel(foundation_gallery["manifest"]) if foundation_gallery.get("manifest") else None}
    inventory["unsupported_or_not_found"] = [
        {"family": "PR13 alternative renderer source archive", "status": "The archive itself contains no retained image files. The separate evidence package’s 12 Renaissance oil preset/tick crops are included in renaissance-oil-presets-12."},
    ]
    inventory["research_only"] = [
        {"subject": "Sonic Genesis special stages", "status": "research material only; no implemented renderer/test effect/screenshots in current dispatch"}
    ]
    build_readme(families, pages, sheets, gaps, inventory)
    broken = verify_links()
    inventory["broken_local_links"] = broken
    counts_match_expected = all(inventory["counts"].get(family) == count
                                for family, count in inventory["expected_counts"].items())
    valid_capture_kinds = all(record.get("capture_kind") in ("lcd-gram", "host")
                              for record in inventory["effects"])
    inventory["verification"] = {
        "all_selected_images_exist": not any(not (ROOT / record["image"]).exists()
                                              for record in inventory["effects"]),
        "counts_match_expected": counts_match_expected,
        "valid_capture_kinds": valid_capture_kinds,
        "broken_local_links": len(broken)}
    (ATLAS / "inventory.json").write_text(json.dumps(inventory, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(json.dumps({"counts": inventory["counts"], "total_entries": inventory["total_entries"],
                      "unique_image_hashes": inventory["unique_image_hashes"], "gaps": gaps,
                      "broken_local_links": broken}, indent=2))
    return 1 if broken else 0


if __name__ == "__main__":
    sys.exit(main())
