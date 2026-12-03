import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import capture


HASHES = capture.MATERIAL_FRAME17_HASHES


class MaterialEvidenceTests(unittest.TestCase):
    def test_frozen_target_hash_block(self):
        lines = [
            'BEGIN,MATERIALCHECK',
            'MATERIAL_CONTEXT,width=320,height=240,rows=8,mode=2,tick=17,format=rgb565,output=direct,scope=repeatability_and_full_frame_hash',
        ]
        for name, digest in HASHES.items():
            lines.append(f'MATERIAL_HASH,{name},tick=17,fnv32={digest},replay={digest},next=00000001,stable=1,animated=1')
        lines += ['MATERIALCHECK_RESULT,PASS,effects=24,active_cache_payload_bytes=82357,extended_workspace_bytes=9882,heap_ok=1',
                  'END,MATERIALCHECK']
        capture.validate_material_records('MATERIALCHECK', lines)
        lines[2] = lines[2].replace(HASHES['fire'], '00000000')
        with self.assertRaises(RuntimeError):
            capture.validate_material_records('MATERIALCHECK', lines)

    def test_complete_timing_grid(self):
        lines = [
            'BEGIN,MATERIALFRAMES',
            'MATERIAL_FRAMES_CONTEXT,width=320,height=240,rows=8,mode=2,effects=24,samples=40,repetitions=3,warmups=3,timing=prepare|raster|submit_wait|total|completion_interval,interval_includes_yield=1,output=native_rgb565,pipeline=pingpong,worker=0',
        ]
        for name in capture.MATERIAL_NAMES:
            for rep in range(3):
                samples = ','.join(['500'] * 40)
                lines.append(f'MFT,{name},0,0,{rep},40,{samples}')
                lines.append(f'MFP,{name},0,0,{rep},40,' + ','.join(['10'] * 40))
                lines.append(f'MFR,{name},0,0,{rep},40,' + ','.join(['300'] * 40))
                lines.append(f'MFW,{name},0,0,{rep},40,' + ','.join(['190'] * 40))
                lines.append(f'MFI,{name},0,0,{rep},40,' + ','.join(['1000'] * 40))
                lines.append(f'MATERIAL_FRAME_HASH,{name},rep={rep},tick={56 + rep * 43},fnv32={HASHES[name]}')
        lines += [
            'MATERIAL_HEAP,integrity=1,free=240000,largest=110000,min_free=230000,free_before=240000,largest_before=110000',
            'END,MATERIALFRAMES',
        ]
        capture.validate_material_records('MATERIALFRAMES', lines)
        bad = lines.copy()
        bad[2] = bad[2].replace(',500', ',0', 1)
        with self.assertRaises(RuntimeError):
            capture.validate_material_records('MATERIALFRAMES', bad)

    def test_stress_heap_result(self):
        lines = [
            'BEGIN,MATERIALSTRESS',
            'MATERIALSTRESS,elapsed_ms=60000,frames=90,effect=fire,free=240000,largest=110000,min_free=230000,heap_ok=1',
            'MATERIALSTRESS_END,frames=90,elapsed_us=60000000,stopped=0,free_before=240000,free_after=240000,largest_before=110000,largest_after=110000,min_free=230000,heap_ok=1',
            'END,MATERIALSTRESS',
        ]
        capture.validate_material_records('MATERIALSTRESS 60', lines)
        lines[2] = lines[2].replace('heap_ok=1', 'heap_ok=0')
        with self.assertRaises(RuntimeError):
            capture.validate_material_records('MATERIALSTRESS 60', lines)


if __name__ == '__main__':
    unittest.main()
