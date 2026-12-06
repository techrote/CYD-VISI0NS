// Classic vector-arcade-inspired visual demonstrations, not game simulations.
// Original silhouettes, bounded geometry, inherited projection and light cores.
 void arcadeStars(unsigned id,int z,int base,uint32_t key){
  for(unsigned i=0;i<4;++i){
   const uint32_t k=mix(key^i*0x85ebca6bu);
   const int x=int(k&127u)-64,y=int((k>>8)&95u)-48,zz=z+int((k>>16)&31u)*256;
   const Vec a=point(zz,base,x,y);
   emit(a,{a.x+128,a.y,a.z},(id+i)&1u,7);
  }
 }
 void arcade(unsigned id,int z,int base,int next,uint32_t p,uint32_t key){
  switch(world_){
   case 57:{ // Asteroid Drift: irregular rotating paired rock cages.
    arcadeStars(id,z,base,key);
    for(int side:{-1,1}){
     const uint32_t k=mix(key^uint32_t(side)*0x27d4eb2du);
     const int cx=side*(20+int(k&15u))+osc(p,7),cy=int((k>>8)&31u)-15,rad=7+int((k>>16)&7u);
     std::array<Vec,14> v{};
     for(unsigned j=0;j<7;++j){const uint32_t a=j*65536u/7u;const int r=rad-3+int(mix(k^j*7919u)&7u);
      for(unsigned layer=0;layer<2;++layer){
       Vec q=rotate(z,base,osc(a+16384u,r),osc(a,r),(layer?1:-1)*(rad/2+2),p/2u+uint32_t(side)*8192u);
       q.x+=cx*256;q.y+=cy*256;v[layer*7+j]=q;
      }}
     for(unsigned j=0;j<7;++j){const unsigned n=(j+1)%7;
      emit(v[j],v[n],0,15);emit(v[7+j],v[7+n],1,12);
      if(j%2==0)emit(v[j],v[7+j],0,12);
     }
     const Vec shard=point(z+12*256,base,cx+side*13,cy-8+osc(p*2u,4));
     emit(shard,{shard.x+2*256,shard.y+2*256,shard.z+256},1,10);
    }break;
   }
   case 58:{ // Interceptor Swarm: original angular silhouettes in crossing flights.
    arcadeStars(id,z,base,key);
    for(int s=-1;s<=1;++s){
     const uint32_t q=p+uint32_t(s)*16384u;
     const int cx=s*25+osc(q,11),cy=osc(q+16384u,9)+(s==0?8:-8);
     const int zz=z+osc(q,7*256)+(s==0?10*256:0);
     auto v=[&](int x,int y,int d){Vec a=rotate(zz,base,x,y,d,q/2u);a.x+=cx*256;a.y+=cy*256;return a;};
     const std::array<Vec,8> a={v(0,5,11),v(-13,0,-5),v(-6,-2,-1),v(0,-4,-8),
      v(6,-2,-1),v(13,0,-5),v(-3,4,1),v(3,4,1)};
     for(unsigned j=0;j<6;++j)emit(a[j],a[(j+1)%6],0,15);
     emit(a[0],a[6],1,13);emit(a[6],a[7],2,12);emit(a[7],a[0],1,13);
     emit(a[6],a[3],1,10);emit(a[7],a[3],1,10);
     emit(v(0,-2,-9),v(0,-2,-17-osc(q,3)),1,11);
    }break;
   }
   case 59:{ // Command Citadel: tiered central fortress and slow rotating defenses.
    arcadeStars(id,z,base,key);
    if((id&3u)==0){
     auto v=[&](unsigned k,unsigned level){const uint32_t a=k*8192u+p/2u;
      const int r=level?17:30;
      return point(z+(level?16:-7)*256,base,osc(a,r),osc(a+16384u,r*4/5));};
     for(unsigned k=0;k<8;++k){
      emit(v(k,0),v(k+1,0),0,15);emit(v(k,1),v(k+1,1),1,14);
      emit(v(k,0),v(k,1),0,11);
      const Vec tip=rp(z-10*256,base,p/2u+k*8192u,36,29,3);
      emit(v(k,0),tip,1,13);emit(tip,v(k+1,0),1,10);
     }
     ring(z+3*256,base,p,9,9,6,2,14);
     ring(z+20*256,base,0,36,29,8,1,9);
    }
    for(int s:{-1,1}){emit(point(z,base,s*29,-21),point(z+Spacing,next,s*29,-21),0,9);
     emit(point(z,base,s*29,-21),point(z+8*256,base,s*24,-17),1,10);}
    break;
   }
   case 60:{ // Tempest Well: descending twelve-lane web and advancing crawlers.
    auto v=[&](unsigned k,unsigned j){const unsigned t=(id*2u+k)&31u;
     const uint32_t a=j*65536u/12u+uint32_t(osc(t*2048u,3000));
     const int r=33+osc(t*4096u,6);
     return rp(z+int(k)*Spacing/2,lerp(base,next,int(k),2),a,r,r*4/5);};
    for(unsigned k=0;k<2;++k)for(unsigned j=0;j<12;++j){
     emit(v(k,j),v(k,(j+1)%12),0,13);emit(v(k,j),v(k+1,j),1,11);
    }
    const unsigned lane=(id*5u)%12u;
    const int f=8+osc(phase_+id*8192u,6);
    const Vec a=v(0,lane),b=v(1,lane);
    const Vec c{lerp(a.x,b.x,f,16),lerp(a.y,b.y,f,16),lerp(a.z,b.z,f,16)};
    const Vec other=v(0,(lane+1)%12);
    const Vec tip{c.x+(other.x-a.x)/3,c.y+(other.y-a.y)/3,c.z+3*256};
    const Vec tail{c.x+(other.x-a.x)/3,c.y+(other.y-a.y)/3,c.z-3*256};
    emit(c,tip,2,15);emit(tip,tail,1,14);emit(tail,c,2,15);
    break;
   }
   case 61:{ // Prism Trench: continuous wall rails, ribs, grilles and center dashes.
    auto v=[&](unsigned k,int x,int y){return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),x,y);};
    for(int s:{-1,1}){
     const int h=18+int((key>>(s>0?8:0))&7u);
     for(int y:{-25,-9,18})emit(v(0,s*28,y),v(4,s*28,y),y<0?1u:0u,13);
     emit(v(0,s*28,-25),v(0,s*28,h),0,15);
     emit(v(0,s*28,h),v(0,s*40,h+4),0,13);
     emit(v(0,s*28,-25),v(0,s*17,-25),1,11);
     for(unsigned k=1;k<4;++k)emit(v(k,s*28,-20),v(k,s*28,-9+int((key>>(k*3u))&7u)),1,11);
     emit(v(0,s*17,-25),v(4,s*17,-25),1,10);
    }
    emit(v(0,-5,-24),v(1,-5,-24),2,12);
    emit(v(2,5,-24),v(3,5,-24),2,12);
    break;
   }
   case 62:{ // Lattice Reactor: sparse repeating square chambers and octahedral cores.
    for(unsigned k=0;k<4;++k){
     const uint32_t a=k*16384u+8192u,b=(k+1)*16384u+8192u;
     emit(rp(z,base,a,42,34),rp(z,base,b,42,34),0,14);
     emit(rp(z,base,a,42,34),rp(z+Spacing,next,a,42,34),1,10);
     emit(rp(z,base,a,42,34),rp(z+Spacing/2,base,a+8192u,31,26),0,11);
    }
    if((id&1u)==0){
     std::array<Vec,6> v{};const int r=11+osc(p,3);
     for(unsigned i=0;i<6;++i){const int a=i&1u?r:-r;v[i]=rotate(z+16*256,base,i/2==0?a:0,i/2==1?a:0,i/2==2?a:0,p);}
     for(unsigned a=0;a<6;++a)for(unsigned b=a+1;b<6;++b)if(a/2!=b/2)emit(v[a],v[b],(a+b)&1u,15);
     ring(z+16*256,base,p/2u,22,18,8,1,10);
    }break;
   }
   case 63:{ // Wire Ridge: open ground horizon, angular ridge chains and grid.
    for(int s:{-1,1}){
     Vec a=point(z,base,s*28,-25);
     for(unsigned k=1;k<=5;++k){const uint32_t h=mix(key^k*7919u^uint32_t(s)*0x27d4eb2du);
      const Vec b=point(z+int(k&1u)*5*256,base,s*(28+int(k)*15),k==5?-25:-21+int(h&31u));
      emit(a,b,0,13);a=b;
     }
     emit(point(z,base,s*14,-25),point(z+Spacing,next,s*14,-25),1,11);
     emit(point(z,base,s*28,-25),point(z+Spacing,next,s*28,-25),1,8);
    }
    emit(point(z,base,-28,-25),point(z,base,28,-25),1,9);
    if(id%4u==1u)wireBox(z,base,22,-20,6,5,8,11);
    break;
   }
   case 64:{ // Vector Outpost: pyramids, radars and squat original rover silhouettes.
    for(int s:{-1,1}){
     const int cx=s*(30+int((key>>5)&3u)),cy=-24;
     if((id&1u)==0){
      const int h=21+int(key&7u);
      const Vec top=point(z,base,cx,cy+h);
      std::array<Vec,4> v={point(z-12*256,base,cx-12,cy),point(z-12*256,base,cx+12,cy),
       point(z+12*256,base,cx+12,cy),point(z+12*256,base,cx-12,cy)};
      for(unsigned j=0;j<4;++j){emit(v[j],v[(j+1)%4],0,14);emit(v[j],top,1,13);}
      const Vec t=point(z,base,cx,cy+h+15);emit(top,t,0,13);
      for(unsigned j=0;j<8;++j){const uint32_t a=p+j*8192u,b=a+8192u;
       emit({t.x+osc(a,8*256),t.y+osc(a+16384u,4*256),t.z},
            {t.x+osc(b,8*256),t.y+osc(b+16384u,4*256),t.z},2,10);}
     }else{
      wireBox(z,base,cx,cy+5,10,4,12,12);wireBox(z,base,cx,cy+12,5,3,6,14);
      emit(point(z,base,cx,cy+14),point(z+osc(p,14*256),base,cx+osc(p+16384u,14),cy+14),2,11);
     }
     emit(point(z,base,s*18,cy),point(z+Spacing,next,s*18,cy),1,9);
    }
    emit(point(z,base,-18,-24),point(z,base,18,-24),0,8);break;
   }
   case 65:{ // Neon Badlands: mesas, open arches and sparse desert road.
    for(int s:{-1,1}){
     const int cx=s*36,h=7+int((key>>(s>0?8:0))&15u);
     if((id&1u)==0){
      const int bot=-26,top=bot+h+13;std::array<Vec,6> lo{},hi{};
      for(unsigned j=0;j<6;++j){const uint32_t a=j*65536u/6u;
       lo[j]=point(z+osc(a,15*256),base,cx+osc(a+16384u,15),bot);
       hi[j]=point(z+osc(a,10*256),base,cx+osc(a+16384u,10),top);}
      for(unsigned j=0;j<6;++j){emit(lo[j],lo[(j+1)%6],1,10);emit(hi[j],hi[(j+1)%6],0,15);emit(lo[j],hi[j],0,12);}
     }else{
      Vec a=point(z,base,s*19,-26);
      for(unsigned j=1;j<=5;++j){const uint32_t t=j*32768u/5u;const Vec b=point(z,base,cx-s*osc(t+16384u,17),-26+osc(t,26));
       emit(a,b,j&1u,14);a=b;}
     }
     emit(point(z,base,s*12,-26),point(z+Spacing,next,s*12,-26),1,10);
    }
    emit(point(z,base,-12,-26),point(z,base,12,-26),2,8);break;
   }
   case 66:{ // Star Lance: crisp slanted gate markers on open flight lanes.
    arcadeStars(id,z,base,key);
    for(int s:{-1,1}){
     const int cx=s*(23+osc(p,5));const int h=16+int((key>>(s>0?8:0))&7u);
     const Vec a=point(z,base,cx,-h),b=point(z,base,cx+s*9,0),c=point(z,base,cx,h);
     emit(a,b,0,15);emit(b,c,0,15);
     emit(a,point(z+Spacing/2,base,cx,-h),1,10);emit(c,point(z+Spacing/2,base,cx,h),1,10);
     const int cy=osc(p+uint32_t(s)*8192u,7);
     auto marker=[&](unsigned k){const uint32_t a=p/2u+k*16384u;Vec q=rp(z+12*256,base+cy,a,6,5,3);q.x+=cx*256;return q;};
     for(unsigned k=0;k<4;++k)emit(marker(k),marker(k+1),1,12);
    }
    if((id&1u)==0)ring(z,base,8192u,39,31,4,0,13);
    break;
   }
   case 67:{ // Gravitar Orbit: planetary meridians, orbit rails and satellites.
    arcadeStars(id,z,base,key);
    if((id&3u)==0){
     const int cx=id&4u?18:-18;
     auto v=[&](unsigned j,unsigned k){const uint32_t a=j*65536u/10u,b=k*32768u/4u;
      const int r=osc(b,23);Vec q=rotate(z,base,osc(a,r),osc(b+16384u,23),osc(a+16384u,r),p/2u);q.x+=cx*256;return q;};
     for(unsigned j=0;j<10;++j)for(unsigned k=0;k<5;++k){
      if(k>0&&k<4)emit(v(j,k),v((j+1)%10,k),0,13);
      if(k<4)emit(v(j,k),v(j,k+1),0,11);}
     auto orbit=[&](uint32_t a){Vec q=rotate(z,base,osc(a,32),osc(a+16384u,14),osc(a+16384u,28),p/2u);q.x+=cx*256;return q;};
     for(unsigned j=0;j<24;++j)emit(orbit(j*65536u/24u),orbit((j+1)*65536u/24u),1,14);
     const Vec c=orbit(p*2u);
     emit({c.x-3*256,c.y,c.z},{c.x+3*256,c.y,c.z},2,15);
     emit({c.x,c.y-3*256,c.z},{c.x,c.y+3*256,c.z},2,15);
    }
    break;
   }
   case 68:{ // Lunar Vector: descending lunar valleys and illuminated landing pads.
    for(int s:{-1,1}){
     const int h=15+int((key>>(s>0?12:0))&15u);
     const Vec a=point(z,base,s*19,-24),b=point(z+7*256,base,s*35,-24+h),c=point(z+13*256,base,s*54,-12+int(key&7u));
     emit(a,b,0,14);emit(b,c,0,13);
     emit(a,point(z+Spacing,next,s*19,-24),1,10);
     emit(b,point(z+Spacing,next,s*33,-20),0,10);
    }
    if((id&3u)==0){
     const int w=10,cy=-24;
     const std::array<Vec,4> v={point(z-9*256,base,-w,cy),point(z-9*256,base,w,cy),
      point(z+9*256,base,w,cy),point(z+9*256,base,-w,cy)};
     for(unsigned k=0;k<4;++k)emit(v[k],v[(k+1)%4],1,15);
     for(int s:{-1,1})emit(point(z-5*256,base,s*4,cy),point(z+5*256,base,s*4,cy),2,14);
     emit(point(z,base,-4,cy),point(z,base,4,cy),2,14);
     // An original landing-craft silhouette, hovering off the guide lane.
     const int cx=(id&4u)?26:-26,alt=-4+osc(p,6),zz=z+7*256;
     const Vec a=point(zz,base,cx-6,alt),b=point(zz,base,cx+6,alt),
       c=point(zz,base,cx+4,alt+8),d=point(zz,base,cx-4,alt+8);
     emit(a,b,0,14);emit(b,c,0,14);emit(c,d,0,14);emit(d,a,0,14);
     emit(a,point(zz,base,cx-10,alt-5),1,12);emit(b,point(zz,base,cx+10,alt-5),1,12);
     emit(point(zz,base,cx-10,alt-5),point(zz,base,cx-6,alt-5),1,11);
     emit(point(zz,base,cx+6,alt-5),point(zz,base,cx+10,alt-5),1,11);
     emit(point(zz,base,cx-3,alt),point(zz,base,cx,alt-5-osc(p*3u,3)),2,12);
     emit(point(zz,base,cx,alt-5-osc(p*3u,3)),point(zz,base,cx+3,alt),2,12);
    }else{
     emit(point(z,base,-3,-24),point(z+10*256,base,-3,-24),1,12);
     emit(point(z,base,3,-24),point(z+10*256,base,3,-24),1,12);
    }break;
   }
  }
 }
 // Sparse, purely decorative vector instrument marks; no claimed gameplay state.
 void arcadeHud(){
  auto line=[&](int x,int y,int u,int v,uint8_t light){
   if(count_==Capacity){++dropped_;return;}
   if(!screenClip(x,y,u,v))return;
   segments_[count_++]={int16_t(x),int16_t(y),int16_t(u),int16_t(v),light,0};
  };
  const int h=horizon();
  if(world_==58||world_==59||world_==61||world_==63||world_==64||world_==66||world_==68){
   for(int s:{-1,1}){line(160+s*8,h,160+s*15,h,0x66);line(160,h+s*7,160,h+s*12,0x66);}
   line(160,h,160,h,0x77);
  }
  for(int s:{-1,1}){
   const int x=160+s*147;
   line(x,13,x-s*14,13,0x70);line(x,13,x,20,0x70);
   line(x,226,x-s*14,226,0x07);line(x,226,x,219,0x07);
  }
  if(world_==60||world_==61||world_==66||world_==68){
   for(int k=-2;k<=2;++k){const int y=h+k*10;line(22,y,22+(k==0?10:5),y,0x44);line(297,y,297-(k==0?10:5),y,0x44);}
   const int y=h+osc(travel_/2u,16);line(22,y,29,y,0x77);
  }
 }
