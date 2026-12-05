from datetime import datetime, timezone
import importlib.util, json
from pathlib import Path
root = Path.cwd()
script = root / 'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py'
spec = importlib.util.spec_from_file_location('scene_matrix', script)
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
out = root / 'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/preflight-001'
manifest_path = root / 'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/candidate-saltglass-o2/manifest.json'
manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
link = mod.Link('COM28', out / 'uart.jsonl')
try:
    bundle = link.status_bundle(24001)
    mod.verify_identity(bundle, manifest['source_tree_sha256'])
    result = {'outcome':'PASS_READ_ONLY_IDENTITY', 'captured_utc':datetime.now(timezone.utc).isoformat(), 'port':'COM28', 'status':bundle['status'], 'resource_status':bundle['resource_status'], 'ota_status':bundle['ota_status'], 'expected_source_tree_sha256':manifest['source_tree_sha256'], 'expected_firmware_sha256':manifest['files']['firmware/firmware.bin']['sha256'], 'reset_or_flash':False}
    (out / 'preflight.json').write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
    print(json.dumps({'outcome':result['outcome'], 'mac':bundle['status']['mac'], 'scene':bundle['status'].get('scene'), 'preset':bundle['status'].get('preset'), 'horizon_override_row':bundle['status'].get('horizon_override_row'), 'y':bundle['status'].get('y'), 'running_offset':bundle['ota_status'].get('running_offset'), 'selected_offset':bundle['ota_status'].get('selected_offset'), 'image_state':bundle['ota_status'].get('image_state'), 'source_tree_sha256':bundle['ota_status'].get('source_tree_sha256'), 'heap_free':bundle['resource_status'].get('heap_free'), 'largest_block':bundle['resource_status'].get('largest_block')}, indent=2))
finally:
    link.close()
