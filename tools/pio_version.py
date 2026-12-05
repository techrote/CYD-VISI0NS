"""Embed source identity and normalize paths/time for independent rebuilds."""
Import("env")
import subprocess
from pathlib import Path
import shutil
import sys
project = Path(env.subst("$PROJECT_DIR")).resolve()
sys.path.insert(0, str(project / "tools"))
from source_tree_fingerprint import source_tree_dirty, source_tree_sha256

try:
    full_sha = subprocess.check_output(["git", "-C", str(project), "rev-parse", "HEAD"], text=True).strip().lower()
    sha = full_sha[:12]
    epoch = subprocess.check_output(["git", "-C", str(project), "show", "-s", "--format=%ct", "HEAD"], text=True).strip()
    dirty = source_tree_dirty(project)
    tree_sha = source_tree_sha256(project)
except (OSError, subprocess.CalledProcessError):
    full_sha = "0" * 40
    sha = "source-archive"
    epoch = "0"
    dirty = True
    tree_sha = "0" * 64
env.Append(CPPDEFINES=[("VISIONS_SOURCE_SHA", '\\"' + sha + '\\"')])
env.Append(CPPDEFINES=[("VISIONS_SOURCE_COMMIT", '\\"' + full_sha + '\\"')])
env.Append(CPPDEFINES=[("VISIONS_SOURCE_DIRTY", int(dirty)),("VISIONS_SOURCE_STATE", '\\"' + ("dirty" if dirty else "clean") + '\\"')])
env.Append(CPPDEFINES=[("VISIONS_SOURCE_TREE_SHA256", '\\"' + tree_sha + '\\"')])
env["ENV"]["SOURCE_DATE_EPOCH"] = epoch
# GCC 8 supports both mappings. Absolute checkout/package locations must not
# change __FILE__, assertions, debug paths or the ELF digest in the app image.
for original, normalized in ((project, "/visions"), (Path(env.subst("$PROJECT_CORE_DIR")).resolve(), "/platformio")):
    env.Append(CCFLAGS=["-ffile-prefix-map=" + str(original) + "=" + normalized,
                        "-fdebug-prefix-map=" + str(original) + "=" + normalized])
# Preserve the exact pinned OTA-selection seed for an explicitly chosen full
# owner installation. This build step never opens or writes a device.
framework = Path(env.PioPlatform().get_package_dir("framework-arduinoespressif32"))
build = Path(env.subst("$BUILD_DIR"));build.mkdir(parents=True, exist_ok=True)
shutil.copyfile(framework/"tools/partitions/boot_app0.bin", build/"boot_app0.bin")

