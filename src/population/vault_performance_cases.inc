        case 45: { // Crankshaft Hall: sparse fixed housings and overhead rail.
          if(dist>=15&&dist<=28&&q<=3){v.add(h,base+51,1);v.add(base+101,base+113,2);}if(rib<=2&&dist<=29)v.add(base+120,base+131,2);if(dist>=11&&dist<=14&&(wx&15u)<=2)v.add(base+66,base+76,3);break;
        }
        case 46: { // Shutterworks: compact reactor shell and guide rails.
          for(int side:{-1,1}){const int dd=std::abs(d-side*25);if(dd<=5&&rib<=5){v.add(h,base+59,1);v.add(base+59,base+115,2);}}if(rib<=2&&dist<=29)v.add(base+123,base+134,2);if(dist<=12&&rib<=2)v.add(base+92,base+103,3);break;
        }
        case 47: { // Lift Array: open shafts and high transfer decks.
          for(int side:{-1,1}){const int dd=std::abs(d-side*23);if(dd>=7&&dd<=9&&rib<=6)v.add(h,base+119,1);}if(rib<=2&&dist>=14&&dist<=29)v.add(base+105,base+116,2);if(dist>=11&&dist<=14&&(wx&15u)<=2)v.add(base+74,base+83,3);break;
        }
        case 48: { // Split Citadel: low-cost fortress shells around moving slabs.
          for(int side:{-1,1}){const int dd=std::abs(d-side*29);if(dd<=5&&rib<=6){v.add(h,base+63,1);v.add(base+63,base+112,2);}}if(rib<=2&&dist<=29)v.add(base+120,base+131,2);break;
        }
        case 49: { // Phase Viaduct: piers and a minimal high truss.
          for(int side:{-1,1}){const int dd=std::abs(d-side*24);if(dd<=4&&rib<=4){v.add(h,base+80,1);v.add(base+80,base+102,2);}}if(rib<=2&&dist<=28)v.add(base+119,base+130,2);if(dist>=18&&dist<=21&&(wx&15u)<=2)v.add(base+106,base+115,3);break;
        }
        case 50: { // Aperture Furnace: compact fixed ring foundation.
          if(dist>=24&&dist<=29){v.add(h,base+65,1);if(rib<=5)v.add(base+65,base+104,2);}if(rib<=2&&dist<=28)v.add(base+117,base+129,2);if(dist<=11&&q<=2)v.add(base+89,base+101,3);break;
        }
        case 51: { // Cilia Reactor: rooted sparse stalk field.
          if(dist>10&&q<=3)v.add(h,base+56,1);if(rib<=2&&dist>=14&&dist<=26)v.add(base+101,base+112,2);if(dist>=11&&dist<=14&&q<=1)v.add(base+65,base+76,3);break;
        }
        case 52: { // Anemone Vault: sparse stems under animated crowns.
          if(dist>10&&q<=4&&q<=2)v.add(h,base+79,1);if(rib<=3&&dist<=25){const int arch=base+67+std::max(0,23-dist);v.add(arch,arch+12,2);if(dist>=22)v.add(h,arch,1);}break;
        }
        case 53: { // Cellheart Gate: permanent side buttresses and upper rail.
          for(int side:{-1,1}){const int dd=std::abs(d-side*24);if(dd<=5&&rib<=4){v.add(h,base+72,1);v.add(base+72,base+91,2);}}if(rib<=2&&dist<=27)v.add(base+113,base+124,2);if(dist>=12&&dist<=15&&q<=1)v.add(base+54,base+65,3);break;
        }
        case 54: { // Railfall: descending terraces and sparse belt rails.
          const int terrace=std::min(6,std::max(0,dist-8)/4);if(dist>8)v.add(h,base+7+terrace*7,1);for(int side:{-1,1}){const int dd=std::abs(d-side*20);if(dd<=3){v.add(base+72,base+83,2);if(rib<=2)v.add(h,base+72,1);}}if(rib<=2&&dist<=28)v.add(base+108,base+119,2);if(dist>=11&&dist<=14&&q<=1)v.add(base+43,base+55,3);break;
        }
        case 55: { // Ore Elevator: descending open shafts and guide columns.
          for(int side:{-1,1}){const int dd=std::abs(d-side*26);if(dd<=5&&rib<=6){v.add(h,base+96,1);v.add(base+96,base+113,2);}if(std::abs(d-side*21)<=5&&rib<=2)v.add(base+119,base+130,2);}if(dist>=14&&dist<=18&&q<=1)v.add(base+48,base+59,3);break;
        }
        case 56: { // Lava Lock: descending hot locks with simple gate rails.
          if(rib<=4&&dist<=28){const int vault=base+63+std::max(0,26-dist);v.add(vault,vault+15,2);if(dist>=24)v.add(h,vault,1);}if(dist>=14&&dist<=20&&q<=2){v.add(h,base+55,1);v.add(base+55,base+69,3);}if(rib<=2&&dist<=26)v.add(base+110,base+121,2);break;
        }
