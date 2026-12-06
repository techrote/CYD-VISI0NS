// Additional Prism sculptures. Included privately inside Prism; no new state.
// A group emits at most 80 segments, or a sparse 144-segment mesh every fourth
// group. Both limits are below the existing 1200-segment candidate capacity.
 void more(unsigned id,int z,int base,int next,uint32_t p){
  switch(world_){
   case 21:{ // Knotted Infinity: two closed trefoil-like space curves.
    if(id&1u)break;
    for(unsigned strand=0;strand<2;++strand){auto v=[&](unsigned j){const uint32_t t=j*65536u/36u;const int r=21+int(strand)*7+osc(t*3u+strand*16384u,7);return rotate(z,base,osc(t*2u,r),osc(t*2u+16384u,r),osc(t*3u+strand*16384u+16384u,11),p/2u);};
     Vec prev=v(0);for(unsigned j=1;j<=36;++j){Vec q=v(j);emit(prev,q,strand,14);prev=q;}emit(v(0),v(18),strand,5);}
    break;
   }
   case 22:{ // Klein Passage: figure-eight immersed bottle mesh.
    if(id&3u)break;
    auto v=[&](unsigned i,unsigned j){const uint32_t u=i*65536u/12u,t=j*65536u/6u;const int a=osc(t,11),b=osc(t*2u,7),r=23+osc(u/2u+16384u,a)-osc(u/2u,b);return rotate(z,base,osc(u,r),osc(u+16384u,r),osc(u/2u,a)+osc(u/2u+16384u,b),p/2u);};
    std::array<Vec,72> verts{};for(unsigned i=0;i<12;++i)for(unsigned j=0;j<6;++j)verts[i*6+j]=v(i,j);
    for(unsigned i=0;i<12;++i)for(unsigned j=0;j<6;++j){const unsigned nj=i==11?(6-j)%6:j;emit(verts[i*6+j],verts[((i+1)%12)*6+nj],0,12);emit(verts[i*6+j],verts[i*6+(j+1)%6],j==0?2u:1u,10);}break;
   }
   case 23:{ // Geodesic Star: rotating triangulated octahedra, extended vertex rays.
    if(id&1u)break;
    for(int sign:{-1,1}){const int cx=sign*23;std::array<Vec,6> v{};
     for(unsigned i=0;i<6;++i){const int s=i&1u?15:-15;v[i]=rotate(z,base,i/2==0?s:0,i/2==1?s:0,i/2==2?s:0,p);v[i].x+=cx*256;}
     for(unsigned a=0;a<6;++a)for(unsigned b=a+1;b<6;++b)if(a/2!=b/2){emit(v[a],v[b],(a+b)&1u,14);const Vec mid{(v[a].x+v[b].x)/2,(v[a].y+v[b].y)/2,(v[a].z+v[b].z)/2};emit(mid,{mid.x+(mid.x-cx*256)/2,mid.y+(mid.y-base*256)/2,mid.z+(mid.z-z)/2},2,10);}}
    break;
   }
   case 24:{ // Neon Aqueduct: paired archways with continuous deck and truss rails.
    for(int s:{-1,1}){auto v=[&](unsigned j){const uint32_t a=j*32768u/8u;return point(z+int(j)*Spacing/8,lerp(base,next,int(j),8),s*29,-20+osc(a,26));};
     for(unsigned j=0;j<8;++j){emit(v(j),v(j+1),0,15);if(j%2==0)emit(v(j),point(v(j).z,lerp(base,next,int(j),8),s*29,13),1,10);}
     emit(point(z,base,s*29,13),point(z+Spacing,next,s*29,13),2,13);emit(point(z,base,s*17,-21),point(z+Spacing,next,s*17,-21),1,12);}
    for(int h:{13,-21})emit(point(z,base,-29,h),point(z,base,29,h),0,9);break;
   }
   case 25:{ // Cathedral of Glass: pointed Gothic ribs and radial tracery.
    for(int s:{-1,1}){Vec prev=point(z,base,s*32,-28);
     for(unsigned j=1;j<=8;++j){const int x=s*(32-int(j*j)/2),y=-28+int(j)*8;Vec v=point(z,base,x,y);emit(prev,v,j&1u,15);prev=v;}
     emit(point(z,base,s*32,-28),point(z+Spacing,next,s*32,-28),1,11);emit(point(z,base,s*24,8),point(z+Spacing,next,s*24,8),0,9);}
    ring(z,base+16,p/2u,13,13,12,1,11,0,true);ring(z,base+16,0,7,7,6,2,12);break;
   }
   case 26:{ // Orbital Foundry: alternating toothed rotors and moving spokes.
    for(int s:{-1,1}){const uint32_t q=s>0?p:0u-p;const int cx=s*26,cy=osc(p/2u,5);
     auto v=[&](unsigned j){const uint32_t a=q+j*65536u/24u;const int r=j%4<2?14:18;return point(z+osc(a,7*256),base,cx+osc(a,r),cy+osc(a+16384u,r));};
     for(unsigned j=0;j<24;++j){emit(v(j),v(j+1),0,14);if(j%4==0)emit(v(j),point(z,base,cx,cy),2,12);}
     emit(point(z,base,cx,-27),point(z+Spacing,next,cx,-27),1,10);}
    break;
   }
   case 27:{ // Chladni Garden: connected standing-wave lattice, not particles.
    auto v=[&](int x,unsigned j){const unsigned t=id*32u+j*8u;const int h=-20+osc(unsigned(x)*1792u+phase_,7)*osc(t*1024u-phase_,7)/5+osc(unsigned(x)*512u+t*1024u,3);return point(z+int(j)*Spacing/4,lerp(base,next,int(j),4),x,h);};
    for(unsigned j=0;j<4;++j)for(int x=-32;x<=32;x+=8){emit(v(x,j),v(x,j+1),1,11);if(x<32)emit(v(x,j),v(x+8,j),0,13);}break;
   }
   case 28:{ // Resonant Harp: rippling, bowed strings held in side frames.
    for(int s:{-1,1}){auto v=[&](unsigned k,unsigned j){const int a=int(j)*7-21,h=5+osc(k*8192u+p,6);return point(z+a*256+int(k)*Spacing/8,base,s*(19+int(k)*2)+osc(p+j*4700u+k*8192u,4),h+int(k)*5-22);};
     for(unsigned j=0;j<6;++j)for(unsigned k=0;k<5;++k)emit(v(k,j),v(k+1,j),j&1u,14);
     for(unsigned j=0;j<5;++j){emit(v(0,j),v(0,j+1),2,10);emit(v(5,j),v(5,j+1),0,12);}}
    break;
   }
   case 29:{ // Phyllotaxis Crown: golden-angle spiral branches and petals.
    if(id&1u)break;
    auto v=[&](unsigned j){const uint32_t a=p/2u+j*25033u;const int r=9+int(j)*27/23;return rp(z+osc(j*3072u+p,12*256),base,a,r,r);};
    for(unsigned j=0;j<24;++j){const uint32_t a=p/2u+j*25033u;const int r=9+int(j)*27/23;const Vec tip=v(j);
     if(j>=5)emit(tip,v(j-5),0,13);if(j>=8)emit(tip,v(j-8),1,11);
     const Vec petal=rp(tip.z+5*256,base,a+1800u,r+5,r+3);emit(tip,petal,j%3==0?2u:1u,12);if(j>=5)emit(petal,v(j-5),1,8);}
    break;
   }
   case 30:{ // Gravity Well: continuous radius-modulated funnel and curved rails.
    auto v=[&](unsigned k,unsigned j){const unsigned t=(id*32u+k*8u)&511u;const uint32_t a=phase_/2u+t*256u+j*8192u;const int r=28+osc(t*256u+phase_,10),cx=osc(t*128u,6);return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),cx+osc(a,r),osc(a+16384u,r*4/5));};
    for(unsigned j=0;j<8;++j){emit(v(0,j),v(0,(j+1)%8),0,14);for(unsigned k=0;k<4;++k)emit(v(k,j),v(k+1,j),1,12);if(j%2==0)emit(v(0,j),v(2,(j+1)%8),2,8);}break;
   }
   case 31:{ // Serpentine Causeway: connected meandering road and vaulted ribs.
    auto v=[&](unsigned k,int x,int y){const unsigned t=(id*32u+k*8u)&511u;return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),x+osc(t*128u,12),y+osc(t*256u,5));};
    for(int s:{-1,1}){for(unsigned k=0;k<4;++k){emit(v(k,s*19,-22),v(k+1,s*19,-22),0,15);emit(v(k,s*33,4),v(k+1,s*33,4),1,12);emit(v(k,s*21,23),v(k+1,s*21,23),0,10);}
     emit(v(0,s*19,-22),v(0,s*33,4),1,12);emit(v(0,s*33,4),v(0,s*21,23),2,13);emit(v(0,s*21,23),v(0,0,33),0,14);}
    for(int x=-12;x<=12;x+=12)for(unsigned k=0;k<4;++k)emit(v(k,x,-24),v(k+1,x,-24),1,8);emit(v(0,-19,-22),v(0,19,-22),2,10);break;
   }
   case 32:{ // Event Horizon Descent: paired warped rings, continuous falling ribs.
    auto v=[&](unsigned k,unsigned j,int offset){const unsigned t=(id*32u+k*8u)&511u;const uint32_t a=phase_/3u+t*256u+j*65536u/12u;const int r=32+offset+osc(t*384u+phase_,6);return rp(z+int(k)*Spacing/4,lerp(base,next,int(k),4),a,r,r*4/5,5);};
    for(unsigned j=0;j<12;++j){emit(v(0,j,0),v(0,(j+1)%12,0),0,15);emit(v(0,j,-8),v(0,(j+1)%12,-8),1,12);if(j%2==0){for(unsigned k=0;k<4;++k)emit(v(k,j,0),v(k+1,j,0),2,10);emit(v(0,j,-8),v(0,j,0),1,9);}}
    break;
   }
  }
 }
