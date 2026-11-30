"""Host-only screenshot byte/row ordering and failure checks."""
import contextlib
import hashlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from PIL import Image
from screenshots import decode


class Screenshots(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(); self.root=Path(self.temp.name)
        colors=[0xf800,0x07e0,0x001f,0xffff]+[0]*316
        self.data=b''.join(v.to_bytes(2,'little') for v in colors)*240
        fnv=2166136261
        for byte in self.data: fnv=((fnv^byte)*16777619)&0xffffffff
        self.lines=['BEGIN,SNAP,scene=dual-field,frame=17,width=320,height=240,format=rgb565,source=lcd-gram']
        self.lines+=['LCDROW,'+str(y)+','+''.join(f'{v:04x}' for v in colors) for y in range(240)]
        self.lines+=[f'SNAP_RESULT,PASS,rows=240,pixels=76800,fnv32={fnv:08x}','END,SNAP']
    def tearDown(self): self.temp.cleanup()
    def replay(self):
        raw=('\n'.join(self.lines)+'\n').encode()
        (self.root/'serial-rx.bin').write_bytes(raw)
        receipt={'status':'complete','commands':['SNAP dual-field 17'],'completed':['SNAP dual-field 17'],
                 'serial_rx_sha256':hashlib.sha256(raw).hexdigest(),'firmware_sha256':'test-image',
                 'identity':'test','provenance':'test'}
        (self.root/'receipt.json').write_text(json.dumps(receipt))
        with contextlib.redirect_stdout(io.StringIO()): return decode(self.root,self.root/'screen.png')
    def test_colors_and_bytes(self):
        self.replay()
        with Image.open(self.root/'screen.png') as image:
            self.assertEqual(image.size,(320,240))
            self.assertEqual([image.getpixel((x,0)) for x in range(4)],[(255,0,0),(0,255,0),(0,0,255),(255,255,255)])
        self.assertEqual((self.root/'screen.rgb565le').read_bytes(),self.data)
    def test_missing_row(self):
        self.lines.pop(2)
        with self.assertRaises(ValueError): self.replay()
    def test_duplicate_row(self):
        self.lines.insert(2,self.lines[1])
        with self.assertRaises(ValueError): self.replay()
    def test_checksum(self):
        self.lines[-2]=self.lines[-2][:-8]+'00000000'
        with self.assertRaises(ValueError): self.replay()
    def test_missing_completion(self):
        self.lines.pop()
        with self.assertRaises(ValueError): self.replay()


if __name__=='__main__': unittest.main()
