// Sixth Prism expansion: original classic vector-arcade visual motifs.
// All geometry uses the existing bounded projected-segment buffer.
 int roadCenter(unsigned q)const{
  q%=Loop;
  return osc(q/2u,14*256)+osc(q,5*256);
 }
 Vec roadPoint(unsigned id,int z,int base,int next,unsigned k,unsigned n,int x,int y)const{
  const int dz=int(k)*Spacing/int(n);
  Vec v=point(z+dz,lerp(base,next,int(k),int(n)),x,y);
  v.x+=roadCenter(id*Spacing+unsigned(dz));
  return v;
 }
 // Small original angular vehicle with a low nose, cabin and four wheels.
 void arcadeRacer(Vec c,uint32_t p,int width){
  auto v=[&](int x,int y,int z){return Vec{c.x+x*width*256/7,c.y+y*256,c.z+z*256};};
  std::array<Vec,8> body={v(-7,0,-10),v(7,0,-10),v(5,0,11),v(-5,0,11),
   v(-4,6,-5),v(4,6,-5),v(3,4,4),v(-3,4,4)};
  for(unsigned j=0;j<4;++j){emit(body[j],body[(j+1)%4],0,15);emit(body[4+j],body[4+(j+1)%4],1,13);emit(body[j],body[j+4],0,12);}
  for(int s:{-1,1})for(int d:{-7,7}){
   const int x=s*8;
   emit(v(x,-2,d-3),v(x,3,d-3),1,12);emit(v(x,3,d-3),v(x,3,d+3),1,12);
   emit(v(x,3,d+3),v(x,-2,d+3),1,12);emit(v(x,-2,d+3),v(x,-2,d-3),1,12);
  }
  const Vec a=v(-4,1,-11),b=v(4,1,-11);
  emit(a,b,2,14);emit(v(0,1,-11),v(0,1,-15-osc(p,2)),1,10);
 }
 void vectorArcade(unsigned id,int z,int base,int next,uint32_t p,uint32_t key){
  switch(world_){
   case 69:{ // Vector Dogfight: opposing delta-wing craft, open starfield.
    arcadeStars(id,z,base,key);
    for(int s:{-1,1}){
     const uint32_t q=phase_+id*4096u+uint32_t(s)*16384u;
     const int cx=s*23+osc(q,8),cy=osc(q+16384u,12),zz=z+osc(q,6*256);
     auto v=[&](int x,int y,int d){Vec a=rotate(zz,base,x,y,d,q/3u);a.x+=cx*256;a.y+=cy*256;return a;};
     const std::array<Vec,8> a={v(0,2,14),v(-16,0,-5),v(-7,-2,-8),v(0,0,-11),v(7,-2,-8),v(16,0,-5),v(-3,5,-4),v(3,5,-4)};
     for(unsigned j=0;j<6;++j)emit(a[j],a[(j+1)%6],0,15);
     emit(a[0],a[6],1,13);emit(a[0],a[7],1,13);emit(a[6],a[7],2,13);
     emit(a[6],a[3],1,11);emit(a[7],a[3],1,11);
     emit(v(-7,0,-9),v(-7,0,-17-osc(q*2u,3)),1,10);
     emit(v(7,0,-9),v(7,0,-17-osc(q*2u,3)),1,10);
    }break;
   }
   case 70:{ // Comet Pursuit: asymmetric spinning heads and curved luminous tails.
    arcadeStars(id,z,base,key);
    for(int s:{-1,1}){
     const uint32_t q=p+uint32_t(s)*16384u;
     const int cx=s*(20+int(key&7u))+osc(q,7),cy=osc(q+16384u,14);
     const Vec c=point(z+12*256,base,cx,cy);
     std::array<Vec,6> a{};for(unsigned j=0;j<6;++j){
      const int r=j&1u?5:8;const uint32_t t=q+j*65536u/6u;
      a[j]={c.x+osc(t,r*256),c.y+osc(t+16384u,r*256),c.z+osc(t*2u,4*256)};
     }
     for(unsigned j=0;j<6;++j)emit(a[j],a[(j+1)%6],0,15);
     emit(a[0],a[3],2,12);emit(a[1],a[4],1,11);
     for(int strand=-1;strand<=1;++strand){
      Vec prev=c;
      for(unsigned j=1;j<=6;++j){const int k=int(j);
       const Vec v{c.x+(-s*k*2+strand*k+osc(q+j*4096u,k))*256,
        c.y+(-k*2+osc(q+j*8192u,k))*256,c.z-k*5*256};
       emit(prev,v,strand==0?0u:1u,unsigned(14-k));prev=v;}
     }
    }break;
   }
   case 71:{ // Dreadnought Run: huge asymmetrical wire capital ships.
    arcadeStars(id,z,base,key);
    if(id&1u)break;
    const int cx=(id&2u)?35:-35,cy=4+osc(p,5);
    auto v=[&](int x,int y,int d){return point(z+d*256,base,cx+x,cy+y);};
    const std::array<Vec,8> hull={v(-19,-5,-20),v(19,-5,-20),v(9,-5,22),v(-9,-5,22),
     v(-11,7,-15),v(11,7,-15),v(6,3,19),v(-6,3,19)};
    for(unsigned k=0;k<4;++k){emit(hull[k],hull[(k+1)%4],0,14);emit(hull[4+k],hull[4+(k+1)%4],1,13);emit(hull[k],hull[4+k],0,12);}
    wireBox(z-5*256,base,cx,cy+12,6,5,9,14);
    for(int s:{-1,1}){
     wireBox(z-18*256,base,cx+s*13,cy-2,5,4,6,13);
     emit(v(s*13,0,-24),v(s*13,0,-36-osc(p,4)),2,11);
     emit(v(s*6,16,-5),v(s*6,25,-5),1,12);
     emit(v(s*6,25,-5),v(s*12,25,-5),2,11);}
    break;
   }
   case 72:{ // Vector Grand Prix: winding open road, rival racers and lap markers.
    auto v=[&](unsigned k,int x,int y){return roadPoint(id,z,base,next,k,4,x,y);};
    for(unsigned k=0;k<4;++k){
     for(int s:{-1,1}){emit(v(k,s*27,-23),v(k+1,s*27,-23),0,15);
      emit(v(k,s*30,-20),v(k+1,s*30,-20),1,10);
      if(k%2==0)emit(v(k,s*27,-23),v(k,s*30,-20),2,11);}
     if(k%2==0)emit(v(k,0,-23),v(k+1,0,-23),1,13);
    }
    if(id%4u==0){
     for(int s:{-1,1})emit(v(0,s*32,-23),v(0,s*32,12),0,13);
     emit(v(0,-32,12),v(0,32,12),1,14);
     for(int x=-24;x<=24;x+=8)emit(v(0,x,12),v(0,x,8),2,10);
    }
    if(id%2u==0){Vec c=v(2,(id&2u)?10:-10,-19);c.z+=osc(p,6*256);arcadeRacer(c,p,7);}
    break;
   }
   case 73:{ // Neon Speedway: banked road, catch fencing and grandstands.
    auto v=[&](unsigned k,int x,int y){const int bank=osc((id*4u+k)*2048u,7);
     return roadPoint(id,z,base,next,k,4,x,y+x*bank/32);};
    for(unsigned k=0;k<4;++k){
     for(int x:{-33,-16,16,33})emit(v(k,x,-23),v(k+1,x,-23),x==-33||x==33?0u:1u,13);
     if(k%2==0)emit(v(k,0,-23),v(k+1,0,-23),2,12);
    }
    for(int s:{-1,1}){
     emit(v(0,s*35,-22),v(0,s*35,5),0,13);emit(v(0,s*35,5),v(4,s*35,5),1,12);
     emit(v(0,s*35,5),v(0,s*47,15),1,11);emit(v(0,s*47,15),v(4,s*47,15),0,12);}
    if(id%2u==0){Vec c=v(1,(id&2u)?17:-17,-18);c.z+=osc(p,5*256);arcadeRacer(c,p,6);}
    break;
   }
   case 74:{ // Hover Rally: rolling altitude, low pylons and skimming craft.
    auto v=[&](unsigned k,int x,int y){return roadPoint(id,z,base,next,k,4,x,y);};
    for(unsigned k=0;k<4;++k)for(int s:{-1,1}){
     emit(v(k,s*22,-25),v(k+1,s*22,-25),1,13);
     if(k%2==0)emit(v(k,s*22,-25),v(k,s*27,-16),0,15);
    }
    for(int s:{-1,1}){
     const int h=9+int((key>>(s>0?9:0))&7u);
     emit(v(0,s*32,-25),v(0,s*32,h),0,14);emit(v(0,s*32,h),v(0,s*24,h),1,12);
    }
    if(!(id&1u)){
     Vec c=v(2,(id&2u)?12:-12,-10+osc(p,4));
     auto a=[&](int x,int y,int d){return Vec{c.x+x*256,c.y+y*256,c.z+d*256};};
     std::array<Vec,6> b={a(0,1,12),a(-12,0,-2),a(-7,-2,-9),a(0,3,-6),a(7,-2,-9),a(12,0,-2)};
     for(unsigned j=0;j<6;++j)emit(b[j],b[(j+1)%6],0,14);
     emit(b[0],b[3],2,12);emit(b[1],b[5],1,13);
     emit(a(-6,-2,-10),a(-6,-2,-17),1,11);emit(a(6,-2,-10),a(6,-2,-17),1,11);}
    break;
   }
   case 75:{ // Vector Labyrinth: angular maze alleys and offset branching passages.
    for(int s:{-1,1}){
     const int x=s*(id%4u==1u?21:29);
     const int h=10+int((key>>(s>0?8:0))&7u);
     auto v=[&](int zz,int xx,int yy){return point(z+zz*256,base,xx,yy);};
     emit(v(0,x,-24),v(32,x,-24),0,14);emit(v(0,x,h),v(32,x,h),0,13);
     for(int k:{0,16})emit(v(k,x,-24),v(k,x,h),1,11);
     if((id+unsigned(s))%3u!=0){emit(v(16,x,h),v(16,s*52,h),1,13);emit(v(16,x,-24),v(16,s*52,-24),0,11);emit(v(16,s*52,-24),v(16,s*52,h),1,11);}
    }
    emit(point(z,base,-18,-24),point(z,base,18,-24),2,10);
    for(int x:{-9,9})emit(point(z,base,x,-24),point(z+Spacing,next,x,-24),1,8);
    break;
   }
   case 76:{ // Polygon Siege: outer bastions and open vector fortress gates.
    for(int s:{-1,1}){
     const int cx=s*37,h=15+int((key>>(s>0?10:0))&7u);
     if(id%2u==0){
      std::array<Vec,6> a{},b{};
      for(unsigned j=0;j<6;++j){const uint32_t t=j*65536u/6u;
       a[j]=point(z+osc(t,13*256),base,cx+osc(t+16384u,13),-25);
       b[j]=point(z+osc(t,13*256),base,cx+osc(t+16384u,13),h);}
      for(unsigned j=0;j<6;++j){emit(a[j],a[(j+1)%6],1,12);emit(b[j],b[(j+1)%6],0,14);emit(a[j],b[j],0,12);}
      emit(point(z,base,cx,h),point(z,base,cx,h+13),2,13);
     }else{
      emit(point(z,base,s*29,-25),point(z+Spacing,next,s*29,-25),1,12);
      emit(point(z,base,s*29,h),point(z+Spacing,next,s*29,h),0,14);
      for(int k:{0,16}){emit(point(z+k*256,base,s*29,-25),point(z+k*256,base,s*29,h),0,12);
       emit(point(z+k*256,base,s*29,h),point(z+k*256,base,s*29,h+5),2,10);}
     }
    }
    if(id%4u==0){for(int s:{-1,1}){emit(point(z,base,s*24,-25),point(z,base,s*24,25),0,15);emit(point(z,base,s*24,25),point(z,base,0,36),1,14);}}
    break;
   }
   case 77:{ // Brickfield: staggered glowing brick panels around an open lane.
    for(int s:{-1,1})for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col){
     const unsigned k=mix(key^row*7919u^col*131u^uint32_t(s)*0x9e3779b9u);
     if((k&7u)==0)continue;
     const int x=s*(21+int(col)*12),y=-18+int(row)*15,zz=z+int((row&1u)*4u)*256;
     const int h=5,w=5;
     std::array<Vec,4> a={point(zz,base,x-w,y-h),point(zz,base,x+w,y-h),point(zz,base,x+w,y+h),point(zz,base,x-w,y+h)};
     for(unsigned j=0;j<4;++j)emit(a[j],a[(j+1)%4],row%2,13);
    }
    for(int s:{-1,1})emit(point(z,base,s*16,-26),point(z+Spacing,next,s*16,-26),1,11);
    if((id&1u)==0){const Vec c=point(z+12*256,base,osc(p,13),osc(p+16384u,14));
     const Vec a{c.x-3*256,c.y,c.z},b{c.x,c.y+3*256,c.z},d{c.x+3*256,c.y,c.z},e{c.x,c.y-3*256,c.z};
     emit(a,b,2,15);emit(b,d,0,15);emit(d,e,2,15);emit(e,a,1,15);}
    break;
   }
   case 78:{ // Planetfall: off-axis planetary limbs and descending approach beacons.
    arcadeStars(id,z,base,key);
    if((id&3u)==0){
     const int cx=(id&4u)?43:-43;
     auto v=[&](unsigned j,unsigned k){const uint32_t a=j*65536u/12u,b=k*32768u/6u;const int r=osc(b,37);
      Vec q=rotate(z+14*256,base,osc(a,r),osc(b+16384u,37),osc(a+16384u,r),p/3u);
      q.x+=cx*256;return q;};
     for(unsigned j=0;j<12;++j)for(unsigned k=0;k<7;++k){
      if(k>0&&k<6)emit(v(j,k),v((j+1)%12,k),0,13);
      if(k<6)emit(v(j,k),v(j,k+1),1,11);
     }
    }
    for(int s:{-1,1}){
     emit(point(z,base,s*21,-22),point(z+Spacing,next,s*21,-22),1,13);
     emit(point(z,base,s*21,-22),point(z,base,s*21,-13),2,12);
     emit(point(z,base,s*31,14),point(z+Spacing/2,base,s*31,14),0,10);
    }break;
   }
   case 79:{ // Starbase Dock: alternating docking bays, approach rails and shuttles.
    for(unsigned j=0;j<8;++j){
     const uint32_t a=j*8192u+4096u,b=a+8192u;
     emit(rp(z,base,a,38,30),rp(z,base,b,38,30),0,14);
     emit(rp(z,base,a,38,30),rp(z+Spacing,next,a,38,30),1,11);
    }
    for(int s:{-1,1}){
     emit(point(z,base,s*19,-23),point(z+Spacing,next,s*19,-23),1,14);
     emit(point(z,base,s*28,-17),point(z+Spacing/2,base,s*28,-17),0,12);
     if(id%2u==0){const int cx=s*24,cy=osc(p+uint32_t(s)*8192u,7);
      wireBox(z+8*256,base,cx,cy,6,4,12,13);
      emit(point(z+20*256,base,cx-6,cy),point(z+25*256,base,cx,cy),1,13);
      emit(point(z+20*256,base,cx+6,cy),point(z+25*256,base,cx,cy),1,13);}
    }break;
   }
   case 80:{ // Canyon Slalom: winding downhill corridor, rock ridges and gate flags.
    auto v=[&](unsigned k,int x,int y){return roadPoint(id,z,base,next,k,4,x,y);};
    for(int s:{-1,1}){
     const int h=14+int((key>>(s>0?8:0))&15u);
     for(unsigned k=0;k<4;++k){
      emit(v(k,s*19,-24),v(k+1,s*19,-24),1,14);
      emit(v(k,s*38,h),v(k+1,s*38,h),0,12);
      if(k%2==0){emit(v(k,s*19,-24),v(k,s*31,-4),0,12);emit(v(k,s*31,-4),v(k,s*38,h),0,14);}
     }
     if((id&1u)==0){
      const int x=s*18;emit(v(0,x,-24),v(0,x,3),1,15);
      emit(v(0,x,3),v(1,x,3),2,13);emit(v(1,x,3),v(0,x,-5),2,11);}
    }
    emit(v(0,-5,-24),v(1,-5,-24),1,11);emit(v(2,5,-24),v(3,5,-24),1,11);
    break;
   }
  }
 }
