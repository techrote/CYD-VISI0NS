"""Embed a source identity without relying on a mutable branch label."""
Import("env")
import subprocess
try:
    sha = subprocess.check_output(["git", "rev-parse", "--short=12", "HEAD"], text=True).strip()
except (OSError, subprocess.CalledProcessError):
    sha = "source-archive"
env.Append(CPPDEFINES=[("VISIONS_SOURCE_SHA", '\\"' + sha + '\\"')])

