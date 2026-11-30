"""Embed source identity and normalize paths/time for independent rebuilds."""
Import("env")
import subprocess
from pathlib import Path
import shutil
project = Path(env.subst("$PROJECT_DIR")).resolve()
try:
    sha = subprocess.check_output(["git", "-C", str(project), "rev-parse", "--short=12", "HEAD"], text=True).strip()
    epoch = subprocess.check_output(["git", "-C", str(project), "show", "-s", "--format=%ct", "HEAD"], text=True).strip()
    dirty = bool(subprocess.check_output(["git", "-C", str(project), "status", "--porcelain", "--untracked-files=normal"], text=True).strip())
except (OSError, subprocess.CalledProcessError):
    sha = "source-archive"
    epoch = "0"
    dirty = True
env.Append(CPPDEFINES=[("VISIONS_SOURCE_SHA", '\\"' + sha + '\\"')])
env.Append(CPPDEFINES=[("VISIONS_SOURCE_DIRTY", int(dirty)),("VISIONS_SOURCE_STATE", '\\"' + ("dirty" if dirty else "clean") + '\\"')])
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

