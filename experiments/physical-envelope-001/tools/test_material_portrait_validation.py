"""Portrait snapshot parser/decoder tests; these never access COM28."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from capture import validate_material_records, validate_snapshot_records
from screenshots import decode


def snapshot_records(width, height, orientation, rotation, scene_override=None):
    rows = []
    raw = bytearray()
    for y in range(height):
        payload = []
        for x in range(width):
            pixel = (x * 37 + y * 101) & 0xffff
            payload.append(f'{pixel:04x}')
            raw.extend((pixel & 255, pixel >> 8))
        rows.append(f'LCDROW,{y},{"".join(payload)}')
    value = 2166136261
    for byte in raw:
        value = ((value ^ byte) * 16777619) & 0xffffffff
    scene = scene_override or ('fire' if orientation != 'landscape' else 'dual-field')
    return scene, raw, [
        f'BEGIN,SNAP,scene={scene},frame=17,width={width},height={height},orientation={orientation},rotation={rotation},format=rgb565,source=lcd-gram',
        *rows,
        f'SNAP_RESULT,PASS,rows={height},pixels={width * height},fnv32={value:08x}',
        'END,SNAP',
    ]


class PortraitSnapshotValidation(unittest.TestCase):
    def test_portrait_rotation_zero_and_two(self):
        for orientation, rotation in [('portrait', 0), ('portrait-flipped', 2)]:
            scene, expected, records = snapshot_records(240, 320, orientation, rotation)
            fields, pixels = validate_snapshot_records(
                f'SNAP {scene} 17 {orientation}', records)
            self.assertEqual(fields['rotation'], str(rotation))
            self.assertEqual(pixels, bytes(expected))

    def test_legacy_landscape_context_and_payload(self):
        scene, expected, records = snapshot_records(320, 240, 'landscape', 5)
        # Legacy LCD snapshot records omitted orientation and rotation.
        records[0] = records[0].replace(',orientation=landscape,rotation=5', '')
        fields, pixels = validate_snapshot_records(f'SNAP {scene} 17', records)
        self.assertNotIn('orientation', fields)
        self.assertEqual(pixels, bytes(expected))

    def test_wrong_portrait_width_and_rotation_are_rejected(self):
        _, _, records = snapshot_records(240, 320, 'portrait', 0)
        broken = list(records)
        broken[1] = broken[1][:-4]
        with self.assertRaises(RuntimeError):
            validate_snapshot_records('SNAP fire 17 portrait', broken)
        _, _, records = snapshot_records(240, 320, 'portrait', 2)
        with self.assertRaises(RuntimeError):
            validate_snapshot_records('SNAP fire 17 portrait', records)

    def test_single_stream_steam_snapshot_requires_portrait(self):
        scene, expected, records = snapshot_records(
            240, 320, 'portrait', 0, scene_override='steam-single')
        fields, pixels = validate_snapshot_records(
            'SNAP steam-single 17 portrait', records)
        self.assertEqual(fields['scene'], 'steam-single')
        self.assertEqual(pixels, bytes(expected))
        _, _, landscape = snapshot_records(
            320, 240, 'landscape', 5, scene_override='steam-single')
        with self.assertRaises(RuntimeError):
            validate_snapshot_records('SNAP steam-single 17 landscape', landscape)

    def test_fullscreen_vapour_snapshots_require_portrait(self):
        for scene in ('smoke-fullscreen', 'steam-fullscreen',
                      'smoke-fullscreen-static', 'steam-fullscreen-static',
                      'smoke-fullscreen-no-pan', 'steam-fullscreen-no-pan'):
            _, expected, portrait = snapshot_records(
                240, 320, 'portrait', 0, scene_override=scene)
            fields, pixels = validate_snapshot_records(
                f'SNAP {scene} 17 portrait', portrait)
            self.assertEqual(fields['scene'], scene)
            self.assertEqual(pixels, bytes(expected))
            _, _, landscape = snapshot_records(
                320, 240, 'landscape', 5, scene_override=scene)
            with self.assertRaises(RuntimeError):
                validate_snapshot_records(f'SNAP {scene} 17 landscape', landscape)

    def test_material_portrait_target_oracle_contract(self):
        expected = {'fire': '185a2e02', 'smoke': 'ab05705a', 'steam': 'e10308e5'}
        records = [
            'BEGIN,MATERIALPORTRAITCHECK',
            'MATERIAL_PORTRAIT_CONTEXT,width=240,height=320,rows=8,format=rgb565,output=direct,scenes=fire|smoke|steam,rotations=0|2,geometry=native_portrait',
        ]
        for scene, value in expected.items():
            records.append(f'MATERIAL_PORTRAIT_HASH,{scene},width=240,height=320,tick=17,rotation0={value},rotation2={value},replay={value},next=00000001,stable=1,animated=1')
        records += ['MATERIALPORTRAITCHECK_RESULT,PASS,scenes=3,heap_ok=1', 'END,MATERIALPORTRAITCHECK']
        validate_material_records('MATERIALPORTRAITCHECK', records)

    def test_decoder_writes_native_portrait_dimensions(self):
        scene, raw_bytes, records = snapshot_records(240, 320, 'portrait', 0)
        raw = ('\n'.join(records) + '\n').encode('ascii')
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            capture = root / 'capture'
            capture.mkdir()
            (capture / 'serial-rx.bin').write_bytes(raw)
            receipt = {
                'status': 'complete', 'commands': [f'SNAP {scene} 17 portrait'],
                'completed': [f'SNAP {scene} 17 portrait'],
                'serial_rx_sha256': hashlib.sha256(raw).hexdigest(),
                'firmware_sha256': 'f' * 64, 'identity': {}, 'provenance': {},
            }
            (capture / 'receipt.json').write_text(json.dumps(receipt))
            output = root / 'fire.png'
            metadata = decode(capture, output)
            from PIL import Image
            with Image.open(output) as image:
                self.assertEqual(image.size, (240, 320))
            self.assertEqual(Path(output.with_suffix('.rgb565le')).read_bytes(), bytes(raw_bytes))
            self.assertEqual(metadata['context']['rotation'], '0')

    def test_decoder_selects_scene_from_multi_snapshot_capture(self):
        _, _, steam = snapshot_records(240, 320, 'portrait', 0, scene_override='steam')
        _, expected, single = snapshot_records(240, 320, 'portrait', 0, scene_override='steam-single')
        raw = ('\n'.join(steam + single) + '\n').encode('ascii')
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            capture = root / 'capture'
            capture.mkdir()
            (capture / 'serial-rx.bin').write_bytes(raw)
            commands = ['SNAP steam 17 portrait', 'SNAP steam-single 17 portrait']
            receipt = {
                'status': 'complete', 'commands': commands, 'completed': commands,
                'serial_rx_sha256': hashlib.sha256(raw).hexdigest(),
                'firmware_sha256': 'f' * 64, 'identity': {}, 'provenance': {},
            }
            (capture / 'receipt.json').write_text(json.dumps(receipt))
            output = root / 'steam-single.png'
            metadata = decode(capture, output, scene='steam-single')
            self.assertEqual(metadata['context']['scene'], 'steam-single')
            self.assertEqual(Path(output.with_suffix('.rgb565le')).read_bytes(), bytes(expected))

    def test_comparator_uses_portrait_native_reference(self):
        repository = Path(__file__).resolve().parents[1]
        reference = (repository / 'evidence/material-native-portrait-001/fire-t017.rgb565le').read_bytes()
        rows = []
        value = 2166136261
        for byte in reference:
            value = ((value ^ byte) * 16777619) & 0xffffffff
        for y in range(320):
            line = []
            for x in range(240):
                offset = (y * 240 + x) * 2
                pixel = reference[offset] | (reference[offset + 1] << 8)
                line.append(f'{pixel:04x}')
            rows.append(f'LCDROW,{y},{"".join(line)}')
        records = [
            'BEGIN,SNAP,scene=fire,frame=17,width=240,height=320,orientation=portrait,rotation=0,format=rgb565,source=lcd-gram',
            *rows,
            f'SNAP_RESULT,PASS,rows=320,pixels=76800,fnv32={value:08x}',
            'END,SNAP',
        ]
        raw = ('\n'.join(records) + '\n').encode('ascii')
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            capture = root / 'capture'
            capture.mkdir()
            (capture / 'serial-rx.bin').write_bytes(raw)
            receipt = {
                'status': 'complete', 'commands': ['SNAP fire 17 portrait'],
                'completed': ['SNAP fire 17 portrait'],
                'serial_rx_sha256': hashlib.sha256(raw).hexdigest(),
                'firmware_sha256': 'f' * 64, 'identity': {}, 'provenance': {},
            }
            (capture / 'receipt.json').write_text(json.dumps(receipt))
            output = capture / 'fire.png'
            metadata = decode(capture, output)
            (capture / 'index.json').write_text(json.dumps([metadata]))
            subprocess.run([sys.executable, str(repository / 'tools/compare_screenshots.py'),
                            str(capture)], cwd=repository, check=True, capture_output=True, text=True)
            comparison = json.loads((capture / 'comparison.json').read_text())
            self.assertEqual(comparison['different_pixels'], 0)
            self.assertEqual(comparison['results'][0]['width'], 240)
            self.assertEqual(comparison['results'][0]['height'], 320)
            from PIL import Image
            with Image.open(capture / 'gallery.png') as image:
                self.assertEqual(image.size, (960, 382))


if __name__ == '__main__':
    unittest.main()
