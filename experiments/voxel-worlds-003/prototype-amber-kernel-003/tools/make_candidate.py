"""Rebase exact Amber002 cache/math onto frozen current M with batch API."""
from pathlib import Path
import ast
import hashlib
import json
import re
import subprocess

LAB=Path(__file__).resolve().parents[1]
ROOT=LAB.parents[2]
OLD=LAB.parent/'prototype-amber-kernel-002'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def replace(text,old,new):
    assert text.count(old)==1,old[:100]
    return text.replace(old,new)

for folder in ('frozen','candidate','reference','evidence'):(LAB/folder).mkdir(exist_ok=True)
sources={'v2m.inc':ROOT/'src/population/stormglass_lmn/v2m.inc',
         'stormglass_v2m.h':ROOT/'src/population/stormglass_lmn/stormglass_v2m.h'}
for name,source in sources.items():
    frozen=LAB/'frozen'/name
    if frozen.exists():assert frozen.read_bytes()==source.read_bytes(),'shared M changed; preserve frozen input'
    else:frozen.write_bytes(source.read_bytes())
text=(LAB/'frozen/v2m.inc').read_text()
reference=text.replace('makeStormglassV2mReference','makeAmber003DirectReference').replace('makeStormglassV2m','makeAmber003Reference').replace('readStormglassV2mWork','readAmber003ReferenceWork')
reference=replace(reference,'}} // namespace visions::population','size_t amber003ReferenceObjectBytes() { return sizeof(AmberShear); }\n\n}} // namespace visions::population')
(LAB/'reference/amber_reference.cpp').write_text(reference,encoding='utf8',newline='\n')

# Read the reviewed mathematical implementation as data, without executing or
# modifying its generator or any frozen historical artifact.
old_tool=OLD/'tools/make_candidate.py'
old_inventory=json.loads((OLD/'evidence/provenance.json').read_text())
assert sha(old_tool)==old_inventory['files_sha256'][old_tool.relative_to(ROOT).as_posix()]
parsed=ast.parse(old_tool.read_text())
fast=next(ast.literal_eval(node.value) for node in parsed.body if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='fast' for t in node.targets))
start=fast.index('    if(variant_==2) {');middle=fast.index('    } else {\n',start)+len('    } else {\n');end=fast.index('    }\n    const int rim',middle)
fast=fast[:start]+''.join(line[2:] if line.startswith('  ') else line for line in fast[middle:end].splitlines(True))+fast[end+6:]

text=replace(text,'#include "stormglass_v2m.h"','#include "amber003.h"')
text=replace(text,'''  explicit AmberShear(bool optimized = true)
#if !defined(ARDUINO)
      : optimized_(optimized)
#endif
  { (void)optimized; }''','  explicit AmberShear(unsigned variant) : variant_(variant) {}')
info_start=text.index('const SceneInfo kInfo = {');info_end=text.index('\n};',info_start)+len('\n};')
info=text[info_start:info_end]
infos=[]
for identifier,title,symbol in (('amber003-cache','AMBER SHEAR CACHE','kCacheInfo'),('amber003-math','AMBER SHEAR MATH','kMathInfo'),('amber003-worker','AMBER SHEAR WORKER','kWorkerInfo')):
    infos.append(info.replace('kInfo =',symbol+' =').replace('"stormglass-v2m", "AMBER SHEAR"',f'"{identifier}", "{title}"'))
text=text[:info_start]+'\n\n'.join(infos)+text[info_end:]
text=replace(text,'  const SceneInfo& info() const override { return kInfo; }',
'''  const SceneInfo& info() const override { return variant_==0?kCacheInfo:variant_==1?kMathInfo:kWorkerInfo; }
  bool supportsParallelUpdate() const override { return variant_==2; }
  static constexpr size_t projectionJobBytes() { return sizeof(ProjectionWork); }
  Amber003Resources resources() const { return {kArenaBytes,sizeof(*this),sizeof(ProjectionWork),240u,variant_==2,true}; }''')
text=replace(text,'static_assert(kSamples == 42u, "v2m projection sample count changed");',
'''static_assert(kSamples == 42u, "v2m projection sample count changed");
static_assert(kFocal==224&&kDepthStep==4u&&kMaxDepth<kFocal,"Amber003 specialized recurrence domain changed");''')
text=replace(text,'  uint8_t* height_ = nullptr;',
'''  struct ProjectionWork { AmberShear* self; int dirX,dirY,fogTarget,heightBudget; };
  unsigned variant_=0;
  std::array<uint8_t,240> sky_{};
  int sunX_=0,sunY_=0;
  uint8_t* height_ = nullptr;''')
start=text.index('  uint16_t skyColor(');end=text.index('\n  int fogTarget()',start)
text=text[:start]+'''  uint16_t skyColor(int x,int y,const Palette& palette) const {
    int color=sky_[unsigned(y)];
    if(std::abs(x-sunX_)<9&&std::abs(y-sunY_)<5)color+=30;
    return palette[unsigned(std::max(1,std::min(250,color)))];
  }
'''+text[end:]
start=text.index('  void fillSpanReference(');end=text.index('  void fillSpanOptimized(',start)
text=text[:start]+text[end:]
text=replace(text,'    const int rim = mat == Glass ? 16 : mat == Water ? 7 : 11;\n    // One shade',
'''    if(variant_!=0){fillSpanFast(x,top,bottom,depth,eye,wx,wy,mat,base,fog,target);return;}
    const int rim = mat == Glass ? 16 : mat == Water ? 7 : 11;
    // One shade''')
text=replace(text,'  void project(float altitude) {',fast+'  void project(float altitude,ComputeExecutor* compute=nullptr) {')
assert text.count('project(f.params.y);')==2
text=text.replace('project(f.params.y);','project(f.params.y,f.compute);')
text=replace(text,'    cameraEye_ = eyeForParameter(altitude);',
'''    cameraEye_ = eyeForParameter(altitude);
    for(int y=0;y<240;++y)sky_[unsigned(y)]=uint8_t((preset_==2?10:preset_==1?18:12)+std::min(40,y*42/std::max(1,horizon_)));
    sunX_=218+sine(frame_*9u)/10000;sunY_=std::max(3,horizon_-22);''')
text=replace(text,'    for (int x = 0; x < kWidth; ++x) {',
'''    ProjectionWork work{this,dirX,dirY,fogTargetValue,heightBudget};
    if(variant_==2&&compute)compute->forRows(kWidth,projectColumns,&work);
    else projectColumns(&work,0,kWidth);
  }
  static void projectColumns(void* opaque,unsigned begin,unsigned end) {
    const auto& work=*static_cast<ProjectionWork*>(opaque);
    work.self->projectRange(work,begin,end);
  }
  void projectRange(const ProjectionWork& work,unsigned begin,unsigned end) {
    const int dirX=work.dirX,dirY=work.dirY,fogTargetValue=work.fogTarget,heightBudget=work.heightBudget;
    for (int x=int(begin);x<int(end);++x) {''')
text=replace(text,'''#if !defined(ARDUINO)
        if (optimized_)
#endif
          fillSpanOptimized''','          fillSpanOptimized')
start=text.index('#if !defined(ARDUINO)\n        else\n          fillSpanReference(')
end=text.index('#endif',start)+len('#endif')
text=text[:start]+text[end:]
# Disable the original diagnostic counters explicitly for every candidate.
# They are not part of stateHash, and no shared non-atomic pixel counter should
# be touched from a worker. The original frozen serial reference is unchanged.
text=re.sub(r'(?m)^[ \t]*#if !defined\(ARDUINO\)\n(?:[ \t]*(?:\+\+)?counts_[^\n]*\n)+[ \t]*#endif\n','',text)
text=replace(text,'#if !defined(ARDUINO)\n  WorkCounts counts() const { return counts_; }\n#endif\n','')
text=replace(text,'#if !defined(ARDUINO)\n  WorkCounts counts_{};\n#endif\n','')
text=replace(text,'#if !defined(ARDUINO)\n  bool optimized_ = true;\n#endif\n','')
text=replace(text,'#if defined(VISIONS_BATCH_INSTRUMENT)\nextern uint64_t gBatchProjectionCallsM;\n#endif\n','')
text=replace(text,'#if defined(VISIONS_BATCH_INSTRUMENT)\n    ++gBatchProjectionCallsM;\n#endif\n','')
start=text.index('Scene* makeStormglassV2m()')
text=text[:start]+'''Scene* makeAmber003(unsigned variant) { return variant<3?new(std::nothrow) AmberShear(variant):nullptr; }
Scene* makeAmber003Cache() { return makeAmber003(0); }
Scene* makeAmber003Math() { return makeAmber003(1); }
Scene* makeAmber003Worker() { return makeAmber003(2); }
#if !defined(ARDUINO)
bool readAmber003Resources(const Scene* scene,Amber003Resources& out) {
  const auto* typed=dynamic_cast<const AmberShear*>(scene);
  if(!typed)return false;out=typed->resources();return true;
}
#endif
}} // namespace visions::population
'''
bad=[token for token in ('counts_','optimized_','quotient_ =','quotient_+','const uint8_t* lut') if token in text]
assert not bad,bad
text='// Observational per-pixel counters deliberately disabled; indexed columns are disjoint.\n'+text
text=text.replace('AmberShear','AmberShear003')
(LAB/'candidate/amber003.cpp').write_text(text,encoding='utf8',newline='\n')
paths=[LAB/'frozen/v2m.inc',LAB/'frozen/stormglass_v2m.h',LAB/'reference/amber_reference.cpp',LAB/'candidate/amber003.cpp',old_tool]
record={'base_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
        'lineage':'Current M batch API plus reviewed Amber002 variants0/1; no quotient LUT; diagnostics disabled only in candidates',
        'sha256':{p.relative_to(ROOT).as_posix():sha(p) for p in paths}}
(LAB/'evidence/source-inputs.json').write_text(json.dumps(record,indent=2)+'\n',encoding='utf8',newline='\n')
print('Generated current-M exact cache/math/worker candidates; shared source untouched')
