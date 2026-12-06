    // Performance-built moving solids: sparse predicates, frame-global phases,
    // and no per-cell procedural sine/hash work.
    uint32_t allowed=UINT32_MAX;
    if(dist<=7){const unsigned lo=unsigned(clamp(base+theme().margin-16,0,256)/8),hi=unsigned((clamp(base+theme().margin+24+16,0,256)+7)/8);if(lo<hi)allowed&=~volumeBand(lo,hi);}
    auto addFast=[&](int lo,int hi,unsigned material){dynamicAdd(bits,mats,lo,hi,material,allowed);};
    int g0=0,g1=0;
    if(prep){g0=prep->global0;g1=prep->global1;}
    else if(world_==45||world_==47||world_==52||world_==55){g0=dynamicOsc(atFrame*384u,18);g1=dynamicOsc(atFrame*384u+32768u,18);}
    else if(world_==46||world_==50||world_==53||world_==56)g0=dynamicOsc(atFrame*512u,7);
    else if(world_==48)g0=dynamicOsc(atFrame*448u,8);
    else if(world_==49)g0=dynamicOsc(atFrame*384u,12);
    else if(world_==51)g0=dynamicOsc(atFrame*352u,12);
    else if(world_==54)g0=dynamicOsc(atFrame*448u,10);
    switch(world_){
      case 45: { // Crankshaft Hall
        if(dist>=16&&dist<=27&&(wx&15u)<=3){const int lift=base+65+(((wx>>2)&1u)?g0:g1);addFast(lift,lift+23,2);if((wx&7u)<=1)addFast(lift+23,lift+31,3);}break;
      }
      case 46: { // Shutterworks
        const int aperture=19+g0;if(std::abs(dist-aperture)<=2&&rib<=6){addFast(base+58,base+111,2);if(rib<=2)addFast(base+111,base+121,3);}break;
      }
      case 47: { // Lift Array
        if(dist>=15&&dist<=29&&q<=4){const int lift=base+62+(((wx>>3)&1u)?g0:g1);addFast(lift,lift+11,2);if(q<=1)addFast(lift+11,lift+19,3);}break;
      }
      case 48: { // Split Citadel
        const int slide=21+g0;if((std::abs(d-slide)<=3||std::abs(d+slide)<=3)&&rib<=6){addFast(base+48,base+105,2);if(rib<=2)addFast(base+105,base+118,3);}break;
      }
      case 49: { // Phase Viaduct
        if(rib<=3&&dist<=28){const int deck=base+86+g0;addFast(deck,deck+11,2);if(dist>=20)addFast(deck+11,deck+18,3);}break;
      }
      case 50: { // Aperture Furnace
        const int target=20+g0;if(std::abs(dist-target)<=2&&rib<=6){addFast(base+62,base+104,2);if(rib<=2)addFast(base+104,base+116,3);}break;
      }
      case 51: { // Cilia Reactor
        if(dist>10&&q<=3){const int top=base+75+(((wx+wy)&4u)?g0:-g0);addFast(base+55,top,1);addFast(top,top+14,2);if(q<=1)addFast(top+14,top+22,3);}break;
      }
      case 52: { // Anemone Vault
        if(dist>10&&q<=4){const int top=base+78+(((wx>>2)&1u)?g0:g1);addFast(top-8,top+9,2);if(q<=1)addFast(top+9,top+19,3);}break;
      }
      case 53: { // Cellheart Gate
        const int gate=19+g0;if(dist>=gate&&dist<=gate+4&&rib<=5){addFast(base+68,base+91,2);if(rib<=2)addFast(base+91,base+103,3);}break;
      }
      case 54: { // Railfall
        const int phase=(int(wx)+int(atFrame>>2))&15;if(dist>=15&&dist<=23&&phase<=3){const int h=base+49+((phase&1)?8:0);addFast(h,h+10,2);if(phase==0)addFast(h+10,h+17,3);}break;
      }
      case 55: { // Ore Elevator
        for(int side:{-1,1})if(std::abs(d-side*21)<=4&&rib<=5){const int h=base+64+(side>0?g0:g1);addFast(h,h+17,2);if(rib<=2)addFast(h+17,h+25,3);}break;
      }
      case 56: { // Lava Lock
        const int aperture=19+g0;if(std::abs(dist-aperture)<=3&&rib<=5){addFast(base+53,base+91,1);addFast(base+91,base+105,3);}break;
      }
      default: break;
    }
