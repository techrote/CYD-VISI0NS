#include "../src/lab_kernels.h"
#include "../src/life_bits.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
int main() {
    vl::initTables();
    for(auto scene : {vl::Scene::Cellular,vl::Scene::Feedback}) {
        vl::DemoState expected{},candidate{};
        assert(vl::allocateDemoState(&expected,scene)); assert(vl::allocateDemoState(&candidate,scene));
        for(int reset=0;reset<2;++reset) {
            vl::resetDemoState(&expected,17+reset); vl::resetDemoState(&candidate,17+reset);
            for(int frame=0;frame<32;++frame) {
                vl::setFastSimulation(false); vl::prepareStateForRender(&expected,scene,false);
                vl::setFastSimulation(true); vl::prepareStateForRender(&candidate,scene,true);
                const int bytes=scene==vl::Scene::Cellular ? 2400 : 19200;
                assert(!memcmp(scene==vl::Scene::Cellular ? expected.cell_a : expected.feedback_a,scene==vl::Scene::Cellular ? candidate.cell_a : candidate.feedback_a,bytes));
                assert(candidate.frame==expected.frame);
                if(scene==vl::Scene::Cellular) assert(vl::lifeBitsStep(candidate.cell_a,candidate.cell_b,160,120));
                else vl::feedbackFastStep(candidate.feedback_a,candidate.feedback_b,160,120,candidate.frame);
                vl::commitPrefetchedState(&candidate,scene);
            }
        }
        vl::releaseDemoState(&expected); vl::releaseDemoState(&candidate);
    }
    vl::setFastSimulation(false);
    for (int width : {8, 64, 128}) {
        const int height = 48, n = width * height;
        std::vector<uint8_t> a(n), b(n), pa(n/8), pb(n/8);
        for (int i=0; i<n; ++i) { a[i] = ((i*13+i/width*7)%11)<4; pa[i/8] |= a[i] << (i%8); }
        for (int step=0; step<32; ++step) {
            vl::lifeByteStep(a.data(),b.data(),width,height);
            vl::lifePackedStep(pa.data(),pb.data(),width,height);
            for (int i=0;i<n;++i) assert(b[i] == ((pb[i/8]>>(i%8))&1));
            a.swap(b); pa.swap(pb);
        }
    }
    int16_t f[512], q[512]; int max_error=0;
    for (unsigned phase=0;phase<4096;phase+=17) {
        vl::oscillatorFloat(f,512,phase); vl::oscillatorQ15(q,512,phase);
        for (int i=0;i<512;++i) { int e=std::abs(int(f[i])-int(q[i])); if(e>max_error) max_error=e; }
    }
    assert(max_error<=4);
    for(int width : {1,2,3,64,128,160}) for(int height : {1,2,48,120}) {
        std::vector<uint8_t> src(width*height),ref(src.size()),fast(src.size());
        for(size_t i=0;i<src.size();++i) src[i]=static_cast<uint8_t>(i*73+i/width*37);
        for(unsigned phase=0;phase<32;++phase) {
            vl::feedbackStep(src.data(),ref.data(),width,height,phase*7919U);
            vl::feedbackFastStep(src.data(),fast.data(),width,height,phase*7919U);
            assert(ref==fast); src=ref;
        }
    }
    uint16_t a[]={0xf800,0x07e0,0x001f,0xffff}, b[]={0,0,0,0}, o[4];
    vl::blend565(a,b,o,4,0); assert(!memcmp(a,o,sizeof(a)));
    vl::blend565(a,b,o,4,16); assert(!memcmp(b,o,sizeof(b)));
    std::vector<uint16_t> ba(2048),bb(2048),br(2048),bf(2048);
    for(int i=0;i<2048;++i) { ba[i]=static_cast<uint16_t>(i*7919); bb[i]=static_cast<uint16_t>(i*4153+12345); }
    for(int weight=0;weight<256;++weight) {
        vl::blend565(ba.data(),bb.data(),br.data(),ba.size(),weight);
        vl::blendPacked565(ba.data(),bb.data(),bf.data(),ba.size(),weight);
        assert(br==bf);
    }
    for (auto scene : {vl::Scene::Plasma,vl::Scene::Interference,vl::Scene::Cellular,vl::Scene::Feedback}) {
        vl::DemoState state{}; assert(vl::allocateDemoState(&state,scene));
        std::vector<uint16_t> image(320*240);
        std::vector<uint16_t> fast(320*240);
        for(unsigned phase : {0U,17U,255U,256U,65535U}) {
            vl::renderRgb565(image.data(),0,0,320,240,scene,&state,phase);
            vl::renderFast(fast.data(),0,0,320,240,scene,&state,phase,false);
            assert(image==fast);
            vl::renderFast(fast.data(),0,0,320,240,scene,&state,phase,true);
            for(int i=0;i<320*240;++i) assert(image[i]==static_cast<uint16_t>((fast[i]>>8)|(fast[i]<<8)));
        }
        vl::renderRgb565(image.data(),0,0,320,240,scene,&state,17);
        char path[128]; snprintf(path,sizeof(path),"evidence/preview-%s.ppm",vl::sceneName(scene));
        FILE *fp=fopen(path,"wb"); assert(fp); fprintf(fp,"P6\n320 240\n255\n");
        for(auto v:image) { unsigned char c[]={static_cast<unsigned char>(((v>>11)&31)*255/31),static_cast<unsigned char>(((v>>5)&63)*255/63),static_cast<unsigned char>((v&31)*255/31)}; fwrite(c,1,3,fp); } fclose(fp);
        for(int i=0;i<10;++i) vl::advanceDemoState(&state,scene);
        vl::releaseDemoState(&state);
    }
    printf("PASS: Life equivalence, oscillator max error %d LSB, blend endpoints, four native previews, state lifecycle\n",max_error);
}
