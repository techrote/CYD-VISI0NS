from datetime import datetime, timezone
import importlib.util, json
from pathlib import Path
root=Path.cwd(); source=root/'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py'
spec=importlib.util.spec_from_file_location('matrix',source); mod=importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
out=root/'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/preflight-003'
manifest=json.loads((root/'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/candidate-saltglass-o2/manifest.json').read_text(encoding='utf-8'))
link=None
try:
 link=mod.Link('COM28',out/'uart.jsonl'); bundle=link.status_bundle(24003); mod.verify_identity(bundle,manifest['source_tree_sha256'])
 result={'outcome':'PASS_READ_ONLY_IDENTITY','captured_utc':datetime.now(timezone.utc).isoformat(),'port':'COM28','status':bundle['status'],'resources':bundle['resource_status'],'ota_status':bundle['ota_status'],'reset_or_flash':False}
except Exception as e:
 result={'outcome':'NO_VALID_STATUS_RESPONSE','captured_utc':datetime.now(timezone.utc).isoformat(),'error':f'{type(e).__name__}: {e}','reset_or_flash':False}
finally:
 if link: link.close()
(out/'preflight.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'outcome':result['outcome'],'error':result.get('error'),'mac':result.get('status',{}).get('mac'),'scene':result.get('status',{}).get('scene'),'preset':result.get('status',{}).get('preset'),'horizon_row':result.get('status',{}).get('horizon_override_row'),'running_offset':result.get('ota_status',{}).get('running_offset'),'source_tree_sha256':result.get('ota_status',{}).get('source_tree_sha256')},indent=2))
