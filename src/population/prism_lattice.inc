// Wireframe-only expansion. Geometry is streamed into the existing bounded
// projected-segment arena. No persistent per-preset allocations.
 void lattice(unsigned id,int z,int base,int next,uint32_t p,uint32_t key){
  switch(world_){
   case 33:{ // Dodecahedral Choir: paired regular-polyhedron approximations.
    if(id&1u)break;
    std::array<std::array<int,3>,20> xyz{};unsigned n=0;
    for(int a:{-1,1})for(int b:{-1,1})for(int c:{-1,1})xyz[n++]={a*9,b*9,c*9};
    for(int a:{-1,1})for(int b:{-1,1}){xyz[n++]={0,a*6,b*15};xyz[n++]={a*6,b*15,0};xyz[n++]={a*15,0,b*6};}
    for(int sign:{-1,1}){std::array<Vec,20> v{};for(unsigned i=0;i<20;++i){const auto& a=xyz[i];const int y=osc(p,a[1])+osc(p+16384u,a[2]),h=osc(p+16384u,a[1])-osc(p,a[2]);v[i]=rotate(z,base,a[0],h,y,p*2u);v[i].x+=sign*26*256;}
     for(unsigned a=0;a<20;++a)for(unsigned b=a+1;b<20;++b){const int x=xyz[a][0]-xyz[b][0],y=xyz[a][1]-xyz[b][1],d=xyz[a][2]-xyz[b][2],q=x*x+y*y+d*d;if(q>=120&&q<=150)emit(v[a],v[b],(a+b)&1u,14);}}
    break;
   }
   case 34:{ // Hopf Cascade: interlocking ring sculptures in three planes.
    if(id&1u)break;
    for(unsigned ringId=0;ringId<3;++ringId){auto v=[&](unsigned k){const uint32_t a=k*65536u/24u;const int u=osc(a,21),v=osc(a+16384u,21),shift=int(ringId)*17-17;
      if(ringId==0)return rotate(z,base,u+shift,v,0,p);if(ringId==1)return rotate(z,base,u+shift,v/2,v,p);return rotate(z,base,shift,u,v,p);};
     for(unsigned k=0;k<24;++k)emit(v(k),v(k+1),ringId%2,14);}
    break;
   }
   case 35:{ // Enneper Bloom: sampled polynomial minimal-surface-inspired mesh.
    if(id&3u)break;
    auto v=[&](int u,int v){const int x=(48*u-u*u*u+3*u*v*v)/12,y=(48*v-v*v*v+3*v*u*u)/12,d=(u*u-v*v)*2;return rotate(z,base,x,y,d,p);};
    std::array<Vec,81> verts{};for(int u=-4;u<=4;++u)for(int v0=-4;v0<=4;++v0)verts[(u+4)*9+v0+4]=v(u,v0);
    for(unsigned u=0;u<9;++u)for(unsigned v0=0;v0<9;++v0){if(u<8)emit(verts[u*9+v0],verts[(u+1)*9+v0],0,13);if(v0<8)emit(verts[u*9+v0],verts[u*9+v0+1],1,12);}break;
   }
   case 36:{ // Neon Ziggurat: stepped towers with crown lanterns and grid streets.
    for(int s:{-1,1}){const int cx=s*31,h=6+int(key&7u);for(int k=0;k<3;++k)wireBox(z,base,cx,-18+h+k*12,12-k*3,6,12-k*3,13-k);
     emit(point(z,base,cx,18+h),point(z,base,cx,29+h),2,12);emit(point(z,base,s*18,-24),point(z+Spacing,next,s*18,-24),1,15);}
    for(int x=-12;x<=12;x+=12)emit(point(z,base,x,-24),point(z+Spacing,next,x,-24),0,8);emit(point(z,base,-18,-24),point(z,base,18,-24),1,10);break;
   }
   case 37:{ // Suspension Crossing: paired catenary-like cables and deck hangers.
    auto cable=[&](int s,unsigned k){const unsigned t=(id*32u+k*8u)&63u;const int d=int(t)-32;return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),s*27,7+d*d/40);};
    for(int s:{-1,1}){for(unsigned k=0;k<4;++k){const int zz=z+int(k)*Spacing/4,h=lerp(base,next,int(k),4);emit(cable(s,k),cable(s,k+1),0,14);emit(cable(s,k),point(zz,h,s*27,-20),1,10);emit(point(zz,h,s*27,-20),point(zz+Spacing/4,lerp(base,next,int(k+1),4),s*27,-20),2,12);}
     if(!(id&1u)){emit(point(z,base,s*27,-28),point(z,base,s*27,36),0,15);emit(point(z,base,s*33,-28),point(z,base,s*27,36),1,10);}}
    emit(point(z,base,-27,-20),point(z,base,27,-20),1,12);if(!(id&1u))emit(point(z,base,-27,36),point(z,base,27,36),2,11);break;
   }
   case 38:{ // Astral Articulator: moving arms with nested gimbal cages.
    if(id&1u)break;
    for(int s:{-1,1}){const int cx=s*28;const Vec a=point(z,base,cx,-25),b=point(z+osc(p,10*256),base,cx+osc(p,7),-2),c=point(z+osc(p*2u,13*256),base,cx+osc(p*2u,10),14+osc(p,7));emit(a,b,2,13);emit(b,c,1,15);
     for(unsigned g=0;g<2;++g){auto v=[&](unsigned k){const uint32_t t=k*65536u/16u;const int r=osc(t,11),h=osc(t+16384u,12);const uint32_t q=p+g*16384u;return Vec{c.x+osc(q,r*256),c.y+h*256,c.z+osc(q+16384u,r*256)};};for(unsigned k=0;k<16;++k)emit(v(k),v(k+1),g,14);}}
    break;
   }
   case 39:{ // Interference Lattice: two travelling wave sources in a wire surface.
    auto v=[&](int x,unsigned k){const unsigned t=(id*32u+k*8u)&511u;const int d=int(t&63u)-32,a=(x-18)*(x-18)+d*d,b=(x+18)*(x+18)+d*d;const int h=-22+osc(unsigned(a)*32u+phase_,7)+osc(unsigned(b)*39u-phase_,7);return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),x,h);};
    for(unsigned k=0;k<4;++k)for(int x=-36;x<=36;x+=9){emit(v(x,k),v(x,k+1),1,12);if(x<36)emit(v(x,k),v(x+9,k),0,14);}break;
   }
   case 40:{ // Braided Flux: three intertwined continuous helical strands.
    auto v=[&](unsigned k,unsigned j,int offset){const unsigned t=(id*32u+k*4u)&511u;const uint32_t a=phase_+t*256u+j*65536u/3u;return rp(z+int(k)*Spacing/8,lerp(base,next,int(k),8),a,26+offset,22+offset);};
    for(unsigned j=0;j<3;++j)for(unsigned k=0;k<8;++k){emit(v(k,j,-3),v(k+1,j,-3),j&1u,14);emit(v(k,j,4),v(k+1,j,4),1u-(j&1u),11);if(k%2==0)emit(v(k,j,-3),v(k,j,4),2,9);}break;
   }
   case 41:{ // Harmonic Sphere: lobed spherical latitude and longitude lattice.
    if(id&3u)break;
    auto v=[&](unsigned i,unsigned j){const uint32_t a=i*65536u/12u,b=j*32768u/6u;const int r=23+osc(a*3u+p,9)*osc(b,5)/5;return rotate(z,base,osc(a,osc(b,r)),osc(b+16384u,r),osc(a+16384u,osc(b,r)),p);};
    std::array<Vec,84> verts{};for(unsigned i=0;i<12;++i)for(unsigned j=0;j<7;++j)verts[i*7+j]=v(i,j);
    for(unsigned i=0;i<12;++i)for(unsigned j=0;j<7;++j){if(j>0&&j<6)emit(verts[i*7+j],verts[((i+1)%12)*7+j],0,13);if(j<6)emit(verts[i*7+j],verts[i*7+j+1],1,12);}break;
   }
   case 42:{ // Tessellated Passage: staggered triangular tunnel ribs.
    auto v=[&](unsigned k,unsigned j){const unsigned t=(id*32u+k*16u)&511u;const uint32_t a=phase_+j*65536u/12u+(k%2u)*2731u;const int r=32+osc(t*256u,4);return rp(z+int(k)*Spacing/2,lerp(base,next,int(k),2),a,r,r*4/5);};
    for(unsigned k=0;k<2;++k)for(unsigned j=0;j<12;++j){emit(v(k,j),v(k,(j+1)%12),0,13);emit(v(k,j),v(k+1,j),1,10);emit(v(k,j),v(k+1,(j+(k?1:11))%12),2,8);}break;
   }
   case 43:{ // Chronospiral: twisting square ribs and continuous corkscrew rails.
    auto v=[&](unsigned k,unsigned j){const unsigned t=(id*32u+k*4u)&511u;const uint32_t a=phase_+t*256u+j*16384u;const int r=33+osc(t*512u+phase_,6);return rp(z+int(k)*Spacing/8,lerp(base,next,int(k),8),a,r,r*4/5);};
    for(unsigned j=0;j<4;++j){for(unsigned k=0;k<8;++k)emit(v(k,j),v(k+1,j),j&1u,15);for(unsigned k:{0u,4u})emit(v(k,j),v(k,(j+1)%4),2,11);}break;
   }
   case 44:{ // Zenith Fall: warped nested gateways on a long falling route.
    auto v=[&](unsigned k,unsigned j,int inner){const unsigned t=(id*32u+k*8u)&511u;const uint32_t a=phase_/2u+t*128u+j*8192u;const int r=37-inner*9+osc(t*256u+phase_,5);return rp(z+int(k)*Spacing/4,lerp(base,next,int(k),4),a,r,r*4/5,6);};
    for(unsigned j=0;j<8;++j){emit(v(0,j,0),v(0,(j+1)%8,0),0,15);emit(v(0,j,1),v(0,(j+1)%8,1),1,13);for(unsigned k=0;k<4;++k)emit(v(k,j,0),v(k+1,j,0),j&1u,11);emit(v(0,j,1),v(2,j,0),2,9);}break;
   }
  }
 }
