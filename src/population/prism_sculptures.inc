// Fourth wireframe-only expansion: connected sculptures, architectural
// ribbons and long voyages. Every group has a bounded candidate count.
// Sparse meshes are emitted only every second group; no persistent state.
 void sculptures(unsigned id,int z,int base,int next,uint32_t p,uint32_t key){
  switch(world_){
   case 45:{ // Catenoid Chamber: a finite waist-shaped cylindrical lattice.
    if(id&1u)break;
    auto v=[&](unsigned k,unsigned j){const int t=int(k)-2,r=17+t*t*5;
      return rp(z+t*13*256,base,p/2u+j*65536u/12u+uint32_t(t*1200),r,r*4/5);};
    for(unsigned k=0;k<5;++k)for(unsigned j=0;j<12;++j){
     emit(v(k,j),v(k,(j+1)%12),k%2,13);
     if(k<4)emit(v(k,j),v(k+1,j),1u-(j&1u),11);
    }break;
   }
   case 46:{ // Helicoid Sail: continuously twisted transverse wire ribbons.
    auto v=[&](unsigned k,unsigned j){const unsigned t=(id*6u+k)%96u;
     const uint32_t a=phase_/2u+t*65536u/24u;
     const int r=int(j)*12-30,xx=osc(a,r),yy=osc(a+16384u,r);
     return point(z+int(k)*Spacing/6,lerp(base,next,int(k),6),xx,yy);
    };
    for(unsigned k=0;k<6;++k)for(unsigned j=0;j<6;++j){
     emit(v(k,j),v(k+1,j),j&1u,14);
     if(j<5)emit(v(k,j),v(k,j+1),1,11);
    }break;
   }
   case 47:{ // Triadic Orbit: tilted interwoven orbital cages.
    if(id&1u)break;
    for(unsigned r=0;r<3;++r){
     auto orbit=[&](uint32_t t){
      const uint32_t a=p/2u+r*21845u;const int u=osc(t,23),h=osc(t+16384u,18);
      return rotate(z,base,osc(a+16384u,u)+osc(a,9),h,osc(a,u)+osc(a+16384u,9),p);
     };
     for(unsigned k=0;k<28;++k)emit(orbit(k*65536u/28u),orbit((k+1)*65536u/28u),r&1u,14);
     // Continuous orbital phase, including the inherited phase wrap.
     const Vec c=orbit(phase_+r*21845u);
     for(unsigned j=0;j<6;++j){const uint32_t a=j*65536u/6u,b=(j+1)*65536u/6u;
      emit({c.x+osc(a,4*256),c.y+osc(a+16384u,4*256),c.z},
           {c.x+osc(b,4*256),c.y+osc(b+16384u,4*256),c.z},2,9);}
    }break;
   }
   case 48:{ // Truss Cathedral: connected side trusses and pointed roof vaults.
    auto v=[&](unsigned k,int x,int y){return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),x,y);};
    for(int s:{-1,1}){
     for(unsigned k=0;k<4;++k){
      emit(v(k,s*33,-25),v(k+1,s*33,-25),0,13);
      emit(v(k,s*33,9),v(k+1,s*33,9),1,13);
      emit(v(k,s*33,-25),v(k,s*33,9),0,10);
      emit(v(k,s*33,k&1u?9:-25),v(k+1,s*33,k&1u?-25:9),1,10);
      emit(v(k,s*16,29),v(k+1,s*16,29),0,12);
     }
     emit(v(0,s*33,9),v(0,s*16,29),1,14);
     emit(v(0,s*16,29),v(0,0,39),0,14);
     emit(v(0,s*33,-25),v(0,s*16,-22),2,9);
    }
    emit(v(0,-16,-22),v(0,16,-22),1,9);
    emit(v(0,0,39),v(4,0,39),1,12);
    break;
   }
   case 49:{ // Crystal Spires: irregular faceted obelisks with spinning crowns.
    for(int s:{-1,1}){
     const unsigned shift=s>0?12u:0u;
     const int cx=s*(29+int((key>>shift)&3u)),h=29+int((key>>(shift+2))&15u);
     auto v=[&](unsigned k,unsigned j){const uint32_t a=j*65536u/5u+((key>>5)&8191u);
      const int r=k==0?13:k==1?9:5;
      return point(z+osc(a,r*256),base,cx+osc(a+16384u,r),-24+int(k)*h/2);
     };
     for(unsigned k=0;k<3;++k)for(unsigned j=0;j<5;++j){
      emit(v(k,j),v(k,(j+1)%5),k&1u,13);
      if(k<2)emit(v(k,j),v(k+1,j),1,11);
      else emit(v(k,j),point(z,base,cx,h-8),0,14);
     }
     const int zz=z+osc(p,5*256);
     for(unsigned j=0;j<8;++j){const uint32_t a=p+j*8192u,b=a+8192u;
      emit(point(zz+osc(a,9*256),base,cx+osc(a+16384u,9),h+2),
           point(zz+osc(b,9*256),base,cx+osc(b+16384u,9),h+2),2,10);}
    }break;
   }
   case 50:{ // Dynamo Arcade: independently rotating axial turbine blades.
    for(int s:{-1,1}){
     const int cx=s*29;const uint32_t q=s>0?p:0u-p;
     auto v=[&](int dz,unsigned k,int r,uint32_t tilt){const uint32_t a=q+k*8192u+tilt;
      return point(z+dz*256,base,cx+osc(a,r),5+osc(a+16384u,r));};
     for(unsigned k=0;k<8;++k){
      emit(v(-9,k,15,0),v(-9,k+1,15,0),0,14);
      emit(v(9,k,15,8192u),v(9,k+1,15,8192u),1,13);
      emit(v(-9,k,15,0),v(9,k,15,8192u),1,10);
      emit(v(-9,k,4,0),v(9,k,15,8192u),2,12);
     }
     emit(point(z-12*256,base,cx,5),point(z+12*256,base,cx,5),2,13);
     emit(point(z,base,cx,-23),point(z,base,cx,-9),1,12);
     emit(point(z,base,cx,-23),point(z+Spacing,next,cx,-23),0,11);
    }break;
   }
   case 51:{ // Fourier Loom: connected, crossed side ribbons with harmonic motion.
    auto v=[&](int s,unsigned k,unsigned j){const unsigned t=(id*8u+k)&127u;
     const uint32_t a=phase_+t*2048u+j*21845u;
     return point(z+int(k)*Spacing/8,lerp(base,next,int(k),8),
      s*(24+osc(a*2u,7)),osc(a,19)+osc(a*3u,5));};
    for(int s:{-1,1})for(unsigned j=0;j<3;++j)for(unsigned k=0;k<8;++k){
     emit(v(s,k,j),v(s,k+1,j),j&1u,14);
     if(k%4==0)emit(v(s,k,j),v(s,k,(j+1)%3),2,8);
    }break;
   }
   case 52:{ // Spherical Rosette: four rotating closed rose-like meridians.
    if(id&1u)break;
    for(unsigned j=0;j<4;++j){
     auto v=[&](unsigned k){const uint32_t t=k*65536u/28u;
      const int r=19+osc(t*5u+p,9),u=osc(t,r),h=osc(t+16384u,r);
      return rotate(z,base,u,h,0,p/2u+j*8192u);};
     for(unsigned k=0;k<28;++k)emit(v(k),v(k+1),k%7u==0?2u:j&1u,12);
    }break;
   }
   case 53:{ // Phase Garden: upper and lower connected interference sheets.
    auto v=[&](unsigned k,unsigned j,unsigned layer){const unsigned t=(id*4u+k)&63u;
     const int x=int(j)*16-32;const uint32_t a=t*3072u+uint32_t(x*1536)+phase_;
     const int h=(layer?22:-22)+osc(a+layer*16384u,7)+osc(t*2048u-uint32_t(x*1024)-phase_,4);
     return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),x,h);};
    for(unsigned layer=0;layer<2;++layer)for(unsigned k=0;k<4;++k)for(unsigned j=0;j<5;++j){
     emit(v(k,j,layer),v(k+1,j,layer),layer,12);
     if(j<4)emit(v(k,j,layer),v(k,j+1,layer),1u-layer,11);
    }
    for(unsigned j:{0u,4u})emit(v(0,j,0),v(0,j,1),2,9);
    break;
   }
   case 54:{ // Quasicrystal Corridor: decagonal alternating rhombus-like panels.
    auto v=[&](unsigned k,unsigned j){const unsigned t=(id*2u+k)&31u;
     const uint32_t a=phase_/2u+j*65536u/10u+t*2048u;
     const int r=31+osc(t*8192u+j*13107u,4)+((t+j)%2?3:-3);
     return rp(z+int(k)*Spacing/2,lerp(base,next,int(k),2),a,r,r*4/5,3);};
    for(unsigned k=0;k<2;++k)for(unsigned j=0;j<10;++j){
     emit(v(k,j),v(k,(j+1)%10),0,14);
     emit(v(k,j),v(k+1,j),1,12);
     emit(v(k,j),v(k+1,(j+((k+j)%2?1:9))%10),2,8);
    }break;
   }
   case 55:{ // Hyperbolic Vault: periodic saddle roof and two side guide rails.
    auto v=[&](unsigned k,unsigned j){const unsigned t=(id*4u+k)&63u;
     const int x=int(j)*9-36,curve=x*x/66;
     const int h=22+curve+osc(t*4096u+phase_/2u,9)-osc(t*2048u,4);
     return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),x+osc(t*1024u,4),h);};
    for(unsigned k=0;k<4;++k)for(unsigned j=0;j<9;++j){
     emit(v(k,j),v(k+1,j),j&1u,13);
     if(j<8)emit(v(k,j),v(k,j+1),0,12);
    }
    for(int s:{-1,1}){
     emit(v(0,s>0?8u:0u),point(z,base,s*34,-23),1,11);
     emit(point(z,base,s*34,-23),point(z+Spacing,next,s*34,-23),2,14);
    }break;
   }
   case 56:{ // Horizon Cascade: falling paired portals and connected cascades.
    auto v=[&](unsigned k,unsigned j,int inner){const unsigned t=(id*4u+k)&63u;
     const uint32_t a=phase_/2u+j*65536u/12u+t*2048u;
     const int r=35-inner*10+osc(t*4096u+phase_,5);
     return point(z+int(k)*Spacing/4+osc(a,5*256),lerp(base,next,int(k),4),
      osc(a,r)+osc(t*1024u,7),osc(a+16384u,r*4/5));
    };
    for(unsigned j=0;j<12;++j){
     emit(v(0,j,0),v(0,(j+1)%12,0),0,15);
     emit(v(0,j,1),v(0,(j+1)%12,1),1,13);
     if(j%2==0){
      for(unsigned k=0;k<4;++k)emit(v(k,j,0),v(k+1,j,0),j&2u?1u:0u,12);
      emit(v(0,j,1),v(2,j,0),2,10);
     }
    }break;
   }
  }
 }
