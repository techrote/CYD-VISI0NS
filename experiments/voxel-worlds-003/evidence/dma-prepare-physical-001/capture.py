"""Strict same-image prepare off/on ABBA; only status/capture open COM28."""
import argparse
from datetime import datetime,timezone
import json
from pathlib import Path
import rig

def run(args,package,installation,native,native_record):
    legacy=rig.core.load_legacy()
    args.output.mkdir(parents=True,exist_ok=False)
    result=dict(schema=1,outcome='RUNNING',profile='dma-prepare-abba-001',
        target_mac=rig.core.MAC,source_tree_sha256=package['source_tree_sha256'],
        firmware_sha256=package['image_sha256'],rig_package=package,rig_installation=installation,
        native_oracles=native_record,rig_plan=rig.plan(),port='COM28',dtr=False,rts=False,
        started_utc=datetime.now(timezone.utc).isoformat(),samples_per_cohort=96,
        cohorts=[],invalid_attempts=[],scope='UART render/submit/transfer intervals; no optical/GRAM result')
    def save():
        (args.output/'results.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    save();link=None;in_bench=False;rid=50000
    try:
        link=legacy.Link('COM28',args.output/'uart.jsonl')
        bundle=link.status_bundle(rid);rid+=1;rig.identity(bundle,package)
        result['initial_status']=bundle;save()
        if args.command=='status':
            result['final_status']=bundle;result['outcome']='STATUS_VERIFIED';return
        for planned in result['rig_plan']:
            case=dict(planned)
            commands=('hud 0','cap 0','damage 0',f"transport {case['transport']}",
                'pipeline 16','parallel 1','compute 1','pause 0','horizon auto',
                f"scene {case['scene']}",'preset 0',f"palette {case['palette']}",
                'params 0.500000 0.500000',f"prepare {int(case['prepare_before_wait'])}")
            for command in commands:
                bundle=link.status_bundle(rid,command);rid+=1
                rig.identity(bundle,package,case['prepare_before_wait'] if command.startswith('prepare ') else None)
            case['seed']=bundle['status']['seed']
            case['telemetry_drops_baseline']=bundle['status']['telemetry_drops']
            start=len(link.records);in_bench=True
            try:
                value=link.bench(rid,case)
            finally:
                # Never send restoration/status into a cohort whose end is unknown.
                in_bench=not any(r.get('type')=='bench_end' and r.get('request_id')==rid for r in link.records[start:])
            rid+=1
            timed=link.records[start:]
            if any(r.get('type') in ('error','malformed_json','non_json') for r in timed):
                raise ValueError('bad UART row inside timed window')
            if sum(r.get('type')=='bench_begin' for r in timed)!=1 or sum(r.get('type')=='bench_end' for r in timed)!=1:
                raise ValueError('duplicate/missing benchmark boundary')
            rig.cohort(value,package,case)
            value['case']=case;value['configured_status']=bundle
            # Reuse the source/image-bound native oracle auditor immediately.
            rig.oracle_core.audit(dict(outcome='MEASURED',source_tree_sha256=package['source_tree_sha256'],
                firmware_sha256=package['image_sha256'],samples_per_cohort=96,cohorts=[value]),native)
            result['cohorts'].append(value);save()
            print(f"[{len(result['cohorts'])}/24] {case['scene']} {case['transport']} "
                f"prepare={int(case['prepare_before_wait'])} repeat={case['repeat']} "
                f"median={value['summary']['median_interval_us']}us p95={value['summary']['p95_interval_us']}us "
                f"max={value['summary']['max_interval_us']}us",flush=True)
        # Restore a modest capped native audition with baseline preparation off.
        for command in ('prepare 0','hud 0','cap 30','damage 0','transport window','pipeline 16',
                        'parallel 1','compute 1','horizon auto','scene stormglass-v2n-interleaved','preset 0','palette 2','pause 0'):
            bundle=link.status_bundle(rid,command);rid+=1;rig.identity(bundle,package,False)
        result['final_status']=bundle;result['outcome']='MEASURED'
    except Exception as error:
        result.update(outcome='FAILED_CAPTURE',error=f'{type(error).__name__}: {error}',benchmark_may_be_active=in_bench)
        # Failure evidence is retained. Recovery requires a fresh operator status check.
        raise
    finally:
        if link is not None:link.close()
        result['finished_utc']=datetime.now(timezone.utc).isoformat()
        result['tool_sha256']={p.resolve().relative_to(rig.ROOT).as_posix():rig.core.digest(p) for p in
            (Path(__file__),rig.HERE/'rig.py',Path(rig.core.__file__),Path(rig.raw_core.__file__),Path(rig.oracle_core.__file__),Path(legacy.__file__))}
        save()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('command',choices=('plan','status','capture'))
    p.add_argument('--package',type=Path,required=True)
    p.add_argument('--install-receipt',type=Path)
    p.add_argument('--oracle-manifest',type=Path)
    p.add_argument('--output',type=Path)
    args=p.parse_args();package=rig.core.load_package(args.package)
    installation=rig.core.verify_install(args.install_receipt,package) if args.install_receipt else None
    native,native_record=rig.oracles(args.oracle_manifest,package) if args.oracle_manifest else (None,None)
    if args.command=='plan':
        print(json.dumps(dict(scope='OFFLINE PLAN; no UART access',package=package,installation=installation,
            native_oracles=native_record,cohorts=24,timed_frames=2304,order='ABBA=off,on,on,off per scene/transport',cases=rig.plan()),indent=2));return
    if installation is None or args.output is None:p.error('status/capture require --install-receipt and new --output')
    if args.command=='capture' and native is None:p.error('capture requires freshly source/image-bound --oracle-manifest')
    args.output=args.output.resolve();run(args,package,installation,native,native_record)

if __name__=='__main__':main()
