"""Generate only isolated grain-selector specimens from immutable D37 input."""
from pathlib import Path
import hashlib
import json

LAB=Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def replace(text,old,new):
    if text.count(old)!=1:
        raise ValueError("Frozen source anchor changed: "+old[:80])
    return text.replace(old,new)


def main():
    inputs=json.loads((LAB/'source-inputs.json').read_text(encoding='utf8'))
    for name,value in inputs['files_sha256'].items():
        if sha(LAB/'frozen'/name)!=value:
            raise ValueError('Frozen input changed: '+name)
    original=(LAB/'frozen/src/population/amber003/engine.inc').read_text(encoding='utf8')
    reference=original.replace('makeAmber003','makeGrainReferenceBase').replace(
        'readAmber003Resources','readGrainReferenceBaseResources')
    reference+='''
#include "grain.h"
namespace visions::grain {
Scene* reference(bool worker) {
  return new(std::nothrow) population::AmberShear003(worker?2u:1u);
}
}
'''
    candidate=original.replace('makeAmber003','makeGrainCandidateBase').replace(
        'readAmber003Resources','readGrainCandidateBaseResources')
    candidate=replace(candidate,'#include "amber003.h"',
                      '#include "amber003.h"\n#include "grain.h"\n#include "grain_selector.h"')
    candidate=replace(candidate,
        'explicit AmberShear003(unsigned variant) : variant_(variant) {}',
        'explicit AmberShear003(unsigned variant,unsigned grain_mode=0) : variant_(variant),grain_mode_(grain_mode) {}\n  unsigned grainMode()const{return grain_mode_;}')
    candidate=replace(candidate,'  unsigned variant_=0;',
                      '  unsigned variant_=0;\n  unsigned grain_mode_=0;')
    anchor='    auto index=[&](int q){ return unsigned(((a-q)&15)<2) | (unsigned(((b-q)&31)<3)<<1); };'
    candidate=replace(candidate,anchor,anchor+'''
    const unsigned rows=unsigned(bottom-top);
    const unsigned cutoff=grain::threshold(grain_mode_);
    const bool use_lut=cutoff&&rows>=cutoff;
    const bool use_masks=grain_mode_==4u&&rows>0;
    uint8_t color_lut[32]; // stack-local; read only after all 32 entries are set.
    grain::Masks modifiers; // stack-local; read only in the initialized mask path.
    if(use_lut)grain::makeColors(color_lut,shade,a,b);
    if(use_masks)modifiers=grain::makeMasks(a,b);
#if defined(GRAIN_WORK_AUDIT)
    grain::recordSpan(rows,use_lut,use_masks);
#endif
''')
    candidate=replace(candidate,'      *dst=shade[index(q)]; dst-=kWidth;',
        '      *dst=use_lut?color_lut[uint32_t(q)&31u]:shade[use_masks?modifiers.index(q):index(q)]; dst-=kWidth;')
    # Preserve the exact quotient recurrence and the unclamped rim expression.
    for critical in ('q=n/224; int r=n-q*224;',
                     'if(r<0 && (q>0 || r<=-224)){r+=224;--q;}',
                     '*dst=uint8_t(std::max(1,std::min(255,raw[index(q)]+rim)));'):
        assert critical in candidate and critical in original
    candidate+='''
namespace visions::grain {
Scene* make(Mode mode,bool worker) {
#if defined(GRAIN_WORK_AUDIT)
  // Diagnostic work accounting is serial-only by construction.
  if(worker)return nullptr;
#endif
  return unsigned(mode)<5u?new(std::nothrow) population::AmberShear003(worker?2u:1u,unsigned(mode)):nullptr;
}
#if !defined(ARDUINO)
bool resources(const Scene* scene,Resources& out) {
  const auto* typed=dynamic_cast<const population::AmberShear003*>(scene);
  if(!typed)return false;
  const auto r=typed->resources();
  out={r.arena_bytes,r.object_bytes,r.projection_job_bytes,32u,8u,Mode(typed->grainMode()),r.worker_capable};
  return true;
}
#endif
}
'''
    for name,text in (('candidate/grain.cpp',candidate),('reference/math.cpp',reference)):
        path=LAB/name;path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(text,encoding='utf8',newline='\n')
    receipt=dict(source_commit=inputs['source_commit'],source_engine_sha256=inputs['files_sha256']['src/population/amber003/engine.inc'],
        candidate_sha256=sha(LAB/'candidate/grain.cpp'),reference_sha256=sha(LAB/'reference/math.cpp'),
        unchanged_critical_expressions=['specialized signed quotient recurrence','unclamped raw rim + material rim'],
        scope='Only isolated selector specimens generated; no root edits or hardware')
    (LAB/'generation.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8')
    print('Generated exact-source reference and five independently selectable grain strategies')


if __name__=='__main__':
    main()
