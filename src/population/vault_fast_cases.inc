        case 45: { // Ram Array static rails and housings.
          if(dist>=14&&dist<=30&&rib<=3){v.add(base+102,base+115,2);if(dist>=25)v.add(h,base+102,1);}if(dist>=16&&dist<=28&&q<=3){v.add(h,base+48,1);v.add(base+94,base+106,2);}if(dist>=11&&dist<=14&&q<=2)v.add(base+46,base+60,3);break;
        }
        case 46: { // Pulse Shutters static reactor pylons.
          for(int side:{-1,1}){const int dd=std::abs(d-side*25);if(dd<=5&&rib<=6){v.add(h,base+59,1);v.add(base+59,base+116,2);}}if(rib<=2&&dist<=29)v.add(base+122,base+134,2);if(dist<=11&&rib<=2)v.add(base+91,base+104,3);break;
        }
        case 47: { // Lift Cascade shaft frames.
          for(int side:{-1,1}){const int dd=std::abs(d-side*22);if(dd>=7&&dd<=10&&rib<=6)v.add(h,base+118,1);}if(rib<=3&&dist>=14&&dist<=29)v.add(base+106,base+117,2);if(dist>=11&&dist<=14&&(wx&15u)<=2)v.add(base+72,base+82,3);break;
        }
        case 48: { // Folding Causeway piers and high truss.
          for(int side:{-1,1}){const int dd=std::abs(d-side*24);if(dd<=4&&rib<=5){v.add(h,base+81,1);v.add(base+81,base+101,2);}}if(rib<=3&&dist<=28)v.add(base+119,base+130,2);if(dist>=12&&dist<=15&&q<=2)v.add(base+50,base+63,3);break;
        }
        case 49: { // Slideworks fortress rails.
          for(int side:{-1,1}){const int dd=std::abs(d-side*29);if(dd<=5&&rib<=6){v.add(h,base+61,1);v.add(base+61,base+111,2);}}if(rib<=2&&dist<=29)v.add(base+120,base+131,2);if(dist>=10&&dist<=13&&q<=2)v.add(base+47,base+59,3);break;
        }
        case 50: { // Phase Terraces fixed supports.
          const int terrace=std::min(6,std::max(0,dist-9)/4);if(dist>9)v.add(h,base+8+terrace*7,1);if(rib<=3&&dist<=28)v.add(base+112,base+123,2);if(dist>=13&&dist<=16&&(wx&15u)<=2)v.add(base+48,base+58,3);break;
        }
        case 51: { // Gill Engine buttresses.
          for(int side:{-1,1}){const int dd=std::abs(d-side*24);if(dd<=5&&rib<=5){v.add(h,base+74,1);v.add(base+74,base+101,2);}}if(rib<=3&&dist<=27)v.add(base+115,base+127,2);if(dist>=11&&dist<=14&&q<=2)v.add(base+52,base+64,3);break;
        }
        case 52: { // Tendril Mill roots and overhead spine.
          for(int side:{-1,1}){const int dd=std::abs(d-side*22);if(dd<=4&&rib<=5)v.add(h,base+77,1);}if(rib<=3&&dist<=27)v.add(base+112,base+124,2);if(dist>=12&&dist<=16&&q<=2)v.add(base+51,base+63,3);break;
        }
        case 53: { // Spore Bellows rooted stems.
          if(dist>11&&q<=2)v.add(h,base+80,1);if(rib<=4&&dist<=26){const int arch=base+68+std::max(0,24-dist)*2;v.add(arch,arch+13,2);if(dist>=22)v.add(h,arch,1);}if(dist>=12&&dist<=15&&q<=2)v.add(base+50,base+62,3);break;
        }
        case 54: { // Rail Drop descending rails and terraces.
          const int terrace=std::min(7,std::max(0,dist-8)/4);if(dist>8)v.add(h,base+7+terrace*8,1);for(int side:{-1,1})if(std::abs(d-side*20)<=4){v.add(base+70,base+82,2);if(rib<=2)v.add(h,base+70,1);}if(rib<=3&&dist<=28)v.add(base+108,base+120,2);if(dist>=11&&dist<=14&&q<=2)v.add(base+45,base+57,3);break;
        }
        case 55: { // Turbine Chasm rails and axle bridge.
          for(int side:{-1,1}){const int dd=std::abs(d-side*27);if(dd<=5&&rib<=6){v.add(h,base+99,1);v.add(base+99,base+116,2);}if(std::abs(d-side*22)<=5&&rib<=2)v.add(base+121,base+132,2);}if(rib<=3&&dist<=13)v.add(base+108,base+120,3);break;
        }
        case 56: { // Cooling Shaft descending ice/metal nave.
          if(rib<=4&&dist<=28){const int vault=base+66+std::max(0,26-dist)*2;v.add(vault,vault+15,2);if(dist>=23)v.add(h,vault,1);}for(int side:{-1,1})if(std::abs(d-side*19)<=4&&rib<=5)v.add(h,base+74,1);if(dist>=14&&dist<=19&&q<=3)v.add(base+54,base+67,3);break;
        }
