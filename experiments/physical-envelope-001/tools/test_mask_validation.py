"""Host-only mask evidence and LCD readback validation, with negative cases."""
from contextlib import redirect_stdout
from io import StringIO
import hashlib
import itertools
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import capture
import mask_report


def memory(layers, stage):
    return f'MASK_MEMORY,stage={stage},layers={layers},plane_bytes=9600,payload_bytes={int(layers)*9600 if stage=="allocated" else 0},free=100000,largest=90000'


def fixture(command):
    lines=['BEGIN,'+command]
    if command=='MASKSTRESS':
        lines[0]+= ',seconds=1,rows=8,method=fast_wire'
        lines += [memory('1','allocated'), memory('1','released'), 'MASKSTRESS_END,elapsed_us=1000100,frames=30,stopped=0,heap_ok=1']
        lines += [f'MASKSTRESS_LAYER,layers={layers},frames={30 if layers=="1" else 0}' for layers in capture.MASK_LAYERS]
    else:
        if command=='MASKKERNELS':
            lines.append('MASK_KERNEL_CONTEXT,tile_x=0,tile_y=112,sizes=8:16,mask_frame_bytes=9600,generation=full_planes,apply=precomputed_base_and_planes,samples=256,repetitions=3,warmups=3')
        if command=='MASKFRAMES':
            lines.append('MASK_CONTEXT,width=320,height=240,bytes=153600,mask_frame_bytes=9600,layer_counts=1:2:4:8,rows=8,mode=3,worker_stack_bytes=3072,worker_policy=split-fastwire,foreground_core=1,methods=reference_wire:fast_wire,fill=included,samples=40,repetitions=3,warmups=3')
        for layers in capture.MASK_LAYERS:
            lines.append(memory(layers,'allocated'))
            if command=='MASKKERNELS':
                for rep in ('0','1','2'):
                    lines += [','.join(('MGR','mask-fill',layers,'0',rep,'256',*(['100']*256))), f'MASK_GEN_HASH,mask-fill,{layers},0,{rep},12345678']
                for method,size,rep in itertools.product(capture.MASK_METHODS,('0','1'),('0','1','2')):
                    lines += [','.join(('MKR',method,layers,size,rep,'256',*(['100']*256))), f'MASK_KERNEL_HASH,{method},{layers},{size},{rep},12345678']
            elif command=='MASKFRAMES':
                for method,strategy,rep in itertools.product(capture.MASK_METHODS,('0','1'),('0','1','2')):
                    for tag in ('MFR','MFC','MFU','MFW','MFI'):
                        lines.append(','.join((tag,method,layers,strategy,rep,'40',*(['32000']*40))))
                    lines.append(f'MASK_FRAME_HASH,{method},{layers},{strategy},{rep},12345678')
            lines.append(memory(layers,'released'))
        if command=='MASKCHECK':
            lines.append('MASKCHECK_RESULT,PASS,pixels=1536000,scope=full_logical_frames_before_dma')
    lines.append('END,'+command)
    return lines


def snapshot():
    # Four distinguishable RGB565 colours, native little-endian FNV contract.
    values=(0xf800,0x07e0,0x001f,0xffff)*80
    data=b''.join(value.to_bytes(2,'little') for value in values)*240
    hash_value=2166136261
    for byte in data: hash_value=((hash_value^byte)*16777619)&0xffffffff
    return (['BEGIN,SNAP,scene=mask-8,frame=17,width=320,height=240,format=rgb565,source=lcd-gram']
            + [f'LCDROW,{y},'+''.join(f'{v:04x}' for v in values) for y in range(240)]
            + [f'SNAP_RESULT,PASS,rows=240,pixels=76800,fnv32={hash_value:08x}','END,SNAP']),data


class MaskValidationTest(unittest.TestCase):
    def rejects(self,command,lines):
        with self.assertRaises((RuntimeError,ValueError,KeyError)):
            capture.validate_mask_records(command,lines)

    def test_complete_grids_and_short_stress(self):
        for command in capture.MASK_COMMANDS:
            capture.validate_mask_records(command,fixture(command))

    def test_missing_duplicate_wrong_n_and_hash(self):
        for command,tag in (('MASKKERNELS','MGR'),('MASKKERNELS','MKR'),('MASKFRAMES','MFU'),('MASKFRAMES','MFI')):
            original=fixture(command)
            indices=[i for i,s in enumerate(original) if s.startswith(tag+',')]
            for mutation in ('missing','duplicate','n'):
                lines=original[:]
                if mutation=='missing': lines.pop(indices[0])
                elif mutation=='duplicate': lines[indices[1]]=lines[indices[0]]
                else:
                    cells=lines[indices[0]].split(','); cells[5]=str(int(cells[5])-1)
                    lines[indices[0]]=','.join(cells[:-1])
                self.rejects(command,lines)
        for command,tag in (('MASKKERNELS','MASK_KERNEL_HASH,mask-fast,'),('MASKFRAMES','MASK_FRAME_HASH,mask-fast,')):
            lines=fixture(command); index=next(i for i,s in enumerate(lines) if s.startswith(tag))
            lines[index]=lines[index][:-8]+'87654321'; self.rejects(command,lines)

    def test_memory_ownership_payload_and_coverage(self):
        lines=fixture('MASKKERNELS')
        self.rejects('MASKKERNELS',[s for s in lines if not s.startswith('MASK_MEMORY,stage=released,layers=8,')])
        self.rejects('MASKKERNELS',[s.replace('payload_bytes=76800','payload_bytes=76801') for s in lines])
        self.rejects('MASKCHECK',[s.replace('pixels=1536000','pixels=76800') for s in fixture('MASKCHECK')])

    def test_boundaries_and_stress(self):
        lines=fixture('MASKFRAMES'); index=next(i for i,s in enumerate(lines) if s.startswith('MFW,'))
        line=lines.pop(index); lines.insert(0,line); self.rejects('MASKFRAMES',lines)
        for before,after in (('heap_ok=1','heap_ok=0'),('elapsed_us=1000100','elapsed_us=100'),('frames=30','frames=31')):
            lines=fixture('MASKSTRESS')
            if before=='frames=30':
                lines=[s.replace(before,after) if s.startswith('MASKSTRESS_LAYER,') else s for s in lines]
            else: lines=[s.replace(before,after) for s in lines]
            self.rejects('MASKSTRESS',lines)
        self.rejects('MASKSTRESS 2',fixture('MASKSTRESS'))

    def test_snapshot_bytes_hash_context_and_rows(self):
        lines,data=snapshot()
        self.assertEqual(capture.validate_snapshot_records('SNAP mask-8',lines)[1],data)
        for mutation in ('missing','duplicate','hash','hex','context'):
            bad=lines[:]
            if mutation=='missing': bad.pop(5)
            elif mutation=='duplicate': bad[5]=bad[4]
            elif mutation=='hash': bad[-2]=bad[-2][:-8]+'12345678'
            elif mutation=='hex': bad[3]=bad[3][:-1]+'z'
            else: bad[0]=bad[0].replace('frame=17','frame=18')
            with self.assertRaises(RuntimeError): capture.validate_snapshot_records('SNAP mask-8',bad)

    def make_capture(self,directory,note,rows=8):
        directory.mkdir()
        commands=['REBOOT','MASKCHECK','MASKKERNELS','MASKFRAMES','MASKSTRESS 1','MASKCHECK']
        lines=['READY','NOTE,synthetic='+note]
        for command in commands[1:]: lines.extend(fixture(command.split()[0]))
        raw=('\n'.join(lines)+'\n').replace('rows=8',f'rows={rows}').encode()
        receipt={'status':'complete','commands':commands,'completed':commands,'serial_rx_sha256':hashlib.sha256(raw).hexdigest(),
                 'firmware_sha256':'f'*64,'identity':'synthetic-no-hardware','provenance':'synthetic-source'}
        (directory/'receipt.json').write_text(json.dumps(receipt)); (directory/'serial-rx.bin').write_bytes(raw)
        return directory

    def run_report(self,paths,output):
        argv=['mask_report.py','--output',str(output)]
        for path in paths: argv+=['--capture',str(path)]
        with patch.object(sys,'argv',argv),redirect_stdout(StringIO()): mask_report.main()

    def test_report_membership_order_and_exports(self):
        valid=['REBOOT','MASKCHECK','MASKKERNELS','MASKFRAMES']
        mask_report.validate_order(valid)
        for bad in (valid[1:]+['REBOOT'], ['REBOOT','MASKKERNELS','MASKCHECK','MASKFRAMES'],
                    ['REBOOT','MASKCHECK','MASKKERNELS','ROWS 16','MASKFRAMES'],
                    ['REBOOT','MASKCHECK','MASKKERNELS','COMPSTRESS 1','MASKFRAMES']):
            with self.assertRaises(RuntimeError): mask_report.validate_order(bad)
        with tempfile.TemporaryDirectory(prefix='visions-mask-host-') as temporary:
            root=Path(temporary); first=self.make_capture(root/'first','first'); second=self.make_capture(root/'second','second')
            self.assertEqual(len(mask_report.load_capture(first)[3]),100)
            self.run_report([first,second],root/'report')
            self.assertEqual(len((root/'report'/'summary.csv').read_text().splitlines()),101)
            self.assertIn('MFU is included', (root/'report'/'report.md').read_text())
            with self.assertRaises(RuntimeError): self.run_report([first,first],root/'duplicate')
            different=self.make_capture(root/'different','different',16)
            with self.assertRaises(RuntimeError): self.run_report([first,different],root/'mixed')
            (second/'serial-rx.bin').write_bytes(b'corrupt')
            with self.assertRaises(RuntimeError): mask_report.load_capture(second)


if __name__=='__main__': unittest.main()
