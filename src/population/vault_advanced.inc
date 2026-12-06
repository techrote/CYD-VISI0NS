  int dynamicOsc(uint32_t p,int amplitude)const{return sine(p)*amplitude/32768;}
  void prepareDynamic(uint32_t atFrame){
    dynamicGlobal0_=dynamicGlobal1_=0;
    switch(world_){
      case 34: dynamicGlobal0_=dynamicOsc(atFrame*640u,7); break;
      case 37: dynamicGlobal0_=dynamicOsc(atFrame*448u,7); break;
      case 41: dynamicGlobal0_=dynamicOsc(atFrame*512u,5); break;
      case 43:
        dynamicGlobal0_=dynamicOsc(atFrame*416u,27);
        dynamicGlobal1_=dynamicOsc(atFrame*416u+32768u,27);
        break;
      case 44: dynamicGlobal0_=dynamicOsc(atFrame*384u,17); break;
      case 45: dynamicGlobal0_=dynamicOsc(atFrame*448u,16); break;
      case 46: dynamicGlobal0_=dynamicOsc(atFrame*640u,6); break;
      case 48: dynamicGlobal0_=dynamicOsc(atFrame*320u,12); break;
      case 49: dynamicGlobal0_=dynamicOsc(atFrame*448u,8); break;
      case 51: dynamicGlobal0_=dynamicOsc(atFrame*352u,7); break;
      case 52: dynamicGlobal0_=dynamicOsc(atFrame*416u,12); dynamicGlobal1_=dynamicOsc(atFrame*416u+32768u,12); break;
      case 53: dynamicGlobal0_=dynamicOsc(atFrame*384u,10); break;
      case 55: dynamicGlobal0_=dynamicOsc(atFrame*448u,20); dynamicGlobal1_=dynamicOsc(atFrame*448u+32768u,20); break;
      case 56: dynamicGlobal0_=dynamicOsc(atFrame*384u,14); break;
      default: break;
    }
  }
  int frameOsc(uint32_t atFrame,uint32_t mul,int amplitude,int cached,int slot=0)const{
    if(atFrame==frame_&&cached)return slot?dynamicGlobal1_:dynamicGlobal0_;
    return dynamicOsc(atFrame*mul+(slot?32768u:0u),amplitude);
  }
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
  void dynamicColumn(unsigned gx,unsigned gy,uint32_t& bits,uint16_t& mats,uint32_t atFrame,int cachedCenter=999)const{
    if(world_<33)return;
    const unsigned wx=gx*2u+1u,wy=gy*2u+1u;
    const int rough=std::abs(int(wy)-64),rib=std::abs(int(wx&31u)-16),lx=int(wx&15u)-8,ly=int(wy&15u)-8;
    const int q=std::max(std::abs(lx),std::abs(ly)),r2=lx*lx+ly*ly;
    // Cheap conservative rejection before center(), mix() or sine(). center()/256
    // can move at most five cells from 64, so these bounds preserve exact output.
    switch(world_){
      case 33: if((wx&15u)>4u||rough<10||rough>34)return; break;
      case 34: if(rib>7||rough<4||rough>32)return; break;
      case 35: if(q>5||rough<11||rough>34)return; break;
      case 36: if(std::abs(int(wx&31u)-16)>25||rough>30)return; break;
      case 37: if(rib>7||rough<5||rough>35)return; break;
      case 38: if(rib>3||rough>34)return; break;
      case 39: if(r2>=64||rough<=4)return; break;
      case 40: if(r2>64||rough<=5)return; break;
      case 41: if(rib>5||rough<8||rough>33)return; break;
      case 42: if(rough<10||rough>29)return; break;
      case 43: if(rib>6||rough<13||rough>31)return; break;
      case 44: if(rough>32||(rib>3&&q>4))return; break;
      default: return;
    }
    const int base=datum(wx),centerY=cachedCenter==999?center(int(wx*256u))/256:cachedCenter,d=int(wy)-centerY,dist=std::abs(d);
    uint32_t allowed=UINT32_MAX;
    if(dist<=7){
      const unsigned lo=unsigned(clamp(base+theme().margin-16,0,256)/8);
      const unsigned hi=unsigned((clamp(base+theme().margin+24+16,0,256)+7)/8);
      if(lo<hi)allowed&=~volumeBand(lo,hi);
    }
    auto add=[&](int lo,int hi,unsigned material){dynamicAdd(bits,mats,lo,hi,material,allowed);};
    auto keyFor=[&](){return mix(seed_^(wx/16u)*0x9e3779b9u^(wy/16u)*0x85ebca6bu);};
    switch(world_){
      case 33: {
        if(dist>=15&&dist<=29&&(wx&15u)<=4u){const uint32_t key=keyFor(),p=atFrame*512u+(key&8191u);const int lift=dynamicOsc(p+uint32_t(wy)*701u,18);add(base+54+lift,base+86+lift,2);add(base+86+lift,base+96+lift,3);} break;
      }
      case 34: {
        const int aperture=18+frameOsc(atFrame,640u,7,1);if(std::abs(dist-aperture)<=2&&rib<=7){const uint32_t key=keyFor(),p=atFrame*512u+(key&8191u);const int top=base+112+dynamicOsc(p,6);add(base+52,top,2);add(top,top+10,3);} break;
      }
      case 35: {
        if(dist>=16&&dist<=29&&q<=5){const uint32_t key=keyFor();const int lift=base+57+dynamicOsc(atFrame*448u+(key&16383u),29);add(lift,lift+10,2);if(q<=2)add(lift+10,lift+18,3);} break;
      }
      case 36: {
        const int gx0=int(wx&31u)-16,r=std::max(std::abs(gx0),dist),target=18+dynamicOsc(atFrame*512u+uint32_t((gx0+32)*313),5);if(std::abs(r-target)<=2){const uint32_t key=keyFor(),p=atFrame*512u+(key&8191u);const int z=base+79+dynamicOsc(p,7);add(z,z+17,(unsigned((gx0+d)&4)?2u:3u));} break;
      }
      case 37: {
        const int slide=20+frameOsc(atFrame,448u,7,1);if((std::abs(d-slide)<=3||std::abs(d+slide)<=3)&&rib<=7){add(base+44,base+108,2);if(rib<=2)add(base+108,base+121,3);} break;
      }
      case 38: {
        if(rib<=3&&dist<=29){const int deck=base+84+dynamicOsc(atFrame*384u+uint32_t((dist+32)*911),14);add(deck,deck+12,2);if(dist>=20)add(deck+12,deck+20,3);} break;
      }
      case 39: {
        const uint32_t key=keyFor();const int radius=5+int((key>>5)&3u);if(dist>9&&r2<radius*radius){const uint32_t p=atFrame*512u+(key&8191u);const int top=base+73+int((key>>9)&23u)+dynamicOsc(p,10),thick=(radius*radius-r2)/4;add(top-8-thick,top+8+thick,2);if(r2<=radius*radius/3)add(top+8,top+19,3);} break;
      }
      case 40: {
        const uint32_t key=keyFor();const int radius=5+int((key>>6)&3u);if(dist>10&&r2<=radius*radius){const int breathe=dynamicOsc(atFrame*352u+(key&32767u),12),top=base+82+int((key>>10)&15u)+breathe;add(top-8-(radius*radius-r2)/5,top+9,2);if(r2<=4)add(top+9,top+21,3);} break;
      }
      case 41: {
        const int gate=18+frameOsc(atFrame,512u,5,1);if(dist>=gate&&dist<=gate+5&&rib<=5){const uint32_t key=keyFor(),p=atFrame*512u+(key&8191u);const int crown=base+70+dynamicOsc(p,8);add(crown,crown+21,2);if(rib<=2)add(crown+21,crown+33,3);} break;
      }
      case 42: {
        const int phase=(int(wx)+int(atFrame/3u))&15;if(dist>=15&&dist<=24&&phase<=4){const int deck=base+48+((phase&1)?9:0);add(deck,deck+10,2);if(phase<=1)add(deck+10,deck+18,3);} break;
      }
      case 43: {
        for(int side : {-1,1})if(std::abs(d-side*22)<=4&&rib<=6){const int lift=base+64+(atFrame==frame_?(side>0?dynamicGlobal0_:dynamicGlobal1_):dynamicOsc(atFrame*416u+uint32_t(side>0?0u:32768u),27));add(lift,lift+18,2);if(rib<=2)add(lift+18,lift+28,3);} break;
      }
      case 44: {
        if(rib<=3&&dist<=27){const int cage=base+88+frameOsc(atFrame,384u,17,1);add(cage,cage+12,2);if(dist>=19)add(cage+12,cage+20,3);}if(dist>=14&&dist<=20&&q<=4){const uint32_t key=keyFor(),p=atFrame*512u+(key&8191u);const int lift=base+52+dynamicOsc(p,21);add(lift,lift+15,1);if(q<=1)add(lift+15,lift+25,3);} break;
      }
      default: break;
    }
  }
  uint64_t dynamicSignature(unsigned& changed)const{
    changed=0;if(world_<33||frame_%17u)return 0;uint64_t h=1469598103934665603ull;
    for(unsigned gy=0;gy<64;gy+=4)for(unsigned gx=0;gx<64;gx+=4){const unsigned i=gy*Side+gx;uint32_t bits=occupancy_[i];uint16_t mats=materials_[i];const uint32_t before=bits;const uint16_t beforeM=mats;if(world_>=45)fastDynamicColumn(gx,gy,bits,mats,frame_);else dynamicColumn(gx,gy,bits,mats,frame_);if(bits!=before||mats!=beforeM){++changed;h=hashWord(h,gx|(gy<<8));h=hashWord(h,bits);h=hashWord(h,mats);}}
    return changed?h:0;
  }
