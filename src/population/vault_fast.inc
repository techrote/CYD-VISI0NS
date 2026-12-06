  void fastDynamicColumn(unsigned gx,unsigned gy,uint32_t& bits,uint16_t& mats,uint32_t atFrame,int cachedCenter=999)const{
    const unsigned wx=gx*2u+1u,wy=gy*2u+1u;
    const int centerY=cachedCenter==999?center(int(wx*256u))/256:cachedCenter;
    const int base=datum(wx),d=int(wy)-centerY,dist=std::abs(d),rib=std::abs(int(wx&31u)-16),lx=int(wx&15u)-8,ly=int(wy&15u)-8,q=std::max(std::abs(lx),std::abs(ly));
    uint32_t allowed=UINT32_MAX;
    if(dist<=7){const unsigned lo=unsigned(clamp(base+theme().margin-16,0,256)/8),hi=unsigned((clamp(base+theme().margin+24+16,0,256)+7)/8);if(lo<hi)allowed&=~volumeBand(lo,hi);}
    auto add=[&](int lo,int hi,unsigned m){dynamicAdd(bits,mats,lo,hi,m,allowed);};
    const auto glob=[&](uint32_t mul,int amp,int slot=0){return atFrame==frame_?(slot?dynamicGlobal1_:dynamicGlobal0_):dynamicOsc(atFrame*mul+(slot?32768u:0u),amp);};
    switch(world_){
      case 45: { // Ram Array: sparse side rams share one cached phase.
        if(dist>=16&&dist<=29&&(wx&15u)<=3u){const int lift=glob(448u,16)+((int(wy)&3)-1)*3;add(base+56+lift,base+84+lift,2);add(base+84+lift,base+94+lift,3);}break;
      }
      case 46: { // Pulse Shutters: global breathing aperture, no per-cell hash.
        const int aperture=18+glob(640u,6);if(rib<=6&&std::abs(dist-aperture)<=2){add(base+54,base+111,2);if(rib<=2)add(base+111,base+121,3);}break;
      }
      case 47: { // Lift Cascade: integer phased platforms rather than per-cell sine.
        if(dist>=16&&dist<=28&&q<=5){const int phase=int((atFrame/4u+(wx>>1)+(wy>>2)*3u)&31u)-15,lift=base+62+phase;add(lift,lift+9,2);if(q<=2)add(lift+9,lift+17,3);}break;
      }
      case 48: { // Folding Causeway: one globally oscillating overhead deck.
        if(rib<=3&&dist<=28){const int deck=base+86+glob(320u,12);add(deck,deck+11,2);if(dist>=20)add(deck+11,deck+18,3);}break;
      }
      case 49: { // Slideworks: paired translating slabs on fixed rails.
        const int slide=20+glob(448u,8);if(rib<=6&&(std::abs(d-slide)<=3||std::abs(d+slide)<=3)){add(base+48,base+104,2);if(rib<=2)add(base+104,base+114,3);}break;
      }
      case 50: { // Phase Terraces: cheap stepped slab phase.
        if(dist>=12&&dist<=28&&rib<=5){const int phase=int((atFrame/3u+wx/4u)&7u),deck=base+65+phase*4;add(deck,deck+10,2);if((phase&3)==0)add(deck+10,deck+18,3);}break;
      }
      case 51: { // Gill Engine: two membranes pulse from one shared phase.
        const int open=20+glob(352u,7);if(rib<=5&&(std::abs(d-open)<=3||std::abs(d+open)<=3)){add(base+61,base+96,2);if(rib<=2)add(base+96,base+107,3);}break;
      }
      case 52: { // Tendril Mill: opposed stalk lifts use antiphase globals.
        for(int side : {-1,1})if(std::abs(d-side*22)<=4&&rib<=5){const int lift=base+72+(side>0?glob(416u,12,0):glob(416u,12,1));add(lift,lift+22,2);if(rib<=2)add(lift+22,lift+31,3);}break;
      }
      case 53: { // Spore Bellows: parity-shifted caps share one global breath.
        if(dist>11&&q<=5){const int phase=int((atFrame/4u+((wx>>2)^(wy>>2))*5u)&15u)-7,top=base+82+phase*2;add(top-8,top+9,2);if(q<=2)add(top+9,top+18,3);}break;
      }
      case 54: { // Rail Drop: integer conveyor blocks advance down two rails.
        const int phase=(int(wx)+int(atFrame/2u))&15;if(dist>=15&&dist<=24&&phase<=3){const int deck=base+48+((phase&1)?8:0);add(deck,deck+9,2);if(phase==0)add(deck+9,deck+17,3);}break;
      }
      case 55: { // Turbine Chasm: antiphase counter-masses use two cached globals.
        for(int side : {-1,1})if(std::abs(d-side*22)<=4&&rib<=5){const int lift=base+65+(side>0?glob(448u,20,0):glob(448u,20,1));add(lift,lift+16,2);if(rib<=2)add(lift+16,lift+25,3);}break;
      }
      case 56: { // Cooling Shaft: sparse moving frost slabs around the descent.
        if(dist>=13&&dist<=25&&rib<=4){const int shift=glob(384u,14)+(((wx>>3)&1)?6:-6),deck=base+72+shift;add(deck,deck+10,2);if(((wx+wy)&7u)==0)add(deck+10,deck+18,3);}break;
      }
      default: break;
    }
  }
