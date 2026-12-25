// Independent test-side reconstruction alternatives. No live scene changes.
#include "visions/kernels/math.h"
#include "visions/scene.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
using namespace visions;
using namespace visions::kernels;
namespace {
constexpr int Pixels=kWidth*kHeight;
constexpr uint32_t Seed=0x57415645u;
void require(bool condition,const char* text){if(!condition){std::fprintf(stderr,"FAIL %s\n",text);std::exit(1);}}
uint64_t now(){return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
struct Source {double x=0,y=0;};
struct Geometry {
  unsigned preset;int count;uint32_t seed;std::array<Source,5> sources{};
  explicit Geometry(unsigned p,uint32_t initial_seed=Seed):preset(p),count(p==0?3:p==1?5:2),seed(initial_seed){
    uint32_t rng=seed;
    for(int s=0;s<count;++s){
      if(p==2)sources[s]={142.0,90.0+s*60.0};
      else {const double a=kTau*s/count-kTau/4;sources[s]={160+std::cos(a)*(p==1?84:68),120+std::sin(a)*(p==1?72:60)};}
      sources[s].x+=int(random32(rng)%7)-3;sources[s].y+=int(random32(rng)%7)-3;
    }
  }
  uint16_t distance(int s,int x,int y)const{
    const double dx=x-sources[s].x,dy=y-sources[s].y;
    return static_cast<uint16_t>(std::lround(std::sqrt(dx*dx+dy*dy)*128));
  }
};
struct Phase {
  std::array<uint32_t,5> phase{};std::array<int,5> amplitude{};uint32_t scale;int contrast;
  Phase(const Geometry& g,Parameters controls,unsigned steps){
    const double dt=double(1.0f/60.0f);
    const uint32_t slow=g.seed/3u+phaseFromTurns(dt*.06)*steps;
    scale=static_cast<uint32_t>((.012+.032*controls.x)*33554432.0);
    contrast=192+int(controls.y*320);
    for(int s=0;s<g.count;++s){
      phase[s]=g.seed+uint32_t(s)*679093861u+phaseFromTurns(dt*(.18*double(s+3)/3.0))*steps;
      amplitude[s]=192+sineQ15(slow+uint32_t(s)*858993459u)/512;
    }
  }
};
int present(int linear,unsigned preset){return saturate8(preset==1?24+std::abs(linear)*2:128+linear);}
struct Grid {
  const Geometry& geometry;int spacing,width,height,count,gain=0;
  std::vector<uint16_t> maps;std::vector<uint8_t> field;
  Grid(const Geometry& g,int step):geometry(g),spacing(step),width((kWidth-1+step-1)/step+1),
    height((kHeight-1+step-1)/step+1),count(width*height),maps(5*count),field(count){
    for(int s=0;s<g.count;++s)for(int y=0;y<height;++y)for(int x=0;x<width;++x)
      maps[s*count+y*width+x]=g.distance(s,x*step,y*step);
  }
  void prepare(Parameters controls){
    const double omega=kTau*(.012+.032*controls.x)*spacing;
    const double omega2=omega*omega;
    const int compensation=static_cast<int>(std::lround(4096*(1+omega2/12+omega2*omega2/240)));
    gain=(192+int(controls.y*320))*compensation;
  }
  void update(const Phase& p){
    for(int i=0;i<count;++i){int sum=0;
      for(int s=0;s<geometry.count;++s){
        sum+=sineQ15(uint32_t(maps[s*count+i])*p.scale-p.phase[s])*p.amplitude[s];
      }
      field[i]=saturate8(128+(sum/(geometry.count*256))/256);
    }
  }
  int linear(Bilinear8Row& row,int x)const{return (int(row.sample(x*256/spacing))-128)*gain/524288;}
  void row(int y,uint8_t* output)const{
    Bilinear8Row samples(field.data(),width,height,y*256/spacing);
    for(int x=0;x<kWidth;++x)output[x]=static_cast<uint8_t>(present(linear(samples,x),geometry.preset));
  }
  void admit(Arena& arena)const{
    require(arena.array<uint16_t>(maps.size())&&arena.array<uint8_t>(field.size()),"grid arena admission");
  }
};
struct Patch {
  int x,y,width;std::vector<uint16_t> distances;std::vector<int16_t> values;std::vector<uint8_t> weights;
};
struct Patches {
  const Geometry& geometry;int radius;bool feather;std::vector<Patch> patches;size_t active=0;
  Patches(const Geometry& g,int r,bool f):geometry(g),radius(r),feather(f){
    std::vector<uint8_t> covered(Pixels);
    for(int s=0;s<g.count;++s){
      const auto& centre=g.sources[s];const int width=2*r+1;
      Patch p{int(std::floor(centre.x))-r,int(std::floor(centre.y))-r,width,
        std::vector<uint16_t>(size_t(width)*width*g.count),std::vector<int16_t>(width*width),std::vector<uint8_t>(width*width)};
      for(int y=0;y<width;++y)for(int x=0;x<width;++x){
        const int xx=p.x+x,yy=p.y+y,index=y*width+x;
        const double d=std::hypot(xx-centre.x,yy-centre.y);
        double weight=d<=r?1.0:0.0;
        if(f){const double t=std::clamp((r-d)/(r*.65),0.0,1.0);weight=t*t*(3-2*t);}
        p.weights[index]=(xx>=0&&xx<kWidth&&yy>=0&&yy<kHeight)?static_cast<uint8_t>(std::lround(weight*255)):0;
        if(p.weights[index]){
          ++active;
          require(++covered[yy*kWidth+xx]==1,"declared source patches do not overlap");
        }
        for(int source=0;source<g.count;++source)p.distances[index*g.count+source]=g.distance(source,xx,yy);
      }
      patches.push_back(std::move(p));
    }
  }
  void update(const Phase& p){
    for(auto& patch:patches)for(size_t i=0;i<patch.values.size();++i){
      if(!patch.weights[i])continue;
      int sum=0;
      for(int s=0;s<geometry.count;++s)sum+=sineQ15(uint32_t(patch.distances[i*geometry.count+s])*p.scale-p.phase[s])*p.amplitude[s];
      const int wave=sum/(geometry.count*256);patch.values[i]=static_cast<int16_t>((wave/128)*p.contrast/256);
    }
  }
  void row(const Grid& grid,int y,uint8_t* output)const{
    grid.row(y,output);
    for(const auto& patch:patches){
      const int py=y-patch.y;if(py<0||py>=patch.width)continue;
      Bilinear8Row samples(grid.field.data(),grid.width,grid.height,y*256/grid.spacing);
      for(int px=0;px<patch.width;++px){
        const int x=patch.x+px,index=py*patch.width+px,weight=patch.weights[index];if(!weight)continue;
        const int exact=patch.values[index];
        const int linear=weight==255?exact:(grid.linear(samples,x)*(255-weight)+exact*weight)/255;
        output[x]=static_cast<uint8_t>(present(linear,geometry.preset));
      }
    }
  }
  void admit(Arena& arena)const{
    for(const auto& p:patches){
      require(arena.array<uint16_t>(p.distances.size())&&arena.array<int16_t>(p.values.size())&&
        arena.array<uint8_t>(p.weights.size()),"patch arena admission");
    }
  }
};
struct Candidate {std::string name;Grid* grid;Patches* patches;std::vector<uint64_t> updates,rasters;};
void render(const Candidate& candidate,std::vector<uint8_t>& image){
  for(int y=0;y<kHeight;++y){auto* row=image.data()+y*kWidth;
    if(candidate.patches)candidate.patches->row(*candidate.grid,y,row);else candidate.grid->row(y,row);
  }
}
void reference(const Geometry& g,const Phase& p,std::vector<uint8_t>& image){
  for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x){double sum=0;
    for(int s=0;s<g.count;++s){const double d=std::hypot(x-g.sources[s].x,y-g.sources[s].y);
      sum+=std::sin((d*128*p.scale-p.phase[s])*(kTau/4294967296.0))*32767*p.amplitude[s];}
    const int wave=int(sum)/(g.count*256);image[y*kWidth+x]=static_cast<uint8_t>(present((wave/128)*p.contrast/256,g.preset));
  }
}
void writePgm(const std::filesystem::path& path,const std::vector<uint8_t>& image){
  std::ofstream file(path,std::ios::binary);file<<"P5\n320 240\n255\n";file.write(reinterpret_cast<const char*>(image.data()),image.size());require(bool(file),"write image");
}
void printSamples(const char* name,const std::vector<uint64_t>& values){
  auto sorted=values;std::sort(sorted.begin(),sorted.end());
  std::printf(",\"%s_median_ns\":%llu,\"%s_p95_ns\":%llu,\"%s_max_ns\":%llu,\"%s_raw_ns\":[",name,(unsigned long long)sorted[sorted.size()/2],name,(unsigned long long)sorted[(sorted.size()*95+99)/100-1],name,(unsigned long long)sorted.back(),name);
  for(size_t i=0;i<values.size();++i){std::printf("%s%llu",i?",":"",(unsigned long long)values[i]);}
  std::printf("]");
}
#include "interference_motion.inc"
} // namespace

int main(int argc,char** argv){
  if(argc==8&&std::string(argv[2])=="--motion-frame"){
    const std::filesystem::path output=argv[1];std::filesystem::create_directories(output);
    return replayMotionFrame(output,replayUnsigned(argv[3]),replayUnsigned(argv[4]),
      {replayControl(argv[5]),replayControl(argv[6])},replayUnsigned(argv[7]));
  }
  require(argc==2||(argc==3&&(std::string(argv[2])=="--no-timing"||std::string(argv[2])=="--motion")),
    "usage compare_interference OUTPUT_DIRECTORY [--no-timing|--motion|--motion-frame PRESET SEED FREQUENCY CONTRAST UPDATE]");
  const bool timed=argc==2;
  const std::filesystem::path output=argv[1];std::filesystem::create_directories(output);
  if(argc==3&&std::string(argv[2])=="--motion")return motionAssessment(output);
  constexpr unsigned samples=31,warmups=4;
  std::printf("{\"kind\":\"identity\",\"scope\":\"HOST_NATIVE_EXPERIMENT\",\"physical\":\"NOT-RUN\",\"seed\":%u,\"samples\":%u,\"warmups\":%u,\"timing\":%s,\"phase_gain_setup_timed\":false,\"palette_timed\":false,\"arena_descriptors_included\":false}\n",Seed,samples,warmups,timed?"true":"false");
  std::vector<uint8_t> image(Pixels),oracle(Pixels),baseline(Pixels);
  std::vector<uint16_t> live(Pixels);
  // Arena::allocate supplies the real alignment accounting for a possible
  // embedded adaptation. The host candidates use vectors allocated only at
  // setup. No runtime scene or target memory budget changes in this experiment.
  std::vector<uint8_t> admission_memory(100000);
  Palette identity;for(unsigned i=0;i<256;++i)identity.colors[i]=i;
  unsigned cohorts=0,live_comparisons=0;uint64_t live_pixels=0;
  for(unsigned preset=0;preset<3;++preset){
    Geometry geometry(preset);Grid four(geometry,4),three(geometry,3);
    std::array<std::unique_ptr<Patches>,6> patchsets;unsigned at=0;
    for(int radius:{4,8,12})for(bool feather:{false,true}){
      patchsets[at++]=std::make_unique<Patches>(geometry,radius,feather);
    }
    std::vector<Candidate> candidates={{"grid4-selected",&four,nullptr,{},{}},{"grid3-compensated",&three,nullptr,{},{}}};
    for(auto& p:patchsets){
      candidates.push_back({"patch"+std::to_string(p->radius)+(p->feather?"-feather":"-hard"),&four,p.get(),{}, {}});
    }
    for(float frequency:{0.0f,0.5f,1.0f})for(float contrast:{0.0f,0.5f,1.0f})for(unsigned steps:{60u,180u,600u}){
      ++cohorts;
      const Parameters controls{frequency,contrast};
      four.prepare(controls);three.prepare(controls);
      Phase phase(geometry,controls,steps);reference(geometry,phase,oracle);
      four.update(phase);render(candidates.front(),baseline);
      for(auto& candidate:candidates){
        candidate.grid->update(phase);if(candidate.patches)candidate.patches->update(phase);render(candidate,image);
        uint64_t squared=0,absolute=0;int64_t bias=0;int maximum=0,max_x=0,max_y=0;
        unsigned improved=0,worsened=0,changed=0;
        for(int i=0;i<Pixels;++i){
          const int d=int(image[i])-oracle[i],error=std::abs(d),before=std::abs(int(baseline[i])-oracle[i]);
          squared+=d*d;absolute+=error;bias+=d;
          improved+=error<before;worsened+=error>before;changed+=image[i]!=baseline[i];
          if(error>maximum){maximum=error;max_x=i%kWidth;max_y=i/kWidth;}
        }
        Arena arena(admission_memory.data(),admission_memory.size());
        candidate.grid->admit(arena);if(candidate.patches)candidate.patches->admit(arena);
        std::printf("{\"kind\":\"quality\",\"preset\":%u,\"frequency\":%.1f,\"contrast\":%.1f,\"updates\":%u,\"candidate\":\"%s\",\"rms\":%.12g,\"mean_absolute\":%.12g,\"mean_signed\":%.12g,\"maximum\":%d,\"max_xy\":[%d,%d],\"arena_bytes\":%zu,\"active_patch_pixels\":%zu,\"pixels_improved\":%u,\"pixels_worsened\":%u,\"pixels_changed\":%u,\"hash\":\"%016llx\"}\n",
          preset,double(frequency),double(contrast),steps,candidate.name.c_str(),std::sqrt(double(squared)/Pixels),double(absolute)/Pixels,double(bias)/Pixels,
          maximum,max_x,max_y,arena.used(),candidate.patches?candidate.patches->active:0,improved,worsened,changed,(unsigned long long)hashBytes(image.data(),image.size()));
        const bool historical=steps==180&&frequency==contrast&&frequency>=.5f;
        if(historical){
          const std::string stem="p"+std::to_string(preset)+(frequency==.5f?"-default-":"-stress-");
          writePgm(output/(stem+candidate.name+".pgm"),image);
        }
        if(candidate.name=="grid4-selected"){
          size_t count=0;const auto* info=kernelSceneInfo(count);require(count>1,"interference metadata available");
          std::vector<uint8_t> memory(info[1].state_bytes);Arena arena_live(memory.data(),memory.size());
          std::unique_ptr<Scene> scene(createKernelScene(1));require(bool(scene),"live scene creation");
          require(scene->init(arena_live,Seed,preset),"live scene init");
          FrameContext frame;frame.params=controls;
          for(unsigned t=0;t<steps;++t)scene->update(frame);
          for(int y=0;y<kHeight;++y)scene->renderSpan(0,y,kWidth,live.data()+y*kWidth,{identity,frame.params});
          for(int i=0;i<Pixels;++i)require(live[i]==image[i],"baseline matches live scene pixel exactly");
          ++live_comparisons;live_pixels+=Pixels;
        }
        candidate.updates.clear();candidate.rasters.clear();candidate.updates.reserve(samples);candidate.rasters.reserve(samples);
      }
      if(steps==180&&frequency==contrast&&frequency>=.5f){
        const std::string stem="p"+std::to_string(preset)+(frequency==.5f?"-default-":"-stress-");
        writePgm(output/(stem+"reference.pgm"),oracle);
      }
      if(!timed)continue;
      for(unsigned sample=0;sample<samples+warmups;++sample){
        Phase current(geometry,controls,steps+sample);
        for(size_t order=0;order<candidates.size();++order){
          auto& candidate=candidates[(sample+order)%candidates.size()];
          const uint64_t begin=now();candidate.grid->update(current);if(candidate.patches)candidate.patches->update(current);
          const uint64_t middle=now();render(candidate,image);const uint64_t end=now();
          if(sample>=warmups){candidate.updates.push_back(middle-begin);candidate.rasters.push_back(end-middle);}
          require(hashBytes(image.data(),image.size())!=0,"observable output");
        }
      }
      for(const auto& candidate:candidates){
        std::printf("{\"kind\":\"timing\",\"preset\":%u,\"frequency\":%.1f,\"contrast\":%.1f,\"updates\":%u,\"candidate\":\"%s\"",
          preset,double(frequency),double(contrast),steps,candidate.name.c_str());
        printSamples("field",candidate.updates);printSamples("raster",candidate.rasters);std::puts("}");
      }
    }
  }
  std::printf("{\"kind\":\"qualification\",\"pass\":true,\"cohorts\":%u,\"candidates\":8,\"live_frame_comparisons\":%u,\"live_pixel_comparisons\":%llu}\n",
    cohorts,live_comparisons,(unsigned long long)live_pixels);
}
