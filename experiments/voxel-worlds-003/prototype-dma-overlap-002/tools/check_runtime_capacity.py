"""Run the production capacity gate against candidate source and current IDs."""
from pathlib import Path
import importlib.util

LAB=Path(__file__).resolve().parents[1]
REPO=LAB.parents[2]
PATH=LAB/"runtime-candidate/tests/display/check_telemetry_capacity.py"
spec=importlib.util.spec_from_file_location("runtime_capacity_gate",PATH)
module=importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.ROOT=REPO
module.MAIN=LAB/"runtime-candidate/src/platform/esp32/main.cpp"
module.TELEMETRY=REPO/"src/platform/esp32/telemetry.h"
module.main()
