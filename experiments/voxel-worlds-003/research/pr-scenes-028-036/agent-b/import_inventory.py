"""Baseline scene-only import facts from exact reviewed heads and cumulative tip36."""
import hashlib,json,subprocess
from pathlib import Path
ROOT=Path('C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001');HERE=Path(__file__).resolve().parent
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
tip=git('rev-parse','origin/pr-review-36').decode().strip();rows=[]
for n,name,ids,factories,arena,palettes in ((32,'kinetic',['kinetic-cosmos','kinetic-life','kinetic-machina'],['KineticCosmos','KineticLife','KineticMachina'],101376,[[2,3,5],[3,7,2],[4,3,1]]),(33,'aether',['aether-storm','aether-ecology','aether-cosmos'],['AetherStorm','AetherEcology','AetherCosmos'],98560,[[2,6,1],[7,4,2],[1,5,1]]),(34,'hydro',['hydro-mirror','hydro-shoals','hydro-rivers'],['HydroMirror','HydroShoals','HydroRivers'],93184,[[2,1,6],[2,7,5],[2,1,4]])):
 meta=json.loads((HERE/f'pr-{n}-metadata.json').read_text());head=meta['head_sha'];files={}
 for path in (f'src/population/{name}_voxel.cpp',f'include/visions/population/{name}_voxel.h'):
  a=git('show',head+':'+path);b=git('show',tip+':'+path);assert a==b,(n,path)
  files[path]=dict(bytes=len(a),sha256=hashlib.sha256(a).hexdigest(),tip36_raw_identical=True)
 catalog=json.loads(subprocess.check_output([f'C:/cyd-diviner/CYD-VISI0NS-pr-review-b/pr-{n}/build-native/Release/visions.exe','list']))
 rows.append(dict(pr=n,head=head,source_files=files,ids=ids,metadata=[s for s in catalog['scenes'] if s['id'] in ids],factories=['make'+x for x in factories],required_adjacent_enum_indices=[x+'Index' for x in factories],arena_bytes=arena,recommended_palettes=palettes,supports_parallel_update=True,batch='Inherits resident Scene::updateBatch sequential fallback; correct but reprojects every supplied step',target=json.loads((HERE/f'pr-{n}-target-001.json').read_text())))
helper='include/visions/population/volume_voxel.h';content=git('show',tip+':'+helper)
result=dict(scope='BASELINE SOURCE-ONLY IMPORT; no donor runtime/app/evaluator merge or physical qualification',tip36=tip,scenes=rows,shared_inline_dependency=dict(path=helper,bytes=len(content),sha256=hashlib.sha256(content).hexdigest(),required_by=[32,33],role='volumeBand/volumeFirstBit/volumeRunEnd inline bit helpers; no volume.cpp runtime dependency'),required_fixes=[],integration_requirements=['Keep each three-family enum/metadata group adjacent','Retain current resident App/Scene/Pipeline/OTA/touch/clock/memory allocation','Append gated metadata/factory registry entries; preserve exact IDs/seeds/palettes','Do not import donor144KiB App arena or tools/environment wholesale','Rebuild against current Scene API; old object ABI is not reusable','Benchmark real current image; host/object tests are not physical FPS'])
(HERE/'baseline-import-001.json').write_text(json.dumps(result,indent=2)+'\n');print('PASS ninefamilies/27presets reviewed source files byte-identical to tip36 '+tip)
