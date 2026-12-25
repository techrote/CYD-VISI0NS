"""Freeze/read Amber Shear and generate exact-output private kernel alternatives."""
from pathlib import Path
import hashlib
import json
LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]
DONOR = ROOT / 'experiments/voxel-worlds-003/prototype-stormglass-v2x/v2m/src'
FROZEN_SHA = {'stormglass_v2m.cpp':'65aec2b89e1419bdc95fe40b74718ecb684c6e2648039b14ae39b105ee9c1779',
              'stormglass_v2m.h':'7fa2631dbfeea41a577cb790df094693653cb2eb1f961b6107fe3c37650a9ee9'}
for folder in ('frozen', 'candidate', 'include', 'build', 'evidence'):
    (LAB / folder).mkdir(exist_ok=True)
def replace(text, old, new):
    assert text.count(old) == 1, old[:90]
    return text.replace(old, new)
for name in ('stormglass_v2m.cpp', 'stormglass_v2m.h'):
    frozen=LAB/'frozen'/name
    data=frozen.read_bytes() if frozen.exists() else (DONOR/name).read_bytes()
    assert hashlib.sha256(data).hexdigest()==FROZEN_SHA[name], 'frozen source mismatch: '+name
    if not frozen.exists():frozen.write_bytes(data)
text = (LAB / 'frozen/stormglass_v2m.cpp').read_text()
text = replace(text, '#include "stormglass_v2m.h"', '#include "../include/amber002.h"')
text = replace(text, '''  explicit AmberShear(bool optimized = true)
#if !defined(ARDUINO)
      : optimized_(optimized)
#endif
  { (void)optimized; }''', '''  explicit AmberShear(unsigned variant) : variant_(variant) {}''')
text = replace(text, '  const SceneInfo& info() const override { return kInfo; }', '  const SceneInfo& info() const override {\n    static const SceneInfo lutInfo = [] { auto i=kInfo; i.state_bytes += 42u*208u; return i; }();\n    return variant_ == 2 ? lutInfo : kInfo;\n  }')
text = replace(text, '    image_ = arena.array<uint8_t>(kImageBytes);', '''    image_ = arena.array<uint8_t>(kImageBytes);
    if (variant_ == 2) {
      quotient_ = arena.array<uint8_t>(42u*208u);
      if (!quotient_) return false;
      for (unsigned z=4; z<=168; z+=4)
        for (unsigned y=0; y<208; ++y) quotient_[(z/4-1)*208+y]=uint8_t(y*z/224);
    }''')
text = replace(text, 'arena.used() == kArenaBytes', 'arena.used() == info().state_bytes')
text = replace(text, '  uint8_t* height_ = nullptr;', '''  unsigned variant_ = 0;
  uint8_t* quotient_ = nullptr;
  std::array<uint8_t,240> sky_{};
  int sunX_ = 0, sunY_ = 0;
  uint8_t* height_ = nullptr;''')
start = text.index('  uint16_t skyColor(')
end = text.index('\n  int fogTarget()', start)
text = text[:start] + '''  uint16_t skyColor(int x, int y, const Palette& palette) const {
    int color = sky_[unsigned(y)];
    if (std::abs(x-sunX_)<9 && std::abs(y-sunY_)<5) color+=30;
    return palette[unsigned(std::max(1,std::min(250,color)))];
  }
''' + text[end:]
text = replace(text, '    cameraEye_ = eyeForParameter(altitude);', '''    cameraEye_ = eyeForParameter(altitude);
    for (int y=0; y<240; ++y)
      sky_[unsigned(y)]=uint8_t((preset_==2?10:preset_==1?18:12)+std::min(40,y*42/std::max(1,horizon_)));
    sunX_=218+sine(frame_*9u)/10000;
    sunY_=std::max(3,horizon_-22);''')
text = replace(text, '    const int rim = mat == Glass ? 16 : mat == Water ? 7 : 11;\n    // One shade', '''    if (variant_ != 0) { fillSpanFast(x,top,bottom,depth,eye,wx,wy,mat,base,fog,target); return; }
    const int rim = mat == Glass ? 16 : mat == Water ? 7 : 11;
    // One shade''')
fast = '''  void fillSpanFast(int x,int top,int bottom,unsigned depth,int eye,unsigned wx,unsigned wy,
                    unsigned mat,int base,int fog,int target) {
    const int raw[4]={voxelFog(base,target,fog),voxelFog(base-21,target,fog),
                      voxelFog(base+11,target,fog),voxelFog(base-10,target,fog)};
    uint8_t shade[4];
    for(unsigned i=0;i<4;++i) shade[i]=uint8_t(std::max(1,std::min(255,raw[i])));
#if !defined(ARDUINO)
    counts_.fog_evaluations+=4; ++counts_.stepper_spans;
#endif
    const int a=eye+int(wx*3u+wy), b=eye+int(wx+wy*2u+frame_/4u);
    auto index=[&](int q){ return unsigned(((a-q)&15)<2) | (unsigned(((b-q)&31)<3)<<1); };
    uint8_t* dst=image_+unsigned(bottom*kWidth+x);
    int q=0;
    if(variant_==2) {
      const uint8_t* lut=quotient_+(depth/4u-1u)*208u;
      for(int y=bottom;y>top;--y) {
        const int d=y-horizon_; q=d<0?-int(lut[-d]):int(lut[d]);
        *dst=shade[index(q)]; dst-=kWidth;
      }
      const int d=top-horizon_; q=d<0?-int(lut[-d]):int(lut[d]);
    } else {
      const int n=(bottom-horizon_)*int(depth);
      q=n/224; int r=n-q*224;
      for(int y=bottom;y>top;--y) {
        *dst=shade[index(q)]; dst-=kWidth;
        r-=int(depth);
        if(r<0 && (q>0 || r<=-224)){r+=224;--q;}
      }
    }
    const int rim=mat==Glass?16:mat==Water?7:11;
    *dst=uint8_t(std::max(1,std::min(255,raw[index(q)]+rim)));
  }

'''
text = replace(text, '  void project(float altitude) {', fast + '  void project(float altitude) {')
text = replace(text, 'Scene* makeStormglassV2m() { return new (std::nothrow) AmberShear(true); }', 'Scene* makeAmber002(unsigned variant) { return variant<=2 ? new (std::nothrow) AmberShear(variant) : nullptr; }')
text = replace(text, 'Scene* makeStormglassV2mReference() { return new (std::nothrow) AmberShear(false); }', '')
text = replace(text, 'bool readStormglassV2mWork(', 'bool readAmber002Work(')
text = text.replace('WorkCounts', 'AmberBaseWork')
text = replace(text, '  AmberBaseWork counts() const { return counts_; }', '''  AmberBaseWork counts() const { return counts_; }
  AmberCost costs() const {
    AmberCost c{}; c.span_count=counts_.accepted_spans;
    c.sky_pixels=unsigned(std::count(image_,image_+kImageBytes,uint8_t(0)));
    c.shaded_pixels=kImageBytes-c.sky_pixels;
    c.row_clamps=variant_==0?c.shaded_pixels:5u*c.span_count;
    c.sky_divisions=240; c.sky_sine_calls=1;
    c.quotient_lut_bytes=variant_==2?42u*208u:0u;
    c.scene_object_bytes=sizeof(*this); return c;
  }''')
text = replace(text, 'bool readAmber002Work(const Scene* scene, AmberBaseWork& out)', '''bool readAmber002Cost(const Scene* scene, AmberCost& out) {
  const auto* typed=dynamic_cast<const AmberShear*>(scene);
  if(!typed)return false;out=typed->costs();return true;
}
bool readAmber002Work(const Scene* scene, AmberBaseWork& out)''')
(LAB / 'candidate/amber002.cpp').write_text(text, encoding='utf-8', newline='\n')
paths = [LAB / 'frozen/stormglass_v2m.cpp', LAB / 'frozen/stormglass_v2m.h', LAB / 'candidate/amber002.cpp']
(LAB / 'evidence/source-inputs.json').write_text(json.dumps({str(p.relative_to(ROOT)).replace('\\','/'):hashlib.sha256(p.read_bytes()).hexdigest() for p in paths},indent=2)+'\n')
print('generated private candidate; donor unchanged')
