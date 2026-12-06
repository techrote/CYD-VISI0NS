  int dynamicOsc(uint32_t p,int amplitude)const{return sine(p)*amplitude/32768;}
  void dynamicAdd(uint32_t& bits,uint16_t& mats,int lo,int hi,unsigned material,uint32_t allowed)const{
    const unsigned a=unsigned(clamp(lo,0,256)/8),b=unsigned((clamp(hi,0,256)+7)/8);
    if(a>=b)return;
    const uint32_t added=volumeBand(a,b)&allowed;
    if(!added)return;
    bits|=added;
    for(unsigned j=a/4;j<=(b-1)/4;++j){
      if(!(added&(uint32_t(15)<<(j*4u))))continue;
      const unsigned shift=j*2u;
      mats=uint16_t((mats&~(3u<<shift))|((material&3u)<<shift));
    }
  }
  void dynamicColumn(unsigned gx,unsigned gy,uint32_t& bits,uint16_t& mats,uint32_t atFrame,const DynamicPrep* prep=nullptr)const{
    if(world_<33)return;
    const unsigned wx=gx*2u+1u,wy=gy*2u+1u;
    const int base=prep?prep->datum[gx]:datum(wx),d=int(wy)-(prep?prep->center[gx]:center(int(wx*256u))/256),dist=std::abs(d);
    const int rib=std::abs(int(wx&31u)-16),lx=int(wx&15u)-8,ly=int(wy&15u)-8;
    const int q=std::max(std::abs(lx),std::abs(ly));
    if(world_>=45){
#include "vault_performance_dynamic.inc"
      return;
    }
    const uint32_t key=prep?prep->key[(wy/16u)*8u+(wx/16u)]:mix(seed_^(wx/16u)*0x9e3779b9u^(wy/16u)*0x85ebca6bu);
    const uint32_t p=atFrame*512u+(key&8191u);
    const unsigned block=(wy/16u)*8u+(wx/16u);
    const int keyWave=prep?prep->keyWave[block]:sine(world_==35?atFrame*448u+(key&16383u):world_==40?atFrame*352u+(key&32767u):p);
    auto keyOsc=[&](int amplitude){return keyWave*amplitude/32768;};
    // Apply the same reserved route envelope as the immutable backing map.
    // Clip additions before assigning materials; never erase backing solids.
    uint32_t allowed=UINT32_MAX;
    if(dist<=7){
      const unsigned lo=unsigned(clamp(base+theme().margin-16,0,256)/8);
      const unsigned hi=unsigned((clamp(base+theme().margin+24+16,0,256)+7)/8);
      if(lo<hi)allowed&=~volumeBand(lo,hi);
    }
    auto add=[&](int lo,int hi,unsigned material){dynamicAdd(bits,mats,lo,hi,material,allowed);};
    switch(world_){
      case 33: { // Piston Foundry: independent side pistons pump against fixed gantries.
        if(dist>=15&&dist<=29&&(wx&15u)<=4u){
          const int lift=dynamicOsc(p+uint32_t(wy)*701u,18);
          add(base+54+lift,base+86+lift,2);
          add(base+86+lift,base+96+lift,3);
        }
        break;
      }
      case 34: { // Shutter Reactor: paired shutters breathe toward and away from the core.
        const int aperture=18+(prep?prep->global0:dynamicOsc(atFrame*640u,7));
        if(std::abs(dist-aperture)<=2&&rib<=7){
          const int top=base+112+keyOsc(6);
          add(base+52,top,2);
          add(top,top+10,3);
        }
        break;
      }
      case 35: { // Liftworks: independent platforms travel vertically inside side shafts.
        if(dist>=16&&dist<=29&&q<=5){
          const int lift=base+57+keyOsc(29);
          add(lift,lift+10,2);
          if(q<=2)add(lift+10,lift+18,3);
        }
        break;
      }
      case 36: { // Iris Temple: a square-ring iris expands and contracts overhead.
        const int gx0=int(wx&31u)-16,r=std::max(std::abs(gx0),dist);
        const int target=18+dynamicOsc(atFrame*512u+uint32_t((gx0+32)*313),5);
        if(std::abs(r-target)<=2){
          const int z=base+79+keyOsc(7);
          add(z,z+17,(unsigned((gx0+d)&4)?2u:3u));
        }
        break;
      }
      case 37: { // Sliding Bastion: two massive walls translate laterally on fixed rails.
        const int slide=20+(prep?prep->global0:dynamicOsc(atFrame*448u,7));
        if((std::abs(d-slide)<=3||std::abs(d+slide)<=3)&&rib<=7){
          add(base+44,base+108,2);
          if(rib<=2)add(base+108,base+121,3);
        }
        break;
      }
      case 38: { // Phase Bridge: an overhead deck oscillates vertically without entering the eye corridor.
        if(rib<=3&&dist<=29){
          const int deck=base+84+dynamicOsc(atFrame*384u+uint32_t((dist+32)*911),14);
          add(deck,deck+12,2);
          if(dist>=20)add(deck+12,deck+20,3);
        }
        break;
      }
      case 39: { // Coral Engine: outer coral lobes pulse around stable stems.
        const int radius=5+int((key>>5)&3u),r2=lx*lx+ly*ly;
        if(dist>9&&r2<radius*radius){
          const int top=base+73+int((key>>9)&23u)+keyOsc(10);
          const int thick=(radius*radius-r2)/4;
          add(top-8-thick,top+8+thick,2);
          if(r2<=radius*radius/3)add(top+8,top+19,3);
        }
        break;
      }
      case 40: { // Mycelial Breather: suspended caps inflate and relax asynchronously.
        const int radius=5+int((key>>6)&3u),r2=lx*lx+ly*ly;
        if(dist>10&&r2<=radius*radius){
          const int breathe=keyOsc(12);
          const int top=base+82+int((key>>10)&15u)+breathe;
          add(top-8-(radius*radius-r2)/5,top+9,2);
          if(r2<=4)add(top+9,top+21,3);
        }
        break;
      }
      case 41: { // Rootheart Gate: paired root valves pulse above the traversable channel.
        const int gate=18+(prep?prep->global0:dynamicOsc(atFrame*512u,5));
        if(dist>=gate&&dist<=gate+5&&rib<=5){
          const int crown=base+70+dynamicOsc(p,8);
          add(crown,crown+21,2);
          if(rib<=2)add(crown+21,crown+33,3);
        }
        break;
      }
      case 42: { // Conveyor Abyss: emissive blocks advance along side belts during the descent.
        const int phase=(int(wx)+int(atFrame/3u))&15;
        if(dist>=15&&dist<=24&&phase<=4){
          const int deck=base+48+((phase&1)?9:0);
          add(deck,deck+10,2);
          if(phase<=1)add(deck+10,deck+18,3);
        }
        break;
      }
      case 43: { // Counterweight Chasm: opposed elevator masses move in antiphase.
        for(int side : {-1,1}){
          if(std::abs(d-side*22)<=4&&rib<=6){
            const int lift=base+64+(prep?(side>0?prep->global0:prep->global1):dynamicOsc(atFrame*416u+uint32_t(side>0?0u:32768u),27));
            add(lift,lift+18,2);
            if(rib<=2)add(lift+18,lift+28,3);
          }
        }
        break;
      }
      case 44: { // Forge Elevator: a travelling overhead cage and molten lift blocks.
        if(rib<=3&&dist<=27){
          const int cage=base+88+(prep?prep->global0:dynamicOsc(atFrame*384u,17));
          add(cage,cage+12,2);
          if(dist>=19)add(cage+12,cage+20,3);
        }
        if(dist>=14&&dist<=20&&q<=4){
          const int lift=base+52+keyOsc(21);
          add(lift,lift+15,1);
          if(q<=1)add(lift+15,lift+25,3);
        }
        break;
      }
      default: break;
    }
  }
  uint64_t dynamicSignature(unsigned& changed)const{
    changed=0;
    if(world_<33||frame_%17u)return 0;
    uint64_t h=1469598103934665603ull;
    for(unsigned gy=0;gy<64;gy+=4)for(unsigned gx=0;gx<64;gx+=4){
      const unsigned i=gy*Side+gx;
      uint32_t bits=occupancy_[i];uint16_t mats=materials_[i];
      const uint32_t before=bits;const uint16_t beforeM=mats;
      dynamicColumn(gx,gy,bits,mats,frame_);
      if(bits!=before||mats!=beforeM){++changed;h=hashWord(h,gx|(gy<<8));h=hashWord(h,bits);h=hashWord(h,mats);}
    }
    return changed?h:0;
  }
