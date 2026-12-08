from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess


EXPECTED_SOURCE_SHA256 = "c6de33671cfbe9bec42b4f25baa6d526262875c1ff91a27efcca9797b4f13952"
EXPECTED_COMMIT = "0b630a1f5b3614f489b61b36ed2f841cf809f811"
EXPECTED_TREE = "8bdf009e4a7efb632ff14a937f343f4ddf824f49"
DEFAULT_SOURCE = Path(
    r"C:\cyd-diviner\_radiance-exact-hotpath-20261208-001\src\population\radiance_voxel.cpp"
)


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def extract(source: str, start_token: str, end_token: str, label: str) -> tuple[str, int, int]:
    start = source.find(start_token)
    if start < 0:
        raise SystemExit(f"Cannot find start of {label}")
    end = source.find(end_token, start)
    if end < 0:
        raise SystemExit(f"Cannot find end of {label}")
    end += len(end_token)
    body = source[start:end]
    line_start = source.count("\n", 0, start) + 1
    line_end = source.count("\n", 0, end) + 1
    return body, line_start, line_end


VARIANTS = r"""
namespace exact {
struct BilinearWeights { uint8_t w00,w10,w01,w11; };

constexpr BilinearWeights makeWeights(unsigned fx,unsigned fy) {
  const unsigned c0=5u-fx,c1=fx,f0=6u-fy,f1=fy;
  return {uint8_t(c0*f0),uint8_t(c1*f0),uint8_t(c0*f1),uint8_t(c1*f1)};
}

constexpr std::array<BilinearWeights,30> makeWeightTable() {
  std::array<BilinearWeights,30> weights{};
  for(unsigned fy=0;fy<6;++fy)
    for(unsigned fx=0;fx<5;++fx)
      weights[fy*5u+fx]=makeWeights(fx,fy);
  return weights;
}
constexpr auto bilinearWeights=makeWeightTable();

constexpr uint16_t pack9Channels(uint8_t pixel) {
  return uint16_t((uint16_t(pixel&0xf0u)<<5)|(pixel&0x0fu));
}
constexpr std::array<uint16_t,256> makeExpand9Table() {
  std::array<uint16_t,256> values{};
  for(unsigned i=0;i<256;++i) values[i]=pack9Channels(uint8_t(i));
  return values;
}
constexpr auto expand9=makeExpand9Table();
constexpr std::array<uint8_t,466> makeDivide30Table() {
  std::array<uint8_t,466> values{};
  for(unsigned i=0;i<values.size();++i) values[i]=uint8_t(i/30u);
  return values;
}
constexpr auto divide30=makeDivide30Table();

inline uint32_t packChannels(uint8_t pixel) {
  return uint32_t(pixel&0x0fu)|(uint32_t(pixel&0xf0u)<<12);
}

inline uint8_t scalarWeighted4(uint8_t a,uint8_t b,uint8_t c,uint8_t d,
                              BilinearWeights w) {
  const unsigned hi=((unsigned(a>>4)*w.w00)+(unsigned(b>>4)*w.w10)+
                     (unsigned(c>>4)*w.w01)+(unsigned(d>>4)*w.w11)+15u)/30u;
  const unsigned lo=((unsigned(a&15u)*w.w00)+(unsigned(b&15u)*w.w10)+
                     (unsigned(c&15u)*w.w01)+(unsigned(d&15u)*w.w11)+15u)/30u;
  return uint8_t((hi<<4)|lo);
}

inline uint8_t packedWeighted4(uint8_t a,uint8_t b,uint8_t c,uint8_t d,
                               BilinearWeights w) {
  uint32_t sum=packChannels(a)*w.w00;
  sum+=packChannels(b)*w.w10;
  sum+=packChannels(c)*w.w01;
  sum+=packChannels(d)*w.w11;
  sum+=0x000f000fu;
  const unsigned hi=(sum>>16)/30u;
  const unsigned lo=(sum&0xffffu)/30u;
  return uint8_t((hi<<4)|lo);
}

inline uint32_t packed9Sum4(uint16_t a,uint16_t b,uint16_t c,uint16_t d,
                           BilinearWeights w) {
  uint32_t sum=uint32_t(a)*w.w00;
  sum+=uint32_t(b)*w.w10;
  sum+=uint32_t(c)*w.w01;
  sum+=uint32_t(d)*w.w11;
  return sum+0x00001e0fu;
}

inline uint8_t packed9Divide(uint32_t rounded) {
  const unsigned hi=(rounded>>9)&0x1ffu;
  const unsigned lo=rounded&0x1ffu;
  return uint8_t(((hi/30u)<<4)|(lo/30u));
}

inline uint8_t packed9DivideLut(uint32_t rounded) {
  const unsigned hi=(rounded>>9)&0x1ffu;
  const unsigned lo=rounded&0x1ffu;
  return uint8_t((unsigned(divide30[hi])<<4)|divide30[lo]);
}

inline uint8_t packed9Weighted4(uint8_t a,uint8_t b,uint8_t c,uint8_t d,
                                BilinearWeights w) {
  return packed9Divide(packed9Sum4(pack9Channels(a),pack9Channels(b),
                                   pack9Channels(c),pack9Channels(d),w));
}

inline uint8_t packed9ExpandedWeighted4(uint8_t a,uint8_t b,uint8_t c,uint8_t d,
                                        BilinearWeights w,bool quotientLut) {
  const uint32_t rounded=packed9Sum4(expand9[a],expand9[b],expand9[c],expand9[d],w);
  return quotientLut?packed9DivideLut(rounded):packed9Divide(rounded);
}

inline void loadQuad(const uint8_t* field,const ReconstructX& x,int y,
                     uint8_t& a,uint8_t& b,uint8_t& c,uint8_t& d,int& fy) {
  const unsigned row=reconstructionRows[unsigned(y)];
  const int base=int(row&~7u);
  fy=int(row&7u);
  const int next=base+(base<(CH-1)*CW?CW:0);
  a=field[base+x.left];
  b=field[base+x.right];
  c=field[next+x.left];
  d=field[next+x.right];
}

extern "C" NOINLINE uint8_t probe_packed_separable(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  const unsigned c0=5u-x.fx,c1=x.fx,f0=6u-unsigned(fy),f1=unsigned(fy);
  const uint32_t top=packChannels(a)*c0+packChannels(b)*c1;
  const uint32_t bottom=packChannels(c)*c0+packChannels(d)*c1;
  const uint32_t sum=top*f0+bottom*f1+0x000f000fu;
  const unsigned hi=(sum>>16)/30u;
  const unsigned lo=(sum&0xffffu)/30u;
  return uint8_t((hi<<4)|lo);
}

extern "C" NOINLINE uint8_t probe_scalar_direct_inline(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  return scalarWeighted4(a,b,c,d,makeWeights(x.fx,unsigned(fy)));
}

extern "C" NOINLINE uint8_t probe_packed_direct_inline(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  return packedWeighted4(a,b,c,d,makeWeights(x.fx,unsigned(fy)));
}

extern "C" NOINLINE uint8_t probe_scalar_direct_lut(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  return scalarWeighted4(a,b,c,d,bilinearWeights[unsigned(fy)*5u+x.fx]);
}

extern "C" NOINLINE uint8_t probe_packed_direct_lut(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  return packedWeighted4(a,b,c,d,bilinearWeights[unsigned(fy)*5u+x.fx]);
}

extern "C" NOINLINE uint8_t probe_packed9_direct_lut(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  const auto w=bilinearWeights[unsigned(fy)*5u+x.fx];
  const uint32_t rounded=packed9Sum4(pack9Channels(a),pack9Channels(b),
                                     pack9Channels(c),pack9Channels(d),w);
  return packed9Divide(rounded);
}

extern "C" NOINLINE uint8_t probe_packed9_quotient_lut(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  const auto w=bilinearWeights[unsigned(fy)*5u+x.fx];
  const uint32_t rounded=packed9Sum4(pack9Channels(a),pack9Channels(b),
                                     pack9Channels(c),pack9Channels(d),w);
  return packed9DivideLut(rounded);
}

extern "C" NOINLINE uint8_t probe_packed9_expand_lut(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  const auto w=bilinearWeights[unsigned(fy)*5u+x.fx];
  const uint32_t rounded=packed9Sum4(expand9[a],expand9[b],expand9[c],expand9[d],w);
  return packed9Divide(rounded);
}

extern "C" NOINLINE uint8_t probe_packed9_expand_quotient_lut(
    const uint8_t* field,const ReconstructX& x,int y) {
  uint8_t a,b,c,d;int fy;
  loadQuad(field,x,y,a,b,c,d,fy);
  const auto w=bilinearWeights[unsigned(fy)*5u+x.fx];
  const uint32_t rounded=packed9Sum4(expand9[a],expand9[b],expand9[c],expand9[d],w);
  return packed9DivideLut(rounded);
}
} // namespace exact

#if !defined(PROBE_TARGET_OBJECT)
namespace {
using Fn=uint8_t (*)(const uint8_t*,const exact::ReconstructX&,int);
constexpr size_t kPixels=size_t(kWidth)*size_t(kHeight);
constexpr size_t kFields=4;
constexpr unsigned kBenchFrames=32;
constexpr unsigned kBenchRepeats=7;
volatile uint64_t benchmarkSink=0;

unsigned channelReference(unsigned p,unsigned q,unsigned r,unsigned s,
                          unsigned fx,unsigned fy) {
  const unsigned c0=5u-fx,c1=fx,f0=6u-fy,f1=fy;
  return ((p*c0+q*c1)*f0+(r*c0+s*c1)*f1+15u)/30u;
}

void fail(const std::string& message) {
  std::cerr << "FAIL: " << message << "\n";
  std::exit(2);
}

void checkWeightBounds() {
  unsigned maxWeight=0;
  for(unsigned fy=0;fy<6;++fy) for(unsigned fx=0;fx<5;++fx) {
    const auto w=exact::bilinearWeights[fy*5u+fx];
    const unsigned sum=unsigned(w.w00)+w.w10+w.w01+w.w11;
    maxWeight=std::max(maxWeight,std::max({unsigned(w.w00),unsigned(w.w10),
                                          unsigned(w.w01),unsigned(w.w11)}));
    if(sum!=30u) fail("bilinear coefficient sum is not 30");
    const auto direct=exact::makeWeights(fx,fy);
    if(w.w00!=direct.w00||w.w10!=direct.w10||w.w01!=direct.w01||w.w11!=direct.w11)
      fail("coefficient LUT differs from direct fx/fy weights");
  }
  const unsigned maxLane=15u*30u+15u;
  if(maxWeight>30u||maxLane!=465u||maxLane>=65536u)
    fail("packed-lane no-carry bound failed");
  for(unsigned i=0;i<256;++i)
    if(exact::expand9[i]!=exact::pack9Channels(uint8_t(i)))
      fail("9-bit expansion LUT differs from direct packing");
  for(unsigned i=0;i<466;++i)
    if(exact::divide30[i]!=i/30u)
      fail("quotient LUT differs from exact integer division");
  std::cout << "PASS weight bounds: sum=30, max coefficient=" << maxWeight
            << ", lane max after rounding=" << maxLane << "/65535\n";
}

void exhaustiveNibbleWeights() {
  uint64_t cases=0;
  for(unsigned fy=0;fy<6;++fy) for(unsigned fx=0;fx<5;++fx) {
    const auto w=exact::bilinearWeights[fy*5u+fx];
    for(unsigned code=0;code<65536u;++code) {
      const unsigned p=code&15u,q=(code>>4)&15u;
      const unsigned r=(code>>8)&15u,s=(code>>12)&15u;
      const uint8_t a=uint8_t((p<<4)|p),b=uint8_t((q<<4)|q);
      const uint8_t c=uint8_t((r<<4)|r),d=uint8_t((s<<4)|s);
      const unsigned expected=channelReference(p,q,r,s,fx,fy);
      const uint8_t scalar=exact::scalarWeighted4(a,b,c,d,w);
      const uint8_t packed=exact::packedWeighted4(a,b,c,d,w);
      const uint8_t packed9=exact::packed9Weighted4(a,b,c,d,w);
      if((scalar>>4)!=expected||(scalar&15u)!=expected||
         (packed>>4)!=expected||(packed&15u)!=expected||
         (packed9>>4)!=expected||(packed9&15u)!=expected)
        fail("exhaustive duplicated-channel nibble case differs");

      const uint8_t ac=uint8_t((p<<4)|(15u-p)),bc=uint8_t((q<<4)|(15u-q));
      const uint8_t cc=uint8_t((r<<4)|(15u-r)),dc=uint8_t((s<<4)|(15u-s));
      const unsigned expectedLow=channelReference(15u-p,15u-q,15u-r,15u-s,fx,fy);
      const uint8_t mixed=exact::packedWeighted4(ac,bc,cc,dc,w);
      const uint8_t mixed9=exact::packed9Weighted4(ac,bc,cc,dc,w);
      const uint8_t mixed9q=exact::packed9ExpandedWeighted4(ac,bc,cc,dc,w,true);
      if((mixed>>4)!=expected||(mixed&15u)!=expectedLow||
         (mixed9>>4)!=expected||(mixed9&15u)!=expectedLow||
         (mixed9q>>4)!=expected||(mixed9q&15u)!=expectedLow)
        fail("exhaustive complementary two-lane nibble case differs");
      ++cases;
    }
  }
  std::cout << "PASS exhaustive nibble/weight cases: " << cases
            << " tuples, 16-bit and 9-bit two-lane checks included\n";
}

void randomizedByteQuads() {
  std::mt19937 rng(0x7265636fu);
  constexpr unsigned kCases=500000;
  for(unsigned i=0;i<kCases;++i) {
    const uint8_t a=uint8_t(rng()),b=uint8_t(rng()),c=uint8_t(rng()),d=uint8_t(rng());
    const unsigned fx=rng()%5u,fy=rng()%6u;
    const auto w=exact::bilinearWeights[fy*5u+fx];
    const unsigned hi=channelReference(a>>4,b>>4,c>>4,d>>4,fx,fy);
    const unsigned lo=channelReference(a&15u,b&15u,c&15u,d&15u,fx,fy);
    const uint8_t expected=uint8_t((hi<<4)|lo);
    if(exact::scalarWeighted4(a,b,c,d,w)!=expected||
       exact::packedWeighted4(a,b,c,d,w)!=expected||
       exact::packedWeighted4(a,b,c,d,exact::makeWeights(fx,fy))!=expected||
       exact::packed9Weighted4(a,b,c,d,w)!=expected||
       exact::packed9ExpandedWeighted4(a,b,c,d,w,false)!=expected||
       exact::packed9ExpandedWeighted4(a,b,c,d,w,true)!=expected)
      fail("random mixed-byte weighted interpolation differs");
  }
  std::cout << "PASS randomized mixed-byte tuples: " << kCases << "\n";
}

void checkField(const std::array<uint8_t,exact::CW*exact::CH>& field,
                const std::string& label) {
  const std::array<Fn,9> variants={
    exact::probe_packed_separable,
    exact::probe_scalar_direct_inline,
    exact::probe_packed_direct_inline,
    exact::probe_scalar_direct_lut,
    exact::probe_packed_direct_lut,
    exact::probe_packed9_direct_lut,
    exact::probe_packed9_quotient_lut,
    exact::probe_packed9_expand_lut,
    exact::probe_packed9_expand_quotient_lut,
  };
  for(int y=0;y<kHeight;++y) for(int x=0;x<kWidth;++x) {
    const auto map=exact::reconstructX(x);
    const uint8_t reference=exact::probe_reference(field.data(),map,y);
    const uint8_t original=exact::reconstruct(field.data(),x,y);
    if(reference!=original) fail(label+": mapped reference differs from source original");
    for(const Fn candidate:variants)
      if(candidate(field.data(),map,y)!=reference)
        fail(label+": candidate pixel differs from the pinned mapped function");
  }
}

void verifyMappedImages() {
  std::array<uint8_t,exact::CW*exact::CH> field{};
  for(unsigned mode=0;mode<3;++mode) {
    for(unsigned i=0;i<field.size();++i) {
      uint32_t x=i;
      x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
      field[i]=uint8_t(mode==0?i*37u+11u:
                       mode==1?x&255u:
                       ((i/unsigned(exact::CW))^i)&255u);
    }
    checkField(field,"source-pattern-"+std::to_string(mode));
  }
  std::mt19937 rng(0x766f7865u);
  constexpr unsigned kRandomFields=48;
  for(unsigned n=0;n<kRandomFields;++n) {
    for(auto& byte:field) byte=uint8_t(rng());
    checkField(field,"random-field-"+std::to_string(n));
  }
  std::cout << "PASS full mapped rasters: 3 source patterns + "
            << kRandomFields << " random byte fields x 320x240\n";
}

uint64_t runBenchmark(Fn fn,const std::array<uint8_t,exact::CW*exact::CH>* fields,
                      const std::array<exact::ReconstructX,kWidth>& xMap) {
  uint64_t checksum=0;
  for(unsigned frame=0;frame<kBenchFrames;++frame) {
    for(int y=0;y<kHeight;++y) {
      const unsigned rowSalt=unsigned(y)*3u+frame*7u;
      for(int x=0;x<kWidth;++x) {
        const unsigned index=unsigned(y*kWidth+x);
        const auto& field=fields[(index+rowSalt)&(kFields-1u)];
        checksum+=fn(field.data(),xMap[unsigned(x)],y);
      }
    }
  }
  benchmarkSink^=checksum;
  return checksum;
}

void benchmark() {
  const std::array<Fn,10> fns={
    exact::probe_reference,
    exact::probe_packed_separable,
    exact::probe_scalar_direct_inline,
    exact::probe_packed_direct_inline,
    exact::probe_scalar_direct_lut,
    exact::probe_packed_direct_lut,
    exact::probe_packed9_direct_lut,
    exact::probe_packed9_quotient_lut,
    exact::probe_packed9_expand_lut,
    exact::probe_packed9_expand_quotient_lut,
  };
  const std::array<const char*,10> names={
    "scalar_source_reference", "packed_separable", "scalar_direct_inline",
    "packed_direct_inline", "scalar_direct_lut", "packed_direct_lut",
    "packed9_direct_lut", "packed9_quotient_lut", "packed9_expand_lut",
    "packed9_expand_quotient_lut",
  };
  std::array<exact::ReconstructX,kWidth> xMap{};
  for(int x=0;x<kWidth;++x)xMap[unsigned(x)]=exact::reconstructX(x);
  std::array<std::array<uint8_t,exact::CW*exact::CH>,kFields> fields{};
  std::mt19937 rng(0x62656e63u);
  for(auto& field:fields)for(auto& byte:field)byte=uint8_t(rng());

  std::array<std::vector<double>,10> samples{};
  std::array<uint64_t,10> checksums{};
  for(unsigned i=0;i<fns.size();++i)checksums[i]=runBenchmark(fns[i],fields.data(),xMap);
  for(unsigned repeat=0;repeat<kBenchRepeats;++repeat) {
    for(unsigned step=0;step<fns.size();++step) {
      const unsigned i=(step+repeat)%unsigned(fns.size());
      const auto start=std::chrono::steady_clock::now();
      const uint64_t checksum=runBenchmark(fns[i],fields.data(),xMap);
      const auto stop=std::chrono::steady_clock::now();
      if(checksum!=checksums[i])fail(std::string(names[i])+": benchmark checksum changed");
      const double ns=std::chrono::duration<double,std::nano>(stop-start).count();
      samples[i].push_back(ns/(double(kBenchFrames)*double(kPixels)));
    }
  }
  std::cout << "Native timing: clang-compiled full 320x240 map, " << kBenchFrames
            << " frames/sample, " << kBenchRepeats << " samples/variant, 4 rotating 2,560-byte fields\n";
  for(unsigned i=0;i<fns.size();++i) {
    auto values=samples[i];
    std::sort(values.begin(),values.end());
    const double ns=values[values.size()/2];
    std::cout << names[i] << " median_ns/call=" << std::fixed << std::setprecision(2)
              << ns << " Mpx/s=" << (1000.0/ns) << " checksum=" << checksums[i] << "\n";
  }
}
} // namespace

int main() {
  checkWeightBounds();
  exhaustiveNibbleWeights();
  randomizedByteQuads();
  verifyMappedImages();
  benchmark();
  std::cout << "benchmark_sink=" << benchmarkSink << "\n";
  return 0;
}
#endif // !PROBE_TARGET_OBJECT
"""


def generate(source_path: Path, output_path: Path) -> dict:
    raw = source_path.read_bytes()
    source_hash = sha256(raw)
    repo_root = source_path.resolve().parents[2]
    head = subprocess.run(
        ["git", "-C", str(repo_root), "rev-parse", "HEAD"],
        check=True,
        capture_output=True,
        text=True,
    ).stdout.strip()
    tree = subprocess.run(
        ["git", "-C", str(repo_root), "show", "-s", "--format=%T", "HEAD"],
        check=True,
        capture_output=True,
        text=True,
    ).stdout.strip()
    status = subprocess.run(
        ["git", "-C", str(repo_root), "status", "--porcelain"],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    if head != EXPECTED_COMMIT or tree != EXPECTED_TREE or status:
        raise SystemExit(
            f"Pinned R checkout is not clean HEAD {EXPECTED_COMMIT}: "
            f"HEAD={head}, tree={tree}, status={status!r}; stop and re-review"
        )
    if source_hash != EXPECTED_SOURCE_SHA256:
        raise SystemExit(
            "Pinned R source changed: expected "
            f"{EXPECTED_SOURCE_SHA256}, observed {source_hash}; stop and re-review"
        )
    source = raw.decode("utf-8")
    clamp_code, clamp_line, _ = extract(
        source, "int clamp(int n,int a,int b){", "}", "source clamp helper"
    )
    original, original_line, original_end = extract(
        source,
        "uint8_t reconstruct(const uint8_t* field,int x,int y){",
        "\n}",
        "original source reconstruct",
    )
    mapped_start = (
        "#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP)\n"
        "struct ReconstructX { uint8_t left,right,fx; };"
    )
    mapped, mapped_line, mapped_end = extract(
        source,
        mapped_start,
        "\n#endif\nuint8_t composite",
        "source mapped reconstruction and row LUT",
    )
    mapped = mapped[: mapped.rfind("\nuint8_t composite")]
    mapped_end = mapped_line + mapped.count("\n")
    if not original.endswith("}") or "reconstructionRows" not in mapped:
        raise SystemExit("Extracted source boundaries are not the expected functions")
    mapped = mapped.replace(
        "uint8_t reconstructMapped(const uint8_t* field,const ReconstructX& x,int y){",
        "extern \"C\" NOINLINE uint8_t probe_reference(const uint8_t* field,const ReconstructX& x,int y){",
        1,
    )
    if "probe_reference(" not in mapped:
        raise SystemExit("Failed to export the exact mapped reference body")
    content = (
        "// Generated from pinned R source; do not edit this generated copy.\n"
        "// Source file SHA-256: " + source_hash + "\n"
        "#include <algorithm>\n#include <array>\n#include <cstdint>\n"
        "#if !defined(PROBE_TARGET_OBJECT)\n"
        "#include <chrono>\n#include <cstdlib>\n#include <iomanip>\n"
        "#include <iostream>\n#include <random>\n#include <string>\n#include <vector>\n"
        "#endif\n"
        "#if defined(_MSC_VER)\n#define NOINLINE __declspec(noinline)\n"
        "#else\n#define NOINLINE __attribute__((noinline))\n#endif\n"
        "constexpr int kWidth=320,kHeight=240;\n"
        "#define VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP 1\n"
        "#define VISIONS_RADIANCE_EXACT_RECONSTRUCT_ROW_LUT 1\n"
        "namespace exact {\nconstexpr int CW=64,CH=40;\n"
        + clamp_code + "\n" + original + "\n"
        + mapped + "\n} // namespace exact\n"
        + VARIANTS
    )
    output_path.write_text(content, encoding="utf-8", newline="\n")
    metadata = {
        "schema": 1,
        "source_commit": EXPECTED_COMMIT,
        "source_tree": EXPECTED_TREE,
        "source_checkout_clean": True,
        "source_file": str(source_path.resolve()),
        "source_file_sha256": source_hash,
        "extracted_source_functions": {
            "clamp": {"start_line": clamp_line},
            "reconstruct_original": {"start_line": original_line, "end_line": original_end},
            "reconstruct_mapped_and_row_lut": {"start_line": mapped_line, "end_line": mapped_end},
        },
        "generated_source": str(output_path.resolve()),
        "generated_source_sha256": sha256(output_path.read_bytes()),
        "pixel_domain": "320x240",
        "field_domain": "64x40 uint8_t; each byte has two independent 4-bit channels",
        "scope": "standalone native/ESP32-GCC algorithm probe; no source checkout edits",
    }
    metadata_path = output_path.with_name("generation.json")
    metadata_path.write_text(json.dumps(metadata, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return metadata


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    parser.add_argument("--output", type=Path, default=Path(__file__).with_name("reconstruct_probe.cpp"))
    args = parser.parse_args()
    metadata = generate(args.source, args.output)
    print(json.dumps(metadata, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
