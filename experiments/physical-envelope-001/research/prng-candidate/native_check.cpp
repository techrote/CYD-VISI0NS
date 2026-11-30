#include "prng_kernels.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace vl::prng;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x); std::abort(); } } while (0)
static std::vector<uint8_t> hex(const char *text) {
    std::vector<uint8_t> out;
    while (*text) { char b[3]={text[0],text[1],0}; out.push_back(static_cast<uint8_t>(std::strtoul(b,nullptr,16))); text+=2; }
    return out;
}
static void knownVectors() {
    Aes128Key expanded;
    uint8_t result[16];
    const auto key=hex("000102030405060708090a0b0c0d0e0f");
    const auto input=hex("00112233445566778899aabbccddeeff");
    const auto expected=hex("69c4e0d86a7b0430d8cdb78070b4c55a");
    aes128SetKey(expanded,key.data()); aes128EncryptBlock(expanded,input.data(),result);
    CHECK(std::memcmp(result,expected.data(),16)==0);
    std::memcpy(result,input.data(),16); aes128EncryptBlock(expanded,result,result);
    CHECK(std::memcmp(result,expected.data(),16)==0);
    uint8_t zero[16]={}; aes128SetKey(expanded,zero); aes128EncryptBlock(expanded,zero,result);
    CHECK(std::memcmp(result,hex("66e94bd4ef8a2c3b884cfa59ca342b2e").data(),16)==0);
    const auto ctr_key=hex("2b7e151628aed2a6abf7158809cf4f3c");
    const auto counter=hex("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff");
    const auto plain=hex("6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51"
                         "30c81c46a35ce411e5fbc1191a0a52eff69f2445df4f9b17ad2b417be66c3710");
    const auto cipher=hex("874d6191b620e3261bef6864990db6ce9806f66b7970fdff8617187bb9fffdff"
                          "5ae4df3edbd5d35e5b4f09020db03eab1e031dda2fbe03d1792170a0f3009cee");
    Aes128Ctr state; std::vector<uint8_t> output(64);
    aes128CtrInit(state,ctr_key.data(),counter.data()); aes128CtrXor(state,plain.data(),output.data(),64);
    CHECK(output==cipher);
    aes128CtrInit(state,ctr_key.data(),counter.data());
    for (size_t offset=0;offset<64;++offset) aes128CtrXor(state,plain.data()+offset,output.data()+offset,1);
    CHECK(output==cipher);
    output=plain; aes128CtrInit(state,ctr_key.data(),counter.data());
    aes128CtrXor(state,output.data(),output.data(),output.size()); CHECK(output==cipher);
    std::puts("PASS AES128 FIPS197 ECB,zero vector,in-place,SP800-38A 4-block CTR,byte chunks");
}
static void ctrGuardsAndContinuity() {
    uint8_t key[16],counter[16];
    for (unsigned i=0;i<16;++i) { key[i]=static_cast<uint8_t>(i*17U+3U); counter[i]=static_cast<uint8_t>(i*29U); }
    const size_t lengths[]={0,1,2,3,4,7,15,16,17,31,32,33,63,64,65,255,256,257,2047,2048,2049};
    for (size_t bytes:lengths) for (size_t guard:{1U,2U,3U,16U}) {
        std::vector<uint8_t> whole(bytes+guard*2,0xa5),chunked=whole,zero(bytes,0);
        Aes128Ctr a,b,c;
        aes128CtrInit(a,key,counter); aes128CtrInit(b,key,counter); aes128CtrInit(c,key,counter);
        aes128CtrFill(a,whole.data()+guard,bytes);
        size_t offset=0;
        while (offset<bytes) {
            const size_t count=std::min(bytes-offset,(offset*13U+7U)%37U+1U);
            aes128CtrFill(b,chunked.data()+guard+offset,count); offset+=count;
        }
        CHECK(whole==chunked && a.offset==b.offset);
        CHECK(std::memcmp(a.counter,b.counter,16)==0 && std::memcmp(a.stream,b.stream,16)==0);
        aes128CtrXor(c,zero.data(),chunked.data()+guard,bytes); CHECK(whole==chunked);
        for (size_t i=0;i<guard;++i) CHECK(whole[i]==0xa5 && whole[guard+bytes+i]==0xa5);
        const auto saved=a; aes128CtrFill(a,nullptr,0); aes128CtrXor(a,nullptr,nullptr,0);
        CHECK(a.offset==saved.offset && std::memcmp(a.counter,saved.counter,16)==0);
    }
    std::memset(counter,0xff,16); Aes128Ctr state;
    aes128CtrInit(state,key,counter); uint8_t out[32],first[16],second[16],zero[16]={};
    aes128EncryptBlock(state.key,counter,first); aes128EncryptBlock(state.key,zero,second);
    aes128CtrFill(state,out,32);
    CHECK(std::memcmp(out,first,16)==0 && std::memcmp(out+16,second,16)==0);
    CHECK(state.offset==0 && state.counter[15]==1);
    for (unsigned i=0;i<15;++i) CHECK(state.counter[i]==0);
    Aes128Ctr other; uint8_t alternative[32];
    key[0]^=1; aes128CtrInit(other,key,counter); aes128CtrFill(other,alternative,32);
    CHECK(std::memcmp(out,alternative,32)!=0);
    key[0]^=1; counter[0]^=1; aes128CtrInit(other,key,counter); aes128CtrFill(other,alternative,32);
    CHECK(std::memcmp(out,alternative,32)!=0);
    std::puts("PASS CTR guards/odd lengths/2048B batches/chunk state/counter carry/key+counter changes");
}
template<typename State, void (*Seed)(State &,uint32_t),
         uint32_t (*Next)(State &), void (*Fill)(State &,uint8_t *,size_t)>
static void cpuPrngChecks() {
    for (uint32_t seed:{0U,1U,0x56495331U,0xffffffffU}) {
        for (size_t bytes:{0U,1U,3U,4U,7U,16U,32U,255U,256U,2048U,2049U}) {
            State a,b; Seed(a,seed); Seed(b,seed);
            std::vector<uint8_t> output(bytes+6,0xa5),expected=output;
            Fill(a,output.data()+3,bytes);
            for (size_t i=0;i<bytes;) {
                uint32_t word=Next(b);
                for (unsigned j=0;j<4 && i<bytes;++j,++i,word>>=8U)
                    expected[3+i]=static_cast<uint8_t>(word);
            }
            CHECK(output==expected && std::memcmp(&a,&b,sizeof(a))==0);
            Fill(a,nullptr,0); CHECK(std::memcmp(&a,&b,sizeof(a))==0);
        }
    }
    State a,b; Seed(a,1); Seed(b,2); uint8_t first[32],second[32];
    Fill(a,first,sizeof(first)); Fill(b,second,sizeof(second));
    CHECK(std::memcmp(first,second,sizeof(first))!=0);
}
int main() {
    static_assert(sizeof(XorShift32)==4,"xorshift state");
    static_assert(sizeof(Xoshiro128pp)==16,"xoshiro state");
    static_assert(sizeof(Aes128Key)==176,"AES schedule size");
    knownVectors(); ctrGuardsAndContinuity();
    XorShift32 xor_state; seedXorShift32(xor_state,1);
    CHECK(nextXorShift32(xor_state)==270369U);
    CHECK(nextXorShift32(xor_state)==67634689U);
    CHECK(nextXorShift32(xor_state)==2647435461U);
    Xoshiro128pp xoshiro{{1,2,3,4}};
    CHECK(nextXoshiro128pp(xoshiro)==641U);
    CHECK(nextXoshiro128pp(xoshiro)==1573767U);
    cpuPrngChecks<XorShift32,seedXorShift32,nextXorShift32,fillXorShift32>();
    cpuPrngChecks<Xoshiro128pp,seedXoshiro128pp,nextXoshiro128pp,fillXoshiro128pp>();
    std::puts("PASS CPU PRNG published transitions/reseed/guards/LE serialization/odd-call consumption");
    std::printf("HOST_SIZE,xorshift=%zu,xoshiro=%zu,aes_key=%zu,aes_ctr=%zu,size_t=%zu\n",
                sizeof(XorShift32),sizeof(Xoshiro128pp),sizeof(Aes128Key),sizeof(Aes128Ctr),sizeof(size_t));
    std::puts("PRNG_NATIVE_RESULT,PASS,physical=NOTRUN,statistical_quality=NOTASSESSED");
}
