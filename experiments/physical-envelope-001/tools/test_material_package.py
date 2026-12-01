"""Synthetic packaging regression tests; no target build or board access."""
import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock
import zipfile

import package_material_performance as package


class MaterialPackageEvidence(unittest.TestCase):
    def fixture(self, root):
        source = root / 'source'
        (source / 'src').mkdir(parents=True)
        (source / 'tools').mkdir()
        (source / 'platformio.ini').write_text('[env:cyd-materials-o3]\n')
        (source / 'src/main.cpp').write_text('// synthetic package fixture\n')
        (source / 'tools/identity.py').write_text('# synthetic package fixture\n')
        build = source / '.pio/build/cyd-materials-o3'
        build.mkdir(parents=True)
        source_digest, _ = package.source_inventory(source)
        (build / 'firmware.bin').write_bytes(b'SYNTHETIC_NOT_FIRMWARE\0' + source_digest.encode())
        (build / 'firmware.elf').write_bytes(b'SYNTHETIC_CURRENT_ELF')
        (build / 'firmware.map').write_text('synthetic map\n')
        baseline = root / 'baseline.elf'
        baseline.write_bytes(b'SYNTHETIC_BASELINE_ELF')
        log = root / 'build.log'
        log.write_text(
            'Processing cyd-materials-o3 (platform: espressif32; board: esp32dev)\n'
            'xtensa-esp32-elf-g++ -o .pio/build/cyd-materials-o3/src/main.cpp.o -c -O2 -O3 '
            '-DARDUINO_ARCH_ESP32 -DF_CPU=240000000L src/main.cpp\n'
            'xtensa-esp32-elf-g++ -o .pio/build/cyd-materials-o3/firmware.elf object.o\n'
            'RAM: used 120000 bytes from 327680 bytes\n'
            'Flash: used 510000 bytes from 3145728 bytes\n'
            '[SUCCESS]\n')
        core = root / 'pio-core'
        board = core / 'platforms/espressif32/boards/esp32dev.json'
        board.parent.mkdir(parents=True)
        board.write_text(json.dumps({'build': {'mcu': 'esp32', 'f_cpu': '240000000L'}}))
        output = root / 'output'
        args = ['package', '--root', str(source), '--environment', 'cyd-materials-o3',
                '--label', 'candidate', '--source-ref', 'a' * 40, '--build-log', str(log),
                '--baseline-elf', str(baseline), '--pio-core', str(core), '--output', str(output)]
        return source, baseline, log, output, args

    def run_package(self, args, baseline):
        prior = {'.iram0.text': {'bytes': 100, 'flags': 2, 'address': 0x40080000},
                 '.removed': {'bytes': 64, 'flags': 2, 'address': 0x3ffb0000}}
        current = {'.iram0.text': {'bytes': 120, 'flags': 2, 'address': 0x40080000},
                   '.added': {'bytes': 32, 'flags': 2, 'address': 0x3ffb0000}}
        with mock.patch.object(sys, 'argv', args), \
                mock.patch.object(package, 'sections', side_effect=lambda path: prior if path == baseline else current), \
                mock.patch.object(package.subprocess, 'check_output', return_value='xtensa-esp32-elf-g++ (GCC) 8.4.0\n'), \
                contextlib.redirect_stdout(io.StringIO()):
            package.main()

    def test_baseline_elf_is_retained_and_removed_section_is_counted(self):
        with tempfile.TemporaryDirectory() as directory:
            source, baseline, log, output, args = self.fixture(Path(directory))
            self.run_package(args, baseline)
            manifest = json.loads((output / 'build-manifest.json').read_text())
            self.assertEqual(manifest['baseline_elf_sha256'], package.digest(baseline.read_bytes()))
            self.assertEqual(manifest['baseline_elf_section_delta_bytes'],
                             {'.added': 32, '.iram0.text': 20, '.removed': -64})
            self.assertEqual(manifest['baseline_elf_alloc_sections']['.removed']['bytes'], 64)
            with zipfile.ZipFile(output / 'candidate-cyd-materials-o3-build.zip') as archive:
                self.assertEqual(archive.read('baseline-firmware.elf'), baseline.read_bytes())
            with zipfile.ZipFile(output / 'firmware-sources.zip') as archive:
                for name, digest in manifest['source_sha256'].items():
                    self.assertEqual(package.digest(archive.read(name)), digest)
                    self.assertEqual(archive.read(name), (source / name).read_bytes())

    def test_stale_source_identity_is_refused_before_output(self):
        with tempfile.TemporaryDirectory() as directory:
            source, baseline, log, output, args = self.fixture(Path(directory))
            (source / 'src/main.cpp').write_text('// changed after image creation\n')
            with self.assertRaisesRegex(ValueError, 'current source digest'):
                self.run_package(args, baseline)
            self.assertFalse(output.exists())

    def test_wrong_final_project_optimization_is_refused(self):
        with tempfile.TemporaryDirectory() as directory:
            source, baseline, log, output, args = self.fixture(Path(directory))
            log.write_text(log.read_text().replace('-O2 -O3 ', '-O3 -O2 '))
            with self.assertRaisesRegex(ValueError, 'optimization or target'):
                self.run_package(args, baseline)
            self.assertFalse(output.exists())

    def test_real_host_elf_is_not_accepted_as_xtensa(self):
        with self.assertRaisesRegex(ValueError, 'Xtensa'):
            package.sections(Path(sys.executable))


if __name__ == '__main__':
    unittest.main()
