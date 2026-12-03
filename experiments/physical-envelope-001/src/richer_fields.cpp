// Original procedural optical fields for the classic ESP32, December 2026.
// Coordinates and colour quantization remain native 320x240 throughout.
#include "richer_fields.h"
#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;
const char* const kNames[18] = {
    "silk-lagoon", "iridescent-chevron", "velvet-caustics", "woven-titanium",
    "prism-macrocells", "lenticular-folds", "contour-aurora", "diamond-veins",
    "liquid-tartan", "aperture-spiral", "concentric-membrane", "phase-crystals",
    "ribbon-garden", "magnetic-weave", "relief-chrome", "opal-dunes",
    "ember-brocade", "chromatic-petals"
};
constexpr PaletteId kColors[18] = {
    kOcean,kPrism,kOpal,kSteel,kPrism,kSunset,kAurora,kUltraviolet,kCandy,
    kSynthwave,kIce,kNeon,kSherbet,kMint,kSteel,kOpal,kFire,kPrism
};
inline int absolute(int v) { return v < 0 ? -v : v; }
inline int wave(int p) { return sinQ12(static_cast<uint32_t>(p)) >> 5; }
inline int triangle(int p) { return absolute((p & 255) - 128); }

// 4,480 B of shared scratch. No scene/framebuffer reservation or heap.
// Key includes every field. A renderer task owns this cache; it is not reentrant.
struct Axis { int16_t u, a, b, q; };
Axis g_x[320], g_y[240];
RicherParams g_key{};
uint32_t g_tick = 0;
bool g_ready = false;
bool same(const RicherParams& a, const RicherParams& b) {
    return a.phase == b.phase && a.scale_q8 == b.scale_q8 && a.speed == b.speed &&
           a.hue == b.hue && a.amount == b.amount && a.quality == b.quality;
}
void prepare(uint32_t tick, const RicherParams& p) {
    if (g_ready && g_tick == tick && same(g_key,p)) return;
    const int scale = clampInt(p.scale_q8,64,1024);
    // Keep two turns: the aperture's half-rate wave needs all eleven bits.
    // Individual full-rate sine lookups still wrap internally at 1024.
    const int t = static_cast<int>((static_cast<uint32_t>(p.phase >> 6) + tick * p.speed) & 2047U);
    for (int x=0;x<320;++x) {
        const int u=((x-160)*scale)>>7;
        g_x[x]={static_cast<int16_t>(u),static_cast<int16_t>(wave(u+t)),
                static_cast<int16_t>(wave(u*3-t)),static_cast<int16_t>((u*u)>>7)};
    }
    for (int y=0;y<240;++y) {
        const int v=((y-120)*scale)>>7;
        g_y[y]={static_cast<int16_t>(v),static_cast<int16_t>(wave(v-t)),
                static_cast<int16_t>(wave(v*3+t)),static_cast<int16_t>((v*v)>>7)};
    }
    g_tick=tick;g_key=p;g_ready=true;
}

template<unsigned Scene>
void draw(uint16_t* dst,int x0,int y0,int w,int h,uint32_t tick,const RicherParams& p) {
    const int t=static_cast<int>((static_cast<uint32_t>(p.phase >> 6)+tick*p.speed)&2047U);
    const int amount=8+(p.amount>>3);
    const int spatial=clampInt(p.scale_q8,64,1024);
    const uint32_t* palette=kPalette[kColors[Scene]];
    for(int row=0;row<h;++row) {
        const int y=y0+row;
        const Axis yy=g_y[y];
        const int v=yy.u,c=yy.a,d=yy.b;
        const uint32_t* dither=kDither[y&3];
        for(int col=0;col<w;++col) {
            const int x=x0+col;
            const Axis xx=g_x[x];
            const int u=xx.u,a=xx.a,b=xx.b;
            int z=0;
            if constexpr(Scene==0) { // Separable low-frequency advection of a specular carrier.
                z=128+((a+c)>>2)+(wave(u+v+((b-d)*amount>>6))>>1);
            } else if constexpr(Scene==1) { // Nested chevrons, mirrored around moving folds.
                z=triangle(u*2+v+((c*amount)>>5))+triangle(u-v*2+t)-64;
            } else if constexpr(Scene==2) { // Smooth caustic cusps from crossed wave-product ridges.
                const int ridge=absolute((a*c)>>6);
                z=224-ridge+(wave(u+v+t)>>2);
            } else if constexpr(Scene==3) { // Interleaved metal warp/weft with local interference.
                const int warp=wave(u*8+(c>>1));
                const int weft=wave(v*7+(a>>1));
                z=128+((((u>>5)^(v>>5))&1)?warp:weft)+((b+d)>>3);
            } else if constexpr(Scene==4) { // Large continuous envelopes created by close carriers.
                z=128+((wave(u*5+v*2+t)*wave(u*5+v*2+((a+c)>>2)-t))>>7);
            } else if constexpr(Scene==5) { // Smooth lenticular creases with an independent moving underlayer.
                const int fold=triangle(u+(c*amount>>5));
                z=(fold<<1)+(wave(v*3+(b>>1)-t)>>1);
            } else if constexpr(Scene==6) { // Broad curtains bend a much finer luminous contour field.
                z=128+((a+c)>>1)+(wave(u*3+((c*amount)>>4))>>2);
            } else if constexpr(Scene==7) { // Diamond distance field, bent by a travelling wave.
                const int diamond=absolute(u+(c>>2))+absolute(v+(a>>2));
                z=128+wave(diamond*3-t)+(wave(diamond*3+amount+(b>>2))>>2);
            } else if constexpr(Scene==8) { // Independent flowing ribbon families blend through a soft product.
                const int warp=wave(u*3+(c*amount>>6));
                const int weft=wave(v*4+(a*amount>>6));
                z=128+((warp+weft)>>2)+((warp*weft)>>8);
            } else if constexpr(Scene==9) { // Polar spiral aperture with softened interference edges.
                const PolarSample polar=polarAt(x,y);
                const int radius=(polar.r_q4*spatial)>>10;
                z=128+(wave(polar.angle*3+radius-t)>>1)+
                  (wave(polar.angle*3-(radius>>1)+(t>>1))>>1);
            } else if constexpr(Scene==10) { // Breathing radial membrane with asymmetric diagonal ripples.
                const int radius=xx.q+yy.q;
                z=128+wave(radius-t)+(wave(u-v+(c*amount>>6))>>2);
            } else if constexpr(Scene==11) { // Faceted interference cells, three phase planes.
                const int f=triangle(u*3+t),g=triangle(v*3-t),h0=triangle((u+v)*3+(t>>1));
                z=(f<g?f:g)+(h0<<1)-64;
            } else if constexpr(Scene==12) { // Curled luminous ribbons with dark negative space.
                const int bands=absolute(wave(u*2+(c*amount>>5)));
                const int crossed=wave(v*2+(b>>1));
                z=32+(bands>>1)+((bands*crossed)>>7);
            } else if constexpr(Scene==13) { // Two binary modifier fields modulate a continuous underlayer.
                const int base=128+((a+c)>>1);
                const int mask0=(u+v+(b>>2)+t)>>5;
                const int mask1=(u-v+(d>>2)-t)>>5;
                z=(mask0&1)?base:255-base;
                if(mask1&1)z=(z+128+(wave(u*2-v)>>1))>>1;
            } else if constexpr(Scene==14) { // Analytic gradient-like reflection bands on a smooth relief.
                const int slope=wave(u*2+(c>>1))+wave(v*2+(a>>1));
                z=128+(slope>>1)+(wave((slope*amount>>4)+t)>>2);
            } else if constexpr(Scene==15) { // Broad dunes with thin chromatic relief rather than noise.
                const int dune=u+(c*amount>>5)+(b>>2);
                z=128+wave(dune)+(wave(dune*3+v-t)>>3);
            } else if constexpr(Scene==16) { // Warm interlaced moire with slowly travelling highlights.
                const int weave=wave(u*4+(d>>1))*wave(v*3+(b>>1));
                z=128+(weave>>8)+((a+c)>>3);
            } else { // Chromatic rosette: angular carrier under radial petals.
                const PolarSample polar=polarAt(x,y);
                const int petals=wave(polar.angle*6+t);
                const int radius=(polar.r_q4*spatial)>>10;
                z=128+(wave(radius+(petals*amount>>5)-t)>>1)+(petals>>2);
            }
            dst[row*w+col]=pal(palette,static_cast<unsigned>(z+p.hue),dither,x);
        }
    }
}
}
const char* richerFieldsName(unsigned id) { return id<18?kNames[id]:nullptr; }
void renderRicherFields(uint16_t* dst,int x,int y,int w,int h,uint32_t tick,unsigned id,const RicherParams& params) {
    if(!dst||id>=18||x<0||y<0||w<=0||h<=0||w>320-x||h>240-y) return;
    prepare(tick,params);
    switch(id) {
#define FIELD(N) case N: draw<N>(dst,x,y,w,h,tick,params);break
        FIELD(0);FIELD(1);FIELD(2);FIELD(3);FIELD(4);FIELD(5);FIELD(6);FIELD(7);FIELD(8);
        FIELD(9);FIELD(10);FIELD(11);FIELD(12);FIELD(13);FIELD(14);FIELD(15);FIELD(16);FIELD(17);
#undef FIELD
    }
}
}
