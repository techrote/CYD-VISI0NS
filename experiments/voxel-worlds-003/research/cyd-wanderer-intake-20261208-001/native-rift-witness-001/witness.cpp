// Host-only test. See README for generation of worlds_probe.inc.
#include "worlds_probe.inc"
#include "visions/app.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <queue>
#include <vector>
#include <algorithm>

using namespace visions;
using namespace visions::population;

struct Sample {
  std::vector<uint8_t> buf=std::vector<uint8_t>(110000);
  Arena arena{buf.data(),buf.size()};
  Worlds w{};
  Sample(uint32_t seed,bool carve):w(0,false) {
    assert(w.init(arena,seed,1));
    if(carve) {
      w.carveRiftChasms(seed);
      w.max_height_=*std::max_element(w.height_,w.height_+16384);
      w.project(.5f);
    }
    assert(w.beginTravel());
  }
  bool blocked(int x,int y) {return w.blocksCamera(x*256+128,y*256+128,88);}
  void preview(const char* name) {
    Palette p{};makePalette(1,p);
    FILE* f=fopen(name,"wb");assert(f);
    uint16_t row[kWidth];
    for(int y=0;y<kHeight;++y){w.renderSpan(0,y,kWidth,row,RenderContext{p,{}});fwrite(row,2,kWidth,f);}
    fclose(f);
  }
};

int main() {
  constexpr uint32_t canonical=1464816204u;
  int traversed=0;
  size_t minAdded=16384,maxAdded=0;
  for(uint32_t n=0;n<64;++n){
    const uint32_t seed=n==0?canonical:mix(canonical+n*2551u);
    Sample a(seed,false),b(seed,true);
    assert(a.arena.used()==101376 && b.arena.used()==a.arena.used());
    std::vector<bool> visited(16384);
    std::queue<int> q;
    const auto add=[&](int x,int y) {
      x&=127;y&=127;
      int i=y*128+x;
      if(!visited[i]&&!b.blocked(x,y)){visited[i]=true;q.push(i);}
    };
    add(9,riftCenterCell(seed,9));
    while(!q.empty()){
      const int i=q.front();q.pop();
      add(i%128-1,i/128); add(i%128+1,i/128);
      add(i%128,i/128-1); add(i%128,i/128+1);
    }
    size_t added=0;
    for(int y=0;y<128;++y)for(int x=0;x<128;++x) {
      const int i=y*128+x,d=wrappedDistance(y,riftCenterCell(seed,x));
      if(d<=8) {
        assert(a.w.height_[i]==b.w.height_[i]);
        assert(a.w.loadMaterial(i)==b.w.loadMaterial(i));
      }
      if(!b.blocked(x,y)&&a.blocked(x,y)){assert(visited[i]);++added;}
    }
    assert(added>1300);
    minAdded=std::min(minAdded,added);maxAdded=std::max(maxAdded,added);
    for(int side:{-1,1}){
      int mouths=0;
      for(int x=1;x<127;++x) {
        const auto opening=[&](int xx){return !b.blocked(xx,riftCenterCell(seed,xx)+20*side);};
        if(!opening(x)||opening(x-1))continue;
        const int left=x;
        while(x+1<127&&opening(x+1))++x;
        assert(x-left+1>=8);
        ++mouths;
        if(n!=0)continue;
        const int center=(x+left)/2,cy=riftCenterCell(seed,center);
        const int startX=(center-5)*256+128,startY=cy*256+128;
        auto pose=[&](Sample& s){s.w.camera_x_=startX;s.w.camera_y_=startY;s.w.angle_=0;s.w.course_=CourseControl{};s.w.course_.active=true;};
        pose(a);pose(b);
        FrameContext f{};f.defer_projection=true;
        if(side==-1&&mouths==1){b.w.refreshProjection(f);b.preview("main-east.raw");}
        for(Sample* s:{&a,&b}){
          assert(s->w.travelInput(side<0?20:300,true));
          for(int k=0;k<84;++k)s->w.update(f);
          assert(s->w.travelInput(0,false));
        }
        if(mouths==1){
          a.w.refreshProjection(f);b.w.refreshProjection(f);
          a.preview(side<0?"north-stock.raw":"south-stock.raw");
          b.preview(side<0?"north-branch.raw":"south-branch.raw");
        }
        const auto h=b.w.angle_;
        for(int k=0;k<255;++k){a.w.update(f);b.w.update(f);}
        assert(b.w.angle_==h);
        assert(side*(b.w.camera_y_-startY)>23*256);
        assert(side*(a.w.camera_y_-startY)<13*256);
        ++traversed;
      }
      assert(mouths==3);
    }
    if(n==0){
      FILE* fp=fopen("canonical-height.raw","wb");assert(fp);
      fwrite(b.w.height_,1,16384,fp);fclose(fp);
    }
  }
  printf("PASS: 64 seeds; six distinct side mouths per seed; all %zu-%zu newly passable cells connected; river core unchanged; arena 101376 bytes unchanged; %d canonical real steering entries with heading held and stock stopped.\n",minAdded,maxAdded,traversed);
}


