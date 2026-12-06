        case 33: { // Piston Foundry: fixed gantries, side housings and overhead service decks.
          if(dist>=14&&dist<=29&&rib<=3){v.add(base+105,base+119,2);if(dist>=24)v.add(h,base+105,1);}
          if(dist>=17&&dist<=27&&q<=3){v.add(h,base+49,1);v.add(base+96,base+109,2);}
          if((wx&15u)>=5&&(wx&15u)<=9&&dist>=12&&dist<=16)v.add(base+122,base+132,3);
          break;
        }
        case 34: { // Shutter Reactor: static reactor spine and rails for moving shutters.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*24);
            if(dd<=5&&rib<=6){v.add(h,base+55,1);v.add(base+55,base+119,2);if(dd<=1)v.add(base+119,base+134,3);}
          }
          if(rib<=2&&dist<=29)v.add(base+126,base+138,2);
          if(dist<=12&&rib<=2)v.add(base+92,base+108,3);
          break;
        }
        case 35: { // Liftworks: tall shaft walls and fixed transfer bridges.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*22);
            if(dd>=7&&dd<=10&&rib<=7)v.add(h,base+126,1);
            if(dd<=9&&rib<=2)v.add(base+118,base+132,2);
          }
          if(rib<=3&&dist>=14&&dist<=30)v.add(base+104,base+116,2);
          if(dist>=11&&dist<=14&&(wx&15u)<=2)v.add(base+70,base+82,3);
          break;
        }
        case 36: { // Iris Temple: fixed radial sanctuary around the animated overhead iris.
          const int gx0=int(wx&31u)-16,r=std::max(std::abs(gx0),dist);
          if(r>=24&&r<=29){v.add(h,base+72,1);if(r<=26)v.add(base+72,base+108,2);}
          if(rib<=3&&dist>=13&&dist<=27)v.add(base+116,base+128,2);
          if(dist>=11&&dist<=15&&q<=2)v.add(base+94,base+106,3);
          break;
        }
        case 37: { // Sliding Bastion: fortress foundations and horizontal guide rails.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*29);
            if(dd<=5&&rib<=7){v.add(h,base+64,1);v.add(base+64,base+116,2);}
          }
          if(rib<=2&&dist<=30){v.add(base+121,base+133,2);if(dist>=26)v.add(h,base+121,1);}
          if(dist>=10&&dist<=13&&(wx&15u)<=3)v.add(base+45,base+57,3);
          break;
        }
        case 38: { // Phase Bridge: high piers and trusses beneath the moving deck.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*24);
            if(dd<=4&&rib<=5){v.add(h,base+80,1);v.add(base+80,base+104,2);}
          }
          if(rib<=3&&dist<=29)v.add(base+120,base+132,2);
          if(dist>=18&&dist<=22&&(wx&15u)>=5&&(wx&15u)<=10)v.add(base+108,base+119,3);
          break;
        }
        case 39: { // Coral Engine: permanent reef stems and engine-like ring foundations.
          const int radius=5+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>9&&r2<=radius*radius&&r2<=5)v.add(h,base+76+int((key>>9)&15u),1);
          if(rib<=3&&dist>=14&&dist<=25){v.add(base+100,base+113,2);if(dist>=22)v.add(h,base+100,1);}
          if(dist>=11&&dist<=14&&q<=2)v.add(base+50,base+64,3);
          break;
        }
        case 40: { // Mycelial Breather: rooted stems and porous overhead lattice.
          const int r2=lx*lx+ly*ly;
          if(dist>10&&r2<=5)v.add(h,base+83+int((key>>10)&15u),1);
          if(rib<=4&&dist<=26){const int arch=base+67+std::max(0,24-dist)*2;v.add(arch,arch+14,2);if(dist>=22)v.add(h,arch,1);}
          if(dist>=16&&dist<=20&&(wx&15u)<=2)v.add(base+112,base+124,3);
          break;
        }
        case 41: { // Rootheart Gate: permanent buttress roots and vascular high bridge.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*24);
            if(dd<=5&&rib<=5){const int top=base+76+std::max(0,5-dd)*5;v.add(h,top,1);v.add(top,top+19,2);}
          }
          if(rib<=3&&dist<=27)v.add(base+114,base+128,2);
          if(dist>=12&&dist<=16&&q<=2)v.add(base+53,base+69,3);
          break;
        }
        case 42: { // Conveyor Abyss: descending terraces, belt supports and luminous machinery.
          const int terrace=std::min(7,std::max(0,dist-8)/4);if(dist>8)v.add(h,base+8+terrace*8,1);
          for(int side : {-1,1}){const int dd=std::abs(d-side*20);if(dd<=4){v.add(base+72,base+85,2);if(rib<=2)v.add(h,base+72,1);}}
          if(rib<=3&&dist<=29)v.add(base+112,base+124,2);
          if(dist>=12&&dist<=16&&(wx&15u)<=2)v.add(base+44,base+55,3);
          break;
        }
        case 43: { // Counterweight Chasm: deep shaft walls and fixed counterweight rails.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*27);
            if(dd<=5&&rib<=7){v.add(h,base+103,1);v.add(base+103,base+121,2);}
            if(std::abs(d-side*22)<=6&&rib<=2)v.add(base+125,base+137,2);
          }
          if(rib<=3&&dist<=13)v.add(base+111,base+124,3);
          if(dist>=14&&dist<=18&&q<=2)v.add(base+49,base+61,3);
          break;
        }
        case 44: { // Forge Elevator: descending forge nave, cage rails and molten side chambers.
          if(rib<=4&&dist<=29){const int vault=base+68+std::max(0,27-dist)*2;v.add(vault,vault+17,2);if(dist>=24)v.add(h,vault,1);}
          for(int side : {-1,1}){const int dd=std::abs(d-side*19);if(dd<=4&&rib<=5)v.add(h,base+77,1);}
          if(dist>=14&&dist<=20&&q<=3){v.add(h,base+56,1);v.add(base+56,base+72,3);}
          if(rib<=2&&dist<=27)v.add(base+121,base+133,2);
          break;
        }
