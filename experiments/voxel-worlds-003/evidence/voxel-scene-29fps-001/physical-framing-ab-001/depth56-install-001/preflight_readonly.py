from datetime import datetime, timezone
import importlib.util, json
from pathlib import Path
root=Path.cwd(); script=root/'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py'
spec=importlib.util.spec_from_file_location('matrix',script); mod=importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
out=root/'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/depth56-install-001'
manifest=json.loads((root/'out/voxel-saltglass-depth56-001/ota-app-only/manifest.json').read_text(encoding='utf-8'))
link=mod.Link('COM28',out/'uart.jsonl')
try:
 bundle=link.status_bundle(25001); mod.verify_identity(bundle,manifest['source_tree_sha256'])
 status,ota=bundle['status'],bundle['ota_status']
 result={'outcome':'PASS_POSTINSTALL_READ_ONLY','captured_utc':datetime.now(timezone.utc).isoformat(),'port':'COM28','status':status,'resources':bundle['resource_status'],'ota_status':ota,'expected_source_tree_sha256':manifest['source_tree_sha256'],'expected_firmware_sha256':manifest['files']['firmware/firmware.bin']['sha256'],'reset_or_flash':False}
 (out/'preflight.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
 print(json.dumps({'outcome':result['outcome'],'mac':status['mac'],'scene':status['scene'],'preset':status['preset'],'x':status['x'],'y':status['y'],'horizon_override_row':status['horizon_override_row'],'running_offset':ota['running_offset'],'selected_offset':ota['selected_offset'],'image_state':ota['image_state'],'source_tree_sha256':ota['source_tree_sha256'],'heap_free':bundle['resource_status'].get('heap_free'),'largest_block':bundle['resource_status'].get('largest_block')},indent=2))
finally:
 link.close()
