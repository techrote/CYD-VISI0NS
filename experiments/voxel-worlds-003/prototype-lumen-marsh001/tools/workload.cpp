#include "lumen_marsh.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
using namespace visions;using namespace visions::population;
static void require(bool p){if(!p)std::abort();}
int main(){
 struct Pose{unsigned frames;float pace,eye;int horizon;};
 const Pose poses[]={{24,.5f,.5f,-1},{184,.5f,.5f,-1},{344,.5f,.5f,-1},{504,.5f,.5f,-1},{280,.5f,0,-1},{280,.5f,1,-1},{280,.5f,.5f,58},{280,.5f,.5f,126}};
 for(unsigned preset=0;preset<3;++preset)for(unsigned pose=0;pose<8;++pose){
  LumenWork wa{},wb{};std::unique_ptr<Scene>a(makeLumenMarsh(true,&wa)),b(makeLumenMarsh(false,&wb));std::vector<uint8_t> ma(101376),mb(101376);Arena aa(ma.data(),ma.size()),ab(mb.data(),mb.size());require(a->init(aa,0x4c554d4e,preset)&&b->init(ab,0x4c554d4e,preset));
  const auto v=poses[pose];FrameContext f;f.params={v.pace,v.eye};f.horizon_row=int16_t(v.horizon);
  a->setHorizonRow(f.horizon_row,f.params);b->setHorizonRow(f.horizon_row,f.params);
  for(unsigned i=0;i<v.frames;++i){wa={};wb={};f.frame=i+1;f.time_ms=(i+1)*17;a->update(f);b->update(f);}
  require(a->stateHash()==b->stateHash());std::array<uint16_t,320> ra{},rb{};auto palette=lumenMarshPalette(preset);RenderContext rc{palette};uint64_t ha=14695981039346656037ull,hb=ha;
  for(int row=0;row<240;++row){a->renderSpan(0,row,320,ra.data(),rc);b->renderSpan(0,row,320,rb.data(),rc);require(ra==rb);ha=hashBytes(ra.data(),640,ha);hb=hashBytes(rb.data(),640,hb);}require(ha==hb&&wa.pixels==76800&&wb.pixels==76800);
  std::printf("{\"scope\":\"NATIVE OPERATIONS NOT TARGET TIMING\",\"preset\":%u,\"pose\":%u,\"frames\":%u,\"eye_parameter\":%.2f,\"horizon\":%d,\"state_hash\":\"%016llx\",\"frame_hash\":\"%016llx\",\"reference_samples\":%llu,\"optimized_samples\":%llu,\"reference_quotients\":%llu,\"optimized_quotients\":%llu,\"material_reads\":%llu,\"visibility_rejects\":%llu,\"depth_bounds\":%llu,\"pixel_writes\":%llu}\n",preset,pose,v.frames,v.eye,v.horizon,static_cast<unsigned long long>(a->stateHash()),static_cast<unsigned long long>(ha),static_cast<unsigned long long>(wa.samples),static_cast<unsigned long long>(wb.samples),static_cast<unsigned long long>(wa.quotients),static_cast<unsigned long long>(wb.quotients),static_cast<unsigned long long>(wb.material_reads),static_cast<unsigned long long>(wb.visibility_rejects),static_cast<unsigned long long>(wb.depth_bounds),static_cast<unsigned long long>(wb.pixels));
 }
}
