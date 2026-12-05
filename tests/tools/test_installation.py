"""Owner installer order and rejection tests. Every device call is a fake."""
import contextlib
import hashlib
import io
import json
import sys
import struct
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tools"))
import evaluate
from evaluate import checked_installation, flash_app

MAC="aa:bb:cc:00:11:22"
SHA="123456789abc"+"d"*28
TREE="e"*64
LAYOUT=((0x1000,"bootloader.bin"),(0x8000,"partitions.bin"),(0xe000,"boot_app0.bin"),(0x10000,"firmware.bin"))

def package(folder):
    images=folder/"firmware";images.mkdir(parents=True)
    manifest={"schema":1,"package_type":"full-system-hold","status":"HOLD_BUILD_EVIDENCE_ONLY",
        "source_commit":SHA,"source_dirty":False,"source_tree_sha256":TREE,
        "target_mac":MAC,"qualification_fault":False,
        "hardware":{"board":"ESP32-2432S028R","flash_bytes":4194304,"requires_psram":False},
        "installation_images":[{"offset":offset,"file":"firmware/"+name} for offset,name in LAYOUT],"files":{}}
    rows=(("nvs",1,2,0x9000,0x5000),("otadata",1,0,0xe000,0x2000),
          ("app0",0,0x10,0x10000,0x180000),("app1",0,0x11,0x190000,0x180000),
          ("spiffs",1,0x82,0x310000,0x0f0000))
    csv_text=("# Name, Type, SubType, Offset, Size, Flags\n"
              "nvs,data,nvs,0x9000,0x5000,\n"
              "otadata,data,ota,0xe000,0x2000,\n"
              "app0,app,ota_0,0x10000,0x180000,\n"
              "app1,app,ota_1,0x190000,0x180000,\n"
              "spiffs,data,spiffs,0x310000,0x0F0000,\n")
    csv_path=folder/"partitions-dual-ota.csv";csv_path.write_text(csv_text)
    payload=b"".join(struct.pack("<HBBII16sI",0x50aa,kind,subtype,start,size,name.encode().ljust(16,b"\0"),0)
                      for name,kind,subtype,start,size in rows)
    binary=payload+b"\xeb\xeb"+b"\xff"*14+hashlib.md5(payload).digest()
    (images/"partitions.bin").write_bytes(binary+b"\xff"*(0xC00-len(binary)))
    manifest["partition_table"]={"csv":"partitions-dual-ota.csv","binary":"firmware/partitions.bin",
                                 "flash_bytes":4194304,"ota_slot_bytes":0x180000}
    manifest["files"]["partitions-dual-ota.csv"]={"sha256":hashlib.sha256(csv_path.read_bytes()).hexdigest(),
                                                        "bytes":csv_path.stat().st_size}
    for _,name in LAYOUT:
        if name=="partitions.bin":continue
        # Deliberately synthetic bytes; these fixtures can never program a board.
        data=("VISIONS_BUILD:"+SHA[:12]+":clean:"+TREE).encode() if name=="firmware.bin" else (name+" fixture").encode()
        (images/name).write_bytes(data)
        manifest["files"]["firmware/"+name]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":len(data)}
    table=(images/"partitions.bin").read_bytes()
    manifest["files"]["firmware/partitions.bin"]={"sha256":hashlib.sha256(table).hexdigest(),"bytes":len(table)}
    (folder/"manifest.json").write_text(json.dumps(manifest))
    return manifest

def legacy_clean_package(folder):
    images=folder/"firmware";images.mkdir(parents=True)
    manifest={"source_commit":SHA,"source_dirty":False,
        "hardware":{"board":"ESP32-2432S028R","flash_bytes":4194304,"requires_psram":False},
        "installation_images":[{"offset":offset,"file":"firmware/"+name} for offset,name in LAYOUT],"files":{}}
    for _,name in LAYOUT:
        data=("VISIONS_BUILD:"+SHA[:12]+":clean").encode() if name=="firmware.bin" else (name+" legacy fixture").encode()
        (images/name).write_bytes(data)
        manifest["files"]["firmware/"+name]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":len(data)}
    (folder/"manifest.json").write_text(json.dumps(manifest))
    return manifest

def legacy_partition_binary():
    rows=(("nvs",1,2,0x9000,0x5000),("otadata",1,0,0xe000,0x2000),
          ("app0",0,0x10,0x10000,0x300000),("spiffs",1,0x82,0x310000,0x0f0000))
    payload=b"".join(struct.pack("<HBBII16sI",0x50aa,kind,subtype,start,size,name.encode().ljust(16,b"\0"),0)
                      for name,kind,subtype,start,size in rows)
    result=payload+b"\xeb\xeb"+b"\xff"*14+hashlib.md5(payload).digest()
    return result+b"\xff"*(0xC00-len(result))

class InstallationTests(unittest.TestCase):
    def test_package_regions_and_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);manifest=package(root)
            self.assertEqual([p[0] for p in checked_installation(root,True)[1]],[0x1000,0x8000,0xe000,0x10000])
            with self.assertRaisesRegex(ValueError,"full-system HOLD"):
                checked_installation(root,False)
            for change in (lambda m:m.update(source_dirty=True),lambda m:m["hardware"].update(board="ESP32-S3"),
                           lambda m:m["installation_images"][0].update(offset=0)):
                candidate=json.loads(json.dumps(manifest));change(candidate);(root/"manifest.json").write_text(json.dumps(candidate))
                with self.assertRaises(ValueError):checked_installation(root,True)
            (root/"manifest.json").write_text(json.dumps(manifest));(root/"firmware/firmware.bin").write_bytes(b"corrupted")
            with self.assertRaises(ValueError):checked_installation(root,True)

    def test_legacy_clean_app_and_full_packages_without_schema_remain_admitted(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);legacy_clean_package(root)
            self.assertNotIn("schema",json.loads((root/"manifest.json").read_text()))
            self.assertEqual([p[0] for p in checked_installation(root,True)[1]],[0x1000,0x8000,0xe000,0x10000])
            self.assertEqual([p[0] for p in checked_installation(root,False)[1]],[0x10000])

    def test_rom_full_rejects_ota_only_and_fault_migration_packages(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);manifest=package(root)
            manifest["package_type"]="resident-serial-ota-app-only"
            (root/"manifest.json").write_text(json.dumps(manifest))
            with self.assertRaisesRegex(ValueError,"rejects resident OTA app-only"):
                checked_installation(root,True)
            manifest["package_type"]="full-system-hold";manifest["qualification_fault"]=True
            (root/"manifest.json").write_text(json.dumps(manifest))
            with self.assertRaisesRegex(ValueError,"rollback-reject qualification image"):
                checked_installation(root,True)

    def run_fake(self, full=False, table_matches=True, incomplete=False, changed_mac=False,
                 changed_mac_after_confirmation=False, mutate_backup=None, mutate_staged=False,
                 flash_size="4MB", current_layout="dual", allow=True, confirm=True):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);candidate=root/"package"
            package_manifest=package(candidate) if full else legacy_clean_package(candidate)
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
                    if mutate_staged and identities==3:
                        staged=args.backup/"install-images"/"firmware.bin"
                        staged.write_bytes(b"changed after typed confirmation")
                    wrong=(changed_mac and identities>1) or (changed_mac_after_confirmation and identities>2)
                    return "MAC: "+("aa:bb:cc:00:11:23" if wrong else MAC)
                if operation=="flash_id":return "Detected flash size: "+flash_size
                if operation=="read_flash":
                    path=Path(commands[-1])
                    if commands[1]=="0x8000":
                        if full and current_layout=="legacy":path.write_bytes(legacy_partition_binary())
                        elif full and current_layout=="unknown":path.write_bytes(b"other-layout")
                        else:path.write_bytes((candidate/"firmware/partitions.bin").read_bytes() if table_matches else b"other-layout")
                    else:path.write_bytes(b"\xff"*(4194303 if incomplete else 4194304))
                    return "read fixture"
                if operation=="write_flash":
                    self.assertTrue((args.backup/"backup-sha256.txt").is_file())
                    self.assertEqual((args.backup/"full-flash-private.bin").stat().st_size,4194304)
                    self.assertEqual(identities,3 if full else 2)
                    self.assertEqual(json.loads((args.backup/"installation.json").read_text())["status"],"WRITING")
                    return "write fixture"
                if operation=="verify_flash":return "verify fixture"
                self.fail("Unexpected device operation "+operation)
            failure=not allow and full or incomplete or changed_mac or changed_mac_after_confirmation or bool(mutate_backup) or mutate_staged or flash_size!="4MB" or (not full and not table_matches) or (full and current_layout=="unknown") or (full and not confirm)
            reason="requires --allow-system-images" if full and not allow else "partition table differs" if not full and not table_matches else "Incomplete backup" if incomplete else "Backup changed after confirmation" if mutate_backup else "Staged image changed after validation" if mutate_staged else "not the known original single-slot or dual-slot" if full and current_layout=="unknown" else "Board identity changed" if changed_mac or changed_mac_after_confirmation else "Expected identified 4 MiB flash" if flash_size!="4MB" else "Typed migration confirmation"
            def typed_confirmation(_prompt):
                token=json.loads((args.backup/"installation.json").read_text()).get("required_confirmation","")
                if mutate_backup=="delete":(args.backup/"full-flash-private.bin").unlink()
                elif mutate_backup=="corrupt":(args.backup/"full-flash-private.bin").write_bytes(b"changed")
                return token if confirm else "wrong token"
            with patch("evaluate.esptool",fake),patch("builtins.input",typed_confirmation),contextlib.redirect_stdout(io.StringIO()):
                if failure:
                    with self.assertRaisesRegex(ValueError,reason):flash_app(args,full)
                else:flash_app(args,full)
            writes=[c for c in calls if c[0]=="write_flash"]
            if failure:self.assertEqual(writes,[])
            else:
                self.assertEqual(len(writes),1)
                self.assertEqual(writes[0][1::2],tuple(hex(offset) for offset,_ in (LAYOUT if full else LAYOUT[-1:])))
                self.assertEqual(calls[-1][0],"verify_flash")
                receipt=json.loads((args.backup/"installation.json").read_text())
                self.assertEqual(receipt["status"],"VERIFIED")
                if full:
                    self.assertIn(MAC,receipt["required_confirmation"])
                    self.assertIn(package_manifest["files"]["firmware/firmware.bin"]["sha256"],receipt["required_confirmation"])
                    self.assertIn(receipt["backup_sha256"],receipt["required_confirmation"])
                    self.assertIn(json.dumps(str((args.backup/"full-flash-private.bin").resolve())),receipt["required_confirmation"])
            if flash_size!="4MB":
                self.assertFalse(any(command[0]=="read_flash" for command in calls))
            if full and current_layout=="unknown":
                self.assertFalse(any(command[0]=="read_flash" and command[1]=="0" for command in calls))

    def test_app_only_preserves_system_regions(self):self.run_fake()
    def test_app_only_rejects_other_layout(self):self.run_fake(table_matches=False)
    def test_full_migration_accepts_known_original_or_dual_current_table(self):
        self.run_fake(full=True,current_layout="legacy")
        self.run_fake(full=True,current_layout="dual")
    def test_full_migration_rejects_unknown_current_table_before_backup(self):
        self.run_fake(full=True,current_layout="unknown")
    def test_full_requires_owner_flag(self):self.run_fake(full=True,allow=False)
    def test_incomplete_backup_prevents_write(self):self.run_fake(incomplete=True)
    def test_identity_change_prevents_write(self):self.run_fake(changed_mac=True)
    def test_full_requires_exact_typed_confirmation(self):self.run_fake(full=True,confirm=False)
    def test_mac_change_after_typed_confirmation_prevents_write(self):
        self.run_fake(full=True,changed_mac_after_confirmation=True)
    def test_backup_delete_or_mutation_after_confirmation_prevents_write(self):
        self.run_fake(full=True,mutate_backup="delete")
        self.run_fake(full=True,mutate_backup="corrupt")
    def test_staged_image_mutation_before_write_prevents_write(self):
        self.run_fake(full=True,mutate_staged=True)
    def test_full_rejects_two_megabyte_or_unknown_flash_before_backup(self):
        self.run_fake(full=True,flash_size="2MB")
        self.run_fake(full=True,flash_size="Unknown")

    def test_partition_csv_binary_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);package(root)
            binary=root/"firmware/partitions.bin";data=bytearray(binary.read_bytes());data[8]^=1;binary.write_bytes(data)
            manifest=json.loads((root/"manifest.json").read_text())
            manifest["files"]["firmware/partitions.bin"]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":len(data)}
            (root/"manifest.json").write_text(json.dumps(manifest))
            with self.assertRaisesRegex(ValueError,"MD5|match"):
                checked_installation(root,True)

    def test_app_must_fit_ota_slot_and_file_record_is_typed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);manifest=package(root)
            app=root/"firmware/firmware.bin";data=app.read_bytes()+b"x"*(0x180000-len(app.read_bytes())+1);app.write_bytes(data)
            manifest["files"]["firmware/firmware.bin"]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":len(data)}
            (root/"manifest.json").write_text(json.dumps(manifest))
            with self.assertRaisesRegex(ValueError,"admitted region"):
                checked_installation(root,True)
            data=app.read_bytes()[:64];app.write_bytes(data)
            manifest["files"]["firmware/firmware.bin"]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":"64"}
            (root/"manifest.json").write_text(json.dumps(manifest))
            with self.assertRaisesRegex(ValueError,"Malformed file record"):
                checked_installation(root,True)

    def test_oversized_app_prevents_any_device_access(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);manifest=package(root);app=root/"firmware/firmware.bin"
            data=app.read_bytes()+b"x"*(0x180000-app.stat().st_size+1);app.write_bytes(data)
            manifest["files"]["firmware/firmware.bin"]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":len(data)}
            (root/"manifest.json").write_text(json.dumps(manifest))
            args=SimpleNamespace(package=root,backup=root/"backup",expected_mac=MAC,port="FAKE",allow_system_images=True)
            with patch("evaluate.esptool") as device:
                with self.assertRaisesRegex(ValueError,"admitted region"):
                    flash_app(args,True)
                device.assert_not_called()

    def test_backup_inside_repository_is_rejected_before_device_access(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);package(root)
            args=SimpleNamespace(package=root,backup=evaluate.ROOT/"backups"/"must-not-create",
                                 expected_mac=MAC,port="FAKE",allow_system_images=True)
            with patch("evaluate.esptool") as device:
                with self.assertRaisesRegex(ValueError,"outside the repository"):
                    flash_app(args,True)
                device.assert_not_called()

    def dirty_package(self, folder, tree="a"*64):
        manifest=package(folder)
        manifest["status"]="HOLD_BUILD_EVIDENCE_ONLY"
        manifest["source_dirty"]=True
        manifest["source_tree_sha256"]=tree
        manifest["target_mac"]=MAC
        manifest["build"]={"rollback_enabled_in_package_sdkconfig":True,"physical_qualification":False}
        app=folder/"firmware/firmware.bin"
        data=("VISIONS_BUILD:"+SHA[:12]+":dirty:"+tree).encode()
        app.write_bytes(data)
        manifest["files"]["firmware/firmware.bin"]={"sha256":hashlib.sha256(data).hexdigest(),"bytes":len(data)}
        (folder/"manifest.json").write_text(json.dumps(manifest))
        return manifest

    def test_dirty_hold_needs_explicit_gate_and_current_tree(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);manifest=self.dirty_package(root)
            with self.assertRaisesRegex(ValueError,"only for the explicit HOLD"):
                checked_installation(root,True)
            with patch("evaluate.source_tree_sha256",return_value=manifest["source_tree_sha256"]), \
                 patch("evaluate.source_tree_dirty",return_value=True), \
                 patch("evaluate.subprocess.check_output",return_value=SHA):
                self.assertEqual([item[0] for item in checked_installation(root,True,True)[1]],
                                 [0x1000,0x8000,0xe000,0x10000])
            with patch("evaluate.source_tree_sha256",return_value="b"*64), \
                 patch("evaluate.source_tree_dirty",return_value=True), \
                 patch("evaluate.subprocess.check_output",return_value=SHA):
                with self.assertRaisesRegex(ValueError,"does not match this checkout"):
                    checked_installation(root,True,True)
            args=SimpleNamespace(package=root,backup=root/"backup",expected_mac=MAC,port="FAKE",
                                 allow_system_images=True,allow_hold_dirty=True,execute_hold_migration=True)
            with patch("evaluate.source_tree_sha256",return_value="b"*64), \
                 patch("evaluate.source_tree_dirty",return_value=True), \
                 patch("evaluate.subprocess.check_output",return_value=SHA), \
                 patch("evaluate.esptool") as device:
                with self.assertRaisesRegex(ValueError,"does not match this checkout"):
                    flash_app(args,True)
                device.assert_not_called()

    def test_dirty_hold_mac_mismatch_prevents_any_device_access(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);manifest=self.dirty_package(root)
            args=SimpleNamespace(package=root,backup=root/"backup",expected_mac="aa:bb:cc:00:11:23",
                                 port="FAKE",allow_system_images=True,allow_hold_dirty=True,
                                 execute_hold_migration=True)
            with patch("evaluate.source_tree_sha256",return_value=manifest["source_tree_sha256"]), \
                 patch("evaluate.source_tree_dirty",return_value=True), \
                 patch("evaluate.subprocess.check_output",return_value=SHA), \
                 patch("evaluate.esptool") as device:
                with self.assertRaisesRegex(ValueError,"pinned to a different mission MAC"):
                    flash_app(args,True)
                device.assert_not_called()

if __name__=="__main__":unittest.main()
