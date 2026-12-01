// Execute production commands, worker and scheduler using narrow host APIs.
// The transcript is a native fixture, never physical performance evidence.
#define VLAB_OILSLICK 1
#define VLAB_RENAISSANCE 1
#define VLAB_OPT_O3 1
#define VLAB_SOURCE_DIGEST "host-model-source-not-a-firmware-image"
#include "vcr_main_model/model.h"
#include "../src/main.cpp"
#include <fstream>
#include <iostream>

int main(int argc,char **argv) {
 if(argc!=2){std::cerr<<"usage: vcr_main_check transcript.log\n";return 2;}
 std::ofstream log(argv[1]);if(!log)return 2;
 unsigned commands=0,frames=0,composites=0,negative=0;
 auto command=[&](const std::string &c,bool emit=true,bool error=false){
  Serial.output.clear();for(char ch:c)Serial.input.push_back(ch);Serial.input.push_back('\n');readCommands();
  const bool got_error=Serial.output.find("ERROR,")!=std::string::npos;
  model::require(got_error==error,"unexpected command success/error status");
  if(emit)log<<"HOST_COMMAND,tx="<<c<<'\n'<<Serial.output;
  model::require(!lcd.pending()&&!lcd.active()&&g_vcr_job.load()==nullptr,"command leaked DMA/job ownership");
  ++commands;
 };
 try {
  log<<"HOST_MODEL,scope=actual_main_cpp_native_API_model,physical=NOT-RUN,timing=host_plus_synthetic_yield,heap=synthetic\n";
  setup();model::require(g_live_flow&&g_live_enabled&&g_mode==3&&g_rows==8,"owner auto-start");
  command("STOP");command("ID");
  model::require(Serial.output.find("DEVICE,mac=b8:bb:11:82:b2:24")!=std::string::npos,"MAC byte order");
  const uint32_t baseline[]={0x3db6142eU,0xe8d39a2eU,0x6418ae66U};
  std::array<uint16_t,320*240> independent{};
  for(int mode:{2,3})for(const char *variant:{"reference","exact","fast","rich"}) {
   command(std::string("MODE ")+std::to_string(mode));command(std::string("FLOWMODEL ")+variant);
   for(int rows:{4,8,16}) {
    command(std::string("ROWS ")+std::to_string(rows));command("VCRCHECK");
    for(unsigned p=0;p<3;++p) {
     model::require(renderVcrFrame(p,17,true).completed,"actual worker frame completes");
     vl::renderOilFlowPrepared(independent.data(),0,0,320,240);
     model::require(independent==lcd.image,"actual DMA equals independent serial raster");
     if(g_flow_variant==vl::OilFlowVariant::Reference||g_flow_variant==vl::OilFlowVariant::Exact)
      model::require(vcrPreparedHash()==baseline[p],"physical predecessor frame17 hash");
     ++frames;
    }
   }
   command("ROWS 8");
   const unsigned polls=lcd.touch_polls,labels=lcd.labels;
   command("VCRFRAMES");const unsigned writes=lcd.submissions;
   command("VCRCOMPUTE");model::require(lcd.submissions==writes,"compute command emits no LCD writes");
   model::require(lcd.touch_polls==polls&&lcd.labels==labels,"benchmarks exclude touch and labels");
  }
  // Exercise the production typed submission, not merely the wire producer.
  for(int mode:{2,3}) {
   configureMode(mode);
   for(int rows:{4,8,16})for(unsigned s=0;s<vl::kCompositeSceneCount;++s)
    for(int variant:{0,1,2})for(bool pipeline:{false,true}) {
     g_rows=rows;
     auto scene=static_cast<vl::CompositeScene>(s);
     renderCompositeFrame(scene,variant,pipeline,17);
     vl::renderCompositeReference(independent.data(),0,0,320,240,scene,17);
     model::require(independent==lcd.image,"actual compositor DMA differs from native reference");
     ++composites;
    }
  }
  command("FLOWMODEL exact");command("SNAP vcr-oil4 17");
  model::require(Serial.output.find("fnv32=6418ae66")!=std::string::npos,"snapshot command output");
  model::fail_task=true;command("MODE 3",false,true);
  model::require(g_mode==2&&!g_render_worker&&model::live_tasks==0,"worker failure serial fallback");++negative;
  command("MODE 3");
  command("FLOWMODEL fast");model::require(renderVcrFrame(0,17,false).completed,"prepare FAST control");
  command("FLOWMODEL exact");vl::oilFlowTestFailNextAllocation();
  unsigned writes=lcd.submissions;command("VCRCHECK",false,true);
  model::require(lcd.submissions==writes&&vl::oilFlowMatches(17,0,vl::OilFlowVariant::Fast),"VCR allocation failure preserves old state");++negative;
  vl::oilFlowTestFailNextAllocation();command("FLOWCHECK",false,true);
  model::require(lcd.submissions==writes,"legacy check refuses failed preparation");++negative;
  vl::oilFlowTestFailNextAllocation();command("FLOWFRAMES",false,true);
  model::require(lcd.submissions==writes,"legacy timings refuse failed preparation");++negative;
  command("MODE 5");command("DEMO cellular");liveDraw();liveDraw();command("STOP");
  command("MODE 3");command("FLOWMODEL exact");command("DEMO oil2");
  g_owner_gesture.reset();model::touch=false;delay(20);loop();
  model::touch=true;delay(20);loop();model::touch=false;delay(100);loop();delay(40);loop();
  model::require(g_flow_variant==vl::OilFlowVariant::Fast,"actual owner tap selects FAST");
  model::touch=true;delay(20);loop();model::touch=false;delay(900);loop();delay(40);loop();
  model::require(g_flow_preset==1,"actual owner hold changes preset");
  model::require(!lcd.pending()&&!lcd.active()&&g_vcr_job.load()==nullptr,"owner gesture drains jobs");
  command("STOP");command("MODE 2");releaseTiles();
  model::require(model::live_tasks==0,"all native tasks released");
  log<<"HOST_MODEL_PASS,commands="<<commands<<",exact_frames="<<frames<<",composite_frames="<<composites<<",negative_cases="<<negative<<",physical=NOT-RUN\n";
  std::cout<<"PASS,vcr-main-model,commands="<<commands<<",exact_frames="<<frames<<",composite_frames="<<composites<<",negative_cases="<<negative<<",physical=NOT-RUN\n";
 }catch(const std::exception &e){std::cerr<<"FAIL,vcr-main-model,"<<e.what()<<'\n';if(g_render_worker)configureMode(2);return 1;}
}
