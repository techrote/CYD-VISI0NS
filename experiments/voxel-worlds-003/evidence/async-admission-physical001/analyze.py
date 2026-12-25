"""Strict offline admission replay. Finite admission/scalar evidence, no FPS/pixels."""
import argparse
import csv
import json
from pathlib import Path
import admission_rig as rig

def analyze(path,p,installation):
    path=Path(path);data=json.loads((path/'results.json').read_text())
    rig.demand(data.get('outcome') in ('ADMISSION_PASS','NEGATIVE_CLOSED','STOPPED_RESOURCE_TREND'),'capture incomplete/uncertain')
    rig.demand(data.get('rig_installation')==installation,'installation binding differs')
    rig.demand(data.get('raw_uart_sha256')==rig.digest(path/'uart.jsonl'),'raw UART bytes changed')
    checked=rig.audit(data,p,rig.read_raw(path/'uart.jsonl'))
    rig.demand(checked['outcome']==data['outcome'],'saved outcome differs from replay')
    resources=[];jobs=[]
    for number,judgement in enumerate(checked['judgements']):
        for row in judgement.get('resources',[]):resources.append(dict(probe_index=number,**row))
        jobs.append(dict(probe_index=number,classification=judgement['classification'],**judgement.get('end',{})))
    return dict(**checked,package=p,installation=installation,results_sha256=rig.digest(path/'results.json'),
        uart_sha256=rig.digest(path/'uart.jsonl'),resources=resources,jobs=jobs,
        scalar_parameter_scope='Five-decimal status preserved; six-decimal saved-end agreement within5.6e-6, not raw float bits',
        restored_pixel_proof='NOT-MEASURED; even a later reinitializing bench would not establish restored first pixels',
        rtos_reclamation='NOT-PROVEN by the20ms observation or sparse heap samples')

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--capture',type=Path,required=True)
    parser.add_argument('--package',type=Path,required=True);parser.add_argument('--install-receipt',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
    p=rig.load_package(args.package);install=rig.core.verify_install(args.install_receipt,p)
    value=analyze(args.capture,p,install);args.output.mkdir(parents=True,exist_ok=False)
    for name in ('resources','jobs'):
        rows=value[name]
        if rows:
            fields=list(dict.fromkeys(key for row in rows for key in row))
            with (args.output/(name+'.csv')).open('x',newline='',encoding='utf-8') as stream:
                writer=csv.DictWriter(stream,fieldnames=fields);writer.writeheader();writer.writerows(rows)
    rig.atomic_json(args.output/'analysis.json',value)
    print(value['outcome']+'; offline exact protocol replay; no pixel/FPS claim')

if __name__=='__main__':main()
