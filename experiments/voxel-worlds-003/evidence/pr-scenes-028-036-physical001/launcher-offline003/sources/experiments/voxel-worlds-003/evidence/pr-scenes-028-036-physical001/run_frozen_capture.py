"""Snapshot exact host sources before a root-owned capture; reject changes at closure.

This launcher never opens UART itself. --plan-only runs the child's offline plan.
Ordinary invocation delegates to the existing guarded COM28 capture controller.
"""
from datetime import datetime,timezone
from pathlib import Path
import argparse,hashlib,json,signal,subprocess,sys
import pr_rig as rig
import capture,analyze

def digest(data):return hashlib.sha256(data).hexdigest()

def cleanup_child(process):
    """Bound ownership after a parent failure; never send a UART command."""
    result=dict(pid=process.pid,actions=[],exit_code=process.poll())
    if result['exit_code'] is not None:
        result['still_running']=False;return result
    for name,action,seconds in (
        ('interrupt',lambda:process.send_signal(signal.CTRL_BREAK_EVENT if sys.platform=='win32' else signal.SIGINT),3),
        ('terminate',process.terminate,3),('kill',process.kill,2)):
        attempt=dict(action=name);result['actions'].append(attempt)
        try:action()
        except OSError as error:attempt['signal_error']=repr(error)
        try:
            result['exit_code']=process.wait(timeout=seconds)
            result['still_running']=False;return result
        except subprocess.TimeoutExpired:attempt['wait_timed_out']=True
        except OSError as error:attempt['wait_error']=repr(error)
    result['exit_code']=process.poll();result['still_running']=result['exit_code'] is None
    return result

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tool-freeze',type=Path,required=True)
    parser.add_argument('--plan-only',action='store_true')
    args,forward=parser.parse_known_args()
    if not forward or forward[0]!='capture':parser.error('forward an explicit capture command and its guarded arguments')
    # Import the unchanged legacy link definition offline, before taking inventory.
    # Its constructor is called only by the child controller after identity gates.
    legacy=rig.core.load_legacy()
    files={Path(__file__).resolve(),rig.HERE/'catalog.json',rig.HERE/'SOURCE-LINEAGE.json',
           Path(legacy.__file__).resolve(),rig.ROOT/'tools/source_tree_fingerprint.py'}
    for module in tuple(sys.modules.values()):
        name=getattr(module,'__file__',None)
        if name:
            path=Path(name).resolve()
            if path.suffix=='.py' and path.is_relative_to(rig.ROOT):files.add(path)
    out=args.tool_freeze.resolve();out.mkdir(parents=True,exist_ok=False)
    before={}
    for path in sorted(files):
        stat_before=path.stat();data=path.read_bytes();stat_after=path.stat()
        rig.demand((stat_before.st_mtime_ns,stat_before.st_size)==(stat_after.st_mtime_ns,stat_after.st_size),'source changed during snapshot')
        name=path.relative_to(rig.ROOT).as_posix();target=out/'sources'/name
        target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
        before[name]=dict(sha256=digest(data),bytes=len(data),mtime_ns=stat_after.st_mtime_ns)
    command=[sys.executable,str(rig.HERE/'capture.py'),*forward]
    if args.plan_only:command[2]='plan'
    receipt=dict(outcome='RUNNING',scope='Prelaunch exact host-source snapshot and postexit stability; child retains physical gates',
        started_utc=datetime.now(timezone.utc).isoformat(),command=command,offline_plan_only=args.plan_only,
        python_executable=sys.executable,python_version=sys.version,python_executable_sha256=digest(Path(sys.executable).read_bytes()),
        firmware_fingerprint_before=rig.native_helpers.load_fingerprint(),files=before)
    def save():rig.atomic_json(out/'receipt.json',receipt)
    save()
    process=None
    try:
        with (out/'child-output.log').open('x',encoding='utf-8',newline='\n') as log:
            process=subprocess.Popen(command,cwd=rig.ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,bufsize=1,
                creationflags=subprocess.CREATE_NEW_PROCESS_GROUP if sys.platform=='win32' else 0)
            try:
                for line in process.stdout:
                    log.write(line);log.flush()
                    if not args.plan_only:print(line,end='',flush=True)
            finally:
                if process.stdout:process.stdout.close()
            code=process.wait()
        changed=[]
        for name,record in before.items():
            path=rig.ROOT/name
            if not path.is_file() or digest(path.read_bytes())!=record['sha256'] or path.stat().st_mtime_ns!=record['mtime_ns']:changed.append(name)
        after=rig.native_helpers.load_fingerprint()
        receipt.update(child_exit_code=code,changed_sources=changed,firmware_fingerprint_after=after,
                       child_output_sha256=digest((out/'child-output.log').read_bytes()))
        rig.demand(not changed,'host source changed during child capture; preserve result as unqualified')
        rig.demand(after==tuple(receipt['firmware_fingerprint_before']),'firmware input fingerprint changed during capture')
        rig.demand(code==0,'child capture failed; no retry or restoration sent')
        receipt['outcome']='OFFLINE_PLAN_AND_SOURCE_FREEZE_PASS' if args.plan_only else 'CAPTURE_AND_SOURCE_FREEZE_PASS'
    except BaseException as error:
        cleanup=cleanup_child(process) if process is not None else None
        receipt.update(outcome='FAILED_NO_RETRY',error=f'{type(error).__name__}: {error}',child_cleanup=cleanup,
                       protocol_closure_uncertain=process is not None,
                       recovery='No retry/restoration. Confirm child exit, then obtain a fresh non-reset identity/status before further UART use.')
        raise
    finally:
        receipt['finished_utc']=datetime.now(timezone.utc).isoformat();save()
    print(receipt['outcome']+'; '+str(len(before))+' exact source artifacts retained')

if __name__=='__main__':main()
