#include "host.h"
#include "visions/display/native_rows.h"
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace visions;
namespace {
struct Options {
  std::string mode="help",scene="plasma",out="frame.ppm",model="default";
  unsigned preset=0,palette=0,frames=180,warmup=30,samples=60,stride=4;
  uint32_t seed=0;
  float x=0.5f,y=0.5f;
  bool hud=false,compute=false,scene_selected=false;
};
unsigned number(const std::string& text,unsigned limit) {
  size_t used=0; const auto n=std::stoull(text,&used,0);
  if(used!=text.size()||n>limit||text.empty()||text[0]=='-') throw std::runtime_error("Invalid numeric option: "+text);
  return static_cast<unsigned>(n);
}
Options parse(int argc,char** argv) {
  Options o;
#ifdef _WIN32
  if(argc==1) o.mode="window";
#endif
  if(argc>1) o.mode=argv[1];
  for(int i=2;i<argc;++i) {
    const std::string a=argv[i];
    if(a=="--hud") {o.hud=true;continue;}
    if(i+1>=argc) throw std::runtime_error("Missing argument for "+a);
    const std::string v=argv[++i];
    if(a=="--scene") {o.scene=v;o.scene_selected=true;}
    else if(a=="--out") o.out=v;
    else if(a=="--preset") o.preset=number(v,kPresetCount-1);
    else if(a=="--palette") o.palette=number(v,kPaletteCount-1);
    else if(a=="--frames") o.frames=number(v,1000000);
    else if(a=="--warmup") o.warmup=number(v,100000);
    else if(a=="--samples") o.samples=number(v,10000);
    else if(a=="--stride") o.stride=number(v,10000);
    else if(a=="--seed") o.seed=number(v,UINT32_MAX);
    else if(a=="--compute") o.compute=number(v,1)!=0;
    else if(a=="--model") {
      if(v!="default"&&v!="q15"&&v!="float"&&v!="maccormack"&&v!="first-order")throw std::runtime_error("Unknown numerical model");
      o.model=v;
    }
    else if(a=="--x"||a=="--y") {
      size_t used=0;const float f=std::stof(v,&used);
      if(used!=v.size()||!std::isfinite(f)||f<0||f>1) throw std::runtime_error("Parameter must be in [0,1]");
      if(a=="--x")o.x=f;else o.y=f;
    } else throw std::runtime_error("Unknown option "+a);
  }
  return o;
}
std::string hex(uint64_t h) { std::ostringstream s;s<<std::hex<<std::setfill('0')<<std::setw(16)<<h;return s.str(); }
void list() {
  std::cout<<"{\"schema\":1,\"source\":\""<<VISIONS_SOURCE_SHA<<"\",\"source_dirty\":"<<(VISIONS_SOURCE_DIRTY?"true":"false")<<",\"build_identity\":\""<<kBuildIdentity<<"\",\"scenes\":[";
  for(size_t i=0;i<sceneCount();++i) {
    const auto& s=sceneInfo(i);if(i)std::cout<<',';
    std::cout<<"{\"id\":\""<<s.id<<"\",\"name\":\""<<s.name<<"\",\"family\":\""<<s.family
      <<"\",\"description\":"<<std::quoted(s.description)<<",\"models\":"<<(std::string(s.id)=="morphogen"?"[\"q15\",\"float\"]":std::string(s.id)=="fluid"?"[\"maccormack\",\"first-order\"]":"[\"default\"]")
      <<",\"arena_budget\":"<<s.state_bytes<<",\"seed\":"<<s.default_seed<<",\"param_x\":\""<<s.param_x<<"\",\"param_y\":\""<<s.param_y<<"\",\"presets\":[";
    for(unsigned p=0;p<kPresetCount;++p){if(p)std::cout<<',';std::cout<<'"'<<s.presets[p]<<'"';}
    std::cout<<"]}";
  }
  std::cout<<"]}\n";
}
}
int main(int argc,char** argv) {
 try {
  const Options o=parse(argc,argv);
  if(o.mode=="list"){list();return 0;}
  if(o.mode=="help"||o.mode=="--help") {
    std::cout<<"CYD-VISI0NS native evaluator "<<VISIONS_SOURCE_SHA<<"\n"
      "visions list\nvisions render --scene gate --frames 180 --out frame.ppm\n"
      "visions sequence --scene morphogen --frames 48 --stride 4 --out sequence\n"
      "visions benchmark --samples 120 --warmup 30 --out benchmark.csv\n"
      "visions window (Windows interactive viewer)\n"
      "visions window-smoke --out window.bmp (Windows GDI execution check)\n"
      "Options: --preset 0..2 --palette 0..7 --seed N --x 0..1 --y 0..1 --compute 0/1 --hud\n"
      "Models: --scene morphogen --model q15/float; --scene fluid --model maccormack/first-order.\n"
      "Benchmark --scene limits the cohort.\n";
    return 0;
  }
  std::vector<uint8_t> memory(kSceneArenaCapacity);
  display::NativeRows worker;
  if(o.compute&&!worker.begin())throw std::runtime_error("Cannot start simulation worker");
  App app(memory.data(),memory.size());
  app.setComputeExecutor(o.compute?&worker:nullptr);
  const int found=findScene(o.scene.c_str());if(found<0)throw std::runtime_error("Unknown scene "+o.scene);
  if(((o.model=="float"||o.model=="q15")&&o.scene!="morphogen")||
     ((o.model=="first-order"||o.model=="maccormack")&&o.scene!="fluid"))throw std::runtime_error("Numerical model unavailable for scene");
  const auto model=o.model=="float"?SceneModel::Float:o.model=="first-order"?SceneModel::FirstOrder:SceneModel::Default;
  if(!app.select(static_cast<size_t>(found),o.preset,o.seed,model))throw std::runtime_error(app.error());
  app.setParameters(o.x,o.y);app.setPalette(o.palette);app.setHud(o.hud);
  std::vector<uint16_t> frame(kWidth*kHeight);
  if(o.mode=="window"||o.mode=="window-smoke") {
#ifdef _WIN32
    return host::window(app,o.mode=="window-smoke"?o.out:"");
#else
    throw std::runtime_error("Interactive Win32 viewer is included in the Windows evaluator. Use render/sequence here.");
#endif
  }
  if(o.mode=="render") {
    for(unsigned n=0;n<o.frames;++n)app.step();
    host::render(app,frame.data());
    if(std::filesystem::path(o.out).extension()==".bmp")host::writeBMP(o.out,frame.data());
    else host::writePPM(o.out,frame.data());
    std::cout<<"{\"schema\":1,\"evidence\":\"native-host\",\"source\":\""<<VISIONS_SOURCE_SHA<<"\",\"source_dirty\":"<<(VISIONS_SOURCE_DIRTY?"true":"false")<<",\"build_identity\":\""<<kBuildIdentity<<"\",\"scene\":\""<<app.scene()->info().id<<"\",\"preset\":"<<o.preset
      <<",\"model\":\""<<app.modelName()<<"\",\"compute\":"<<(o.compute?"true":"false")<<",\"palette\":"<<o.palette<<",\"seed\":"<<app.seed()<<",\"steps\":"<<app.frame()<<",\"arena_bytes\":"<<app.arenaUsed()
      <<",\"frame_hash\":\""<<hex(hashBytes(frame.data(),frame.size()*2))<<"\",\"state_hash\":\""<<hex(app.scene()->stateHash())<<"\"}\n";
    return 0;
  }
  if(o.mode=="sequence") {
    if(o.frames>3600||o.stride==0)throw std::runtime_error("Sequence is bounded to 3600 frames and positive stride");
    std::filesystem::create_directories(o.out);
    for(unsigned n=0;n<o.warmup;++n)app.step();
    for(unsigned n=0;n<o.frames;++n) {
      for(unsigned s=0;s<o.stride;++s)app.step();
      host::render(app,frame.data());
      std::ostringstream name;name<<o.out<<"/"<<std::setw(5)<<std::setfill('0')<<n<<".ppm";
      host::writePPM(name.str(),frame.data());
    }
    std::cout<<"{\"evidence\":\"native-host\",\"source\":\""<<VISIONS_SOURCE_SHA<<"\",\"source_dirty\":"<<(VISIONS_SOURCE_DIRTY?"true":"false")<<",\"frames\":"<<o.frames<<",\"simulation_hz\":60,\"step_stride\":"<<o.stride<<",\"model\":\""<<app.modelName()<<"\",\"compute\":"<<(o.compute?"true":"false")<<"}\n";
    return 0;
  }
  if(o.mode=="benchmark") {
    if(o.samples==0)throw std::runtime_error("Benchmark requires samples");
    std::ofstream csv(o.out);if(!csv)throw std::runtime_error("Cannot write benchmark");
    csv<<"evidence,source,scene,preset,model,seed,compute,sample,simulation_us,raster_us,frame_hash,arena_bytes\n";
    std::cout<<"{\"schema\":1,\"evidence\":\"native-host-only\",\"source\":\""<<VISIONS_SOURCE_SHA<<"\",\"source_dirty\":"<<(VISIONS_SOURCE_DIRTY?"true":"false")<<",\"lcd_transfer\":\"NOT-RUN\",\"compute\":"<<(o.compute?"true":"false")<<",\"scenes\":[";
    bool first=true;
    for(size_t i=0;i<sceneCount();++i) {
      if(o.scene_selected&&i!=static_cast<size_t>(found))continue;
      if(!app.select(i,o.preset,o.seed,model))throw std::runtime_error(app.error());
      app.setParameters(o.x,o.y);app.setPalette(o.palette);
      for(unsigned n=0;n<o.warmup;++n){app.step();host::render(app,frame.data());}
      std::vector<uint64_t> sim,render;
      for(unsigned n=0;n<o.samples;++n) {
        const auto a=host::micros();app.step();const auto b=host::micros();host::render(app,frame.data());const auto c=host::micros();
        sim.push_back(b-a);render.push_back(c-b);
        csv<<"native-host,"<<VISIONS_SOURCE_SHA<<','<<app.scene()->info().id<<','<<o.preset<<','<<app.modelName()<<','<<app.seed()<<','<<(o.compute?1:0)<<','<<n<<','<<b-a<<','<<c-b<<','<<hex(hashBytes(frame.data(),frame.size()*2))<<','<<app.arenaUsed()<<'\n';
      }
      if(!first)std::cout<<',';first=false;
      std::cout<<"{\"scene\":\""<<app.scene()->info().id<<"\",\"model\":\""<<app.modelName()<<"\",\"sim_p50_us\":"<<host::percentile(sim,50)<<",\"sim_p99_us\":"<<host::percentile(sim,99)
        <<",\"sim_max_us\":"<<*std::max_element(sim.begin(),sim.end())<<",\"raster_p50_us\":"<<host::percentile(render,50)<<",\"raster_p99_us\":"<<host::percentile(render,99)
        <<",\"raster_max_us\":"<<*std::max_element(render.begin(),render.end())<<",\"arena_bytes\":"<<app.arenaUsed()<<"}";
    }
    std::cout<<"]}\n";return 0;
  }
  throw std::runtime_error("Unknown mode "+o.mode);
 }catch(const std::exception& e){std::cerr<<"ERROR: "<<e.what()<<'\n';return 1;}
}
