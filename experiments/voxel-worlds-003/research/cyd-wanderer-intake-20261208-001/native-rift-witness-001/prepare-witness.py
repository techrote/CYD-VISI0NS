from difflib import unified_diff
from pathlib import Path
import re,sys
root=Path(sys.argv[1])
def content(p): return p.read_text(encoding='utf-8')
s=content(root/'src/population/worlds.cpp').replace('class Worlds final : public Scene {','class Worlds final : public Scene {\npublic:').replace('    carveRiftChasms(seed);','    // Probe applies this pass after saving the stock map.')
Path('worlds_probe.inc').write_text(s,encoding='utf-8')
registry=re.search(r'const SceneInfo kInfo\[SceneCount\] = \{.*?\n\};',content(root/'src/population/population.cpp'),re.S)
assert registry
Path('registry-subset.cpp').write_text('#include "visions/population/common.h"\nnamespace visions::population {\n'+registry[0]+'\n}\n',encoding='utf-8')
