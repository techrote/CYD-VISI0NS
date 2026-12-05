"""Offline plan and shared exact-image/cohort/native-oracle gates for DMA A/B."""
from __future__ import annotations
import importlib.util
import json
from pathlib import Path
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
OLD=ROOT/'experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001'

def load(name,path):
    spec=importlib.util.spec_from_file_location(name,path)
    module=importlib.util.module_from_spec(spec)
    sys.modules[name]=module
    spec.loader.exec_module(module)
    return module

core=load('campaign',OLD/'campaign.py')
raw_core=load('lmn_raw_analysis',OLD/'analyze.py')
oracle_core=load('lmn_native_audit',OLD/'host-oracles-001/audit_completed.py')
SCENES=('stormglass-v2l','stormglass-v2m','stormglass-v2n-interleaved')
PALETTES=(2,1,2)
KEYS=('scene','preset','palette','transport','parallel','compute','pipeline','param_x','param_y','horizon_row','prepare_before_wait','repeat')

def plan():
    cases=[]
    for scene,palette in zip(SCENES,PALETTES):
        for transport in ('window','stream'):
            repeats={False:0,True:0}
            for slot,mode in enumerate((False,True,True,False)):
                cases.append(dict(scene=scene,preset=0,palette=palette,transport=transport,
                    parallel=1,compute=1,pipeline=16,param_x=.5,param_y=.5,horizon_row=-1,
                    prepare_before_wait=mode,repeat=repeats[mode],abba_slot=slot,ordinal=len(cases),
                    damage=False,fps_target=12,max_interval_limit_us=83333))
                repeats[mode]+=1
    return cases

def key(case):return tuple(case[k] for k in KEYS)

def identity(bundle,package,mode=None):
    core.verify_identity(bundle,package)
    value=bundle['status'].get('prepare_before_wait')
    if type(value) is not bool or (mode is not None and value is not mode):
        raise ValueError('effective prepare mode absent or incorrect in status')

def oracles(path,package):
    path=Path(path).resolve()
    manifest=json.loads(path.read_text(encoding='utf-8'))
    for field,keyname in (('package_source_commit','source_commit'),('package_source_tree_sha256','source_tree_sha256'),('package_image_sha256','image_sha256'),('firmware_inputs_dirty','source_dirty')):
        if manifest.get(field)!=package[keyname]:raise ValueError('native manifest/package mismatch: '+field)
    index={}
    for row in manifest['records']:
        k=(row['scene'],row['preset'])
        if k in index:raise ValueError('duplicate native oracle')
        for field in ('png','rgb565le'):
            if core.digest(path.parent/row[field])!=row[field+'_sha256']:raise ValueError('native oracle bytes changed')
        index[k]=row
    for case in plan():
        row=index.get((case['scene'],0))
        if row is None or row.get('palette')!=case['palette'] or row.get('steps')!=126 or row.get('params')!=[.5,.5] or row.get('horizon_row')!=-1:
            raise ValueError('native oracle missing or wrong benchmark context')
    return manifest,dict(path=str(path),sha256=core.digest(path))

def cohort(value,package,case):
    if type(case.get('prepare_before_wait')) is not bool:raise ValueError('case prepare mode is not boolean')
    core.validate_cohort(dict(value,case=case),package)
    if value['begin'].get('prepare_before_wait') is not case['prepare_before_wait']:
        raise ValueError('bench_begin prepare mode mismatch')
    for sample in value['samples']:
        for field in ('main_render_us','worker_render_us','join_us','service_gap_us','service_us','compare_us','transfer_ownership_us','completion_observed_us'):
            if type(sample.get(field)) is not int or sample[field]<0:raise ValueError('missing/invalid phase '+field)
        if type(sample.get('prepare_us')) is not int or sample['prepare_us']<0:
            raise ValueError('missing/invalid prepare_us telemetry')
        if not case['prepare_before_wait'] and sample['prepare_us']!=0:
            raise ValueError('disabled preparation reported CPU prepare work')
    if value['end'].get('frame_hash_scope')!='post-window-software-raster':
        raise ValueError('unsupported software hash scope')
