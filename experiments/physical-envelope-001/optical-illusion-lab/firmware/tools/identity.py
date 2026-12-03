Import('env')
import hashlib
from pathlib import Path

root = Path(env['PROJECT_DIR']).resolve()
lab = root.parent
paths = [
    root / 'platformio.ini',
    *sorted((root / 'src').glob('*')),
    root / 'tools/identity.py',
    lab / 'geometric/illusion_geometry.h',
    lab / 'contrast-inversion/contrast_inversion.h',
    lab / 'contrast-inversion/contrast_inversion.cpp',
    lab / 'motion/motion_illusions.h',
    lab / 'motion/motion_illusions.cpp',
    lab / 'shader-textures/flow/shader_flow.h',
    lab / 'shader-textures/flow/shader_flow.cpp',
    lab / 'shader-textures/flow/smooth-quality-001/shader_flow_full_sine.h',
    lab / 'shader-textures/flow/smooth-quality-001/shader_flow_full_sine.cpp',
    lab / 'shader-textures/flow/smooth-quality-001/full_sine_table.h',
    lab / 'shader-textures/flow/fast-quality-001/shader_flow_quality.h',
    lab / 'shader-textures/flow/fast-quality-001/shader_flow_quality.cpp',
    lab / 'shader-textures/caustics/src/shader_textures.h',
    lab / 'shader-textures/caustics/src/shader_textures.cpp',
    lab / 'shader-textures/caustics/src/shader_tables.h',
    lab / 'shader-textures/caustics/fast-quality-001/approx_candidates.h',
    lab / 'shader-textures/caustics/fast-quality-001/approx_candidates.cpp',
    lab / 'shader-textures/optics/shader_textures.h',
    lab / 'shader-textures/optics/shader_textures.cpp',
    lab / 'shader-textures/optics/smooth-quality-001/optics_quality.h',
    lab / 'shader-textures/optics/smooth-quality-001/optics_full_sine.cpp',
    lab / 'shader-textures/optics/smooth-quality-001/optics_thinfilm_fast.cpp',
]

digest = hashlib.sha256()
for path in paths:
    rel = path.relative_to(lab).as_posix()
    digest.update(rel.encode('utf-8') + b'\0' + path.read_bytes())

env.Append(CPPDEFINES=[('ILLUSION_SOURCE_DIGEST', '\\"' + digest.hexdigest() + '\\"')])

