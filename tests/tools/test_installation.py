"""Owner installer order and rejection tests. Every device call is a fake."""
import contextlib
import hashlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tools"))
from evaluate import checked_installation, flash_app

MAC="aa:bb:cc:00:11:22"
SHA="123456789abc"+"d"*28
LAYOUT=((0x1000,"bootloader.bin"),(0x8000,"partitions.bin"),(0xe000,"boot_app0.bin"),(0x10000,"firmware.bin"))

def package(folder):
    images=folder/"firmware";images.mkdir(parents=True)
    manifest={"source_commit":SHA,"source_dirty":False,
        "hardware":{"board":"ESP32-2432S028R","flash_bytes":4194304,"requires_psram":False},
        "installation_images":[{"offset":offset,"file":"firmware/"+name} for offset,name in LAYOUT],"files":{}}
    for _,name in LAYOUT:
        # Deliberately synthetic bytes; these fixtures can never program a board.
        data=("VISIONS_BUILD:"+SHA[:12]+":clean").encode() if name=="firmware.bin" else (name+" fixture").encode()
        (images/name).write_bytes(data)
        manifest["files"]["firmware/"+name]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":len(data)}
    (folder/"manifest.json").write_text(json.dumps(manifest))
    return manifest

class InstallationTests(unittest.TestCase):
    def test_package_regions_and_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);manifest=package(root)
            self.assertEqual([p[0] for p in checked_installation(root,True)[1]],[0x1000,0x8000,0xe000,0x10000])
            self.assertEqual([p[0] for p in checked_installation(root,False)[1]],[0x10000])
            for change in (lambda m:m.update(source_dirty=True),lambda m:m["hardware"].update(board="ESP32-S3"),
                           lambda m:m["installation_images"][0].update(offset=0)):
                candidate=json.loads(json.dumps(manifest));change(candidate);(root/"manifest.json").write_text(json.dumps(candidate))
                with self.assertRaises(ValueError):checked_installation(root,True)
            (root/"manifest.json").write_text(json.dumps(manifest));(root/"firmware/firmware.bin").write_bytes(b"corrupted")
            with self.assertRaises(ValueError):checked_installation(root,True)

    def run_fake(self, full=False, table_matches=True, incomplete=False, changed_mac=False, allow=True):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);candidate=root/"package";package(candidate)
            args=SimpleNamespace(package=candidate,backup=root/"backup",expected_mac=MAC,port="FAKE-PORT",allow_system_images=allow)
            calls=[];identities=0
            def fake(port,*commands,before="default_reset"):
                nonlocal identities
                self.assertEqual(port,"FAKE-PORT")
                # First identity probe may enter the ROM loader. All later
                # calls must keep it there, including the second identity.
                self.assertEqual(before,"default_reset" if not calls else "no_reset")
                calls.append(commands)
                operation=commands[0]
                if operation=="read_mac":
                    identities+=1
                    return "MAC: "+("aa:bb:cc:00:11:23" if changed_mac and identities>1 else MAC)
                if operation=="flash_id":return "Detected flash size: 4MB"
                if operation=="read_flash":
                    path=Path(commands[-1])
                    if commands[1]=="0x8000":path.write_bytes((candidate/"firmware/partitions.bin").read_bytes() if table_matches else b"other-layout")
                    else:path.write_bytes(b"\xff"*(4194303 if incomplete else 4194304))
                    return "read fixture"
                if operation=="write_flash":
                    self.assertTrue((args.backup/"backup-sha256.txt").is_file())
                    self.assertEqual((args.backup/"full-flash-private.bin").stat().st_size,4194304)
                    self.assertEqual(identities,2)
                    self.assertEqual(json.loads((args.backup/"installation.json").read_text())["status"],"WRITING")
                    return "write fixture"
                if operation=="verify_flash":return "verify fixture"
                self.fail("Unexpected device operation "+operation)
            failure=not allow and full or incomplete or changed_mac or (not full and not table_matches)
            reason="requires --allow-system-images" if full and not allow else "partition table differs" if not full and not table_matches else "Incomplete backup" if incomplete else "Board identity changed"
            with patch("evaluate.esptool",fake),contextlib.redirect_stdout(io.StringIO()):
                if failure:
                    with self.assertRaisesRegex(ValueError,reason):flash_app(args,full)
                else:flash_app(args,full)
            writes=[c for c in calls if c[0]=="write_flash"]
            if failure:self.assertEqual(writes,[])
            else:
                self.assertEqual(len(writes),1)
                self.assertEqual(writes[0][1::2],tuple(hex(offset) for offset,_ in (LAYOUT if full else LAYOUT[-1:])))
                self.assertEqual(calls[-1][0],"verify_flash")
                self.assertEqual(json.loads((args.backup/"installation.json").read_text())["status"],"VERIFIED")

    def test_app_only_preserves_system_regions(self):self.run_fake()
    def test_app_only_rejects_other_layout(self):self.run_fake(table_matches=False)
    def test_full_selected_layout_after_backup(self):self.run_fake(full=True,table_matches=False)
    def test_full_requires_owner_flag(self):self.run_fake(full=True,allow=False)
    def test_incomplete_backup_prevents_write(self):self.run_fake(incomplete=True)
    def test_identity_change_prevents_write(self):self.run_fake(changed_mac=True)

if __name__=="__main__":unittest.main()
