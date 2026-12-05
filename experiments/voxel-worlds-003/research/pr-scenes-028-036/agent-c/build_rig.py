"""Derive NEW campaign tools; original frozen contracts stay unchanged."""
from pathlib import Path
ROOT=Path('C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001')
OLD=ROOT/'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001'
OUT=ROOT/'experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001'
def change(text,old,new):
 if old not in text:raise ValueError('missing frozen anchor '+old[:90])
 return text.replace(old,new)
def main():
 text=(OLD/'capture.py').read_text()
 text=change(text,'import batch_rig as rig','import pr_rig as rig')
 text=change(text,"return link.wait(complete,180,'complete batch '+profile+' window')","value=link.wait(complete,240,'complete PR '+profile+' window');rig.demand(not link.buffer,'partial UART after timed closure');return value")
 text=change(text,"if any(r.get('type')", "if len(rows)>102 or any(r.get('type')")
 text=change(text,'rig_plan=rig.plan(args.profile)','repeats=args.repeats,catalog_sha256=rig.digest(rig.HERE/"catalog.json"),rig_plan=rig.plan(args.profile,args.repeats)')
 text=change(text,"link=legacy.Link('COM28'","link=rig.link_class()('COM28'")
 text=change(text,"bundle=query('palette '+str(case['palette']),{'palette':case['palette']})","query('preset '+str(case['preset']),{'preset':case['preset'],'x':.5,'y':.5})\n            bundle=query('palette '+str(case['palette']),{'palette':case['palette']})")
 text=change(text,"preset=0,model='default',x=.5,y=.5))","preset=0,seed=case['seed'],model='default',x=.5,y=.5))")
 text=change(text,"case.update(seed=bundle['status']['seed'],telemetry_drops_baseline=", "rig.demand(bundle['status']['seed']==case['seed'],'reviewed seed differs')\n            case.update(telemetry_drops_baseline=")
 text=change(text,"'bench 96' if args.profile=='fixed' else 'trace 96'","'bench 96' if rig.protocol(args.profile)=='fixed' else 'trace 96'")
 text=change(text,'value=timed(link,rid,args.profile)','value=timed(link,rid,rig.protocol(args.profile))')
 text=change(text,"result['cohorts'].append(value);save()","result['cohorts'].append(value);previous=value['post_status'];save()")
 first=text.index("        for command,changes in (('benchsteps 1'");last=text.index("        result['outcome']=",first)
 text=text[:first]+"        result['final_status']=previous\n"+text[last:]
 text=change(text,"'MEASURED' if args.profile=='fixed'","'MEASURED' if rig.protocol(args.profile)=='fixed'")
 text=change(text,"choices=('fixed','trace'),default='fixed'","choices=('smoke','fixed','trace'),default='smoke'")
 text=change(text,"p.add_argument('--package',type=Path,required=True);p.add_argument('--install-receipt',type=Path,required=True)","p.add_argument('--repeats',type=int,default=1)\n    p.add_argument('--package',type=Path);p.add_argument('--install-receipt',type=Path)")
 text=change(text,"args=p.parse_args();package=rig.core.load_package(args.package);installation=rig.core.verify_install(args.install_receipt,package)","args=p.parse_args();package=rig.load_package(args.package) if args.package else None\n    installation=rig.core.verify_install(args.install_receipt,package) if args.install_receipt and package else None")
 first=text.index("    if args.profile=='fixed' and index is not None:");last=text.index("    if args.profile=='trace' and args.oracle_manifest",first)
 text=text[:first]+'''    if rig.protocol(args.profile)=='fixed' and index is not None:
        rig.demand(native.get('profile')=='fixed','fixed native profile required')
        for case in rig.plan(args.profile,args.repeats):
            rig.demand(rig.oracle_key(case['scene'],case['preset'],case['palette'],case['seed'],126) in index,'missing126-step native coverage')
'''+text[last:]
 text=change(text,'len(rig.plan(args.profile))','len(rig.plan(args.profile,args.repeats))')
 text=change(text,'cases=rig.plan(args.profile)','cases=rig.plan(args.profile,args.repeats)')
 text=change(text,"if args.output is None:p.error('status/capture require fresh --output')","if package is None or installation is None or args.output is None:p.error('new package/retained install/fresh output required')")
 text=change(text,"args.profile=='fixed' and index is None","rig.protocol(args.profile)=='fixed' and index is None")
 text=change(text,"args.output=args.output.resolve();run(args,package,installation,index,native_record)","args.output=args.output.resolve();run(args,package,installation,index,native_record)\n    if args.command=='capture':\n        import analyze\n        data=json.loads((args.output/'results.json').read_text())\n        analyze.structure(data,package,rig.raw_uart(args.output/'uart.jsonl',args.profile))")
 (OUT/'capture.py').write_text(text,encoding='utf-8',newline='\n')
 print('Derived capture; original unchanged')
if __name__=='__main__':main()
