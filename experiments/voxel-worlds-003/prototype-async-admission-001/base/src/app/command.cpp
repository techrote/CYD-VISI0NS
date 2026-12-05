#include "visions/command.h"
#include "visions/app.h"
#include <cmath>
#include <cstring>

namespace visions {
namespace {
bool unsignedDecimal(std::string_view token, uint32_t maximum, uint32_t& value) {
  if(token.empty()) return false;
  uint32_t n=0;
  for(const char c:token) {
    if(c<'0'||c>'9') return false;
    const auto digit=static_cast<uint32_t>(c-'0');
    if(digit>maximum||n>(maximum-digit)/10u) return false;
    n=n*10u+digit;
  }
  value=n;return true;
}
bool parameter(std::string_view token,float& value) {
  // Bounded decimal conversion avoids locale-dependent strtof and excludes
  // NaNs, infinities, hexadecimal floats and expensive unbounded exponents.
  if(token.empty()||token.size()>31) return false;
  size_t i=0;double number=0,scale=1;unsigned digits=0;
  while(i<token.size()&&token[i]>='0'&&token[i]<='9') {
    number=number*10+(token[i++]-'0');++digits;
  }
  if(i<token.size()&&token[i]=='.') {
    ++i;
    while(i<token.size()&&token[i]>='0'&&token[i]<='9') {
      scale*=0.1;number+=(token[i++]-'0')*scale;++digits;
    }
  }
  if(!digits) return false;
  if(i<token.size()&&(token[i]=='e'||token[i]=='E')) {
    ++i;bool negative=false;
    if(i<token.size()&&(token[i]=='+'||token[i]=='-'))negative=token[i++]=='-';
    uint32_t exponent=0;
    if(!unsignedDecimal(token.substr(i),38,exponent))return false;
    while(exponent--)number*=negative?0.1:10.0;
    i=token.size();
  }
  if(i!=token.size()||!std::isfinite(number)||number<0||number>1)return false;
  value=static_cast<float>(number);return std::isfinite(value);
}
struct Numeric {const char* name;CommandKind kind;uint32_t minimum,maximum;};
constexpr Numeric numeric[]={
  {"preset",CommandKind::Preset,0,kPresetCount-1},
  {"palette",CommandKind::Palette,0,kPaletteCount-1},
  {"cap",CommandKind::Cap,0,60},{"pipeline",CommandKind::Pipeline,1,16},
  {"parallel",CommandKind::Parallel,0,1},{"compute",CommandKind::Compute,0,1},{"bench",CommandKind::Bench,1,128},
  {"kernels",CommandKind::Kernels,3,101},{"hud",CommandKind::Hud,0,1},
  {"pause",CommandKind::Pause,0,1},{"damage",CommandKind::Damage,0,1},
  {"prepare",CommandKind::Prepare,0,1},
  {"batch",CommandKind::Batch,0,1},{"benchsteps",CommandKind::BenchSteps,1,4},
  {"trace",CommandKind::Trace,1,128}
};
struct Simple {const char* name;CommandKind kind;};
constexpr Simple simple[]={
  {"status",CommandKind::Status},{"stop",CommandKind::Stop},
  {"reset",CommandKind::Reset},{"next",CommandKind::Next},
  {"previous",CommandKind::Previous},{"help",CommandKind::Help}
};
}
bool parseCommand(std::string_view text,Command& output,const char*& error) {
  error="invalid command; send help";
  if(text.empty()||text.size()>159){error="empty or overlong command";return false;}
  for(const unsigned char c:text)if((c<32&&c!='\t')||c>126){error="command must be printable ASCII";return false;}
  std::string_view tokens[5];size_t count=0,position=0;
  while(position<text.size()) {
    while(position<text.size()&&(text[position]==' '||text[position]=='\t'))++position;
    if(position==text.size())break;
    if(count==5)return false;
    const size_t start=position;
    while(position<text.size()&&text[position]!=' '&&text[position]!='\t')++position;
    tokens[count++]=text.substr(start,position-start);
  }
  if(!count)return false;
  Command command;size_t first=0;
  if(tokens[0][0]=='@') {
    if(!unsignedDecimal(tokens[0].substr(1),UINT32_MAX,command.request_id)){error="invalid request id";return false;}
    if(++first==count)return false;
  }
  const auto name=tokens[first];const size_t arguments=count-first-1;
  for(const auto& item:simple)if(name==item.name) {
    if(arguments)return false;
    command.kind=item.kind;output=command;error="";return true;
  }
  for(const auto& item:numeric)if(name==item.name) {
    if(arguments!=1||!unsignedDecimal(tokens[first+1],item.maximum,command.value)||command.value<item.minimum)return false;
    if(item.kind==CommandKind::Pipeline&&command.value!=1&&command.value!=4&&command.value!=8&&command.value!=16)return false;
    command.kind=item.kind;output=command;error="";return true;
  }
  if(name=="horizon"&&arguments==1) {
    if(tokens[first+1]=="auto") command.value=0;
    else if(!unsignedDecimal(tokens[first+1],144,command.value)||command.value<32)return false;
    command.kind=CommandKind::Horizon;
  }else if(name=="scene"&&arguments==1) {
    const auto id=tokens[first+1];if(id.empty()||id.size()>=sizeof(command.scene))return false;
    for(const char c:id)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    std::memcpy(command.scene,id.data(),id.size());command.kind=CommandKind::Scene;
  }else if(name=="params"&&arguments==2) {
    if(!parameter(tokens[first+1],command.x)||!parameter(tokens[first+2],command.y))return false;
    command.kind=CommandKind::Parameters;
  }else if(name=="transport"&&arguments==1) {
    if(tokens[first+1]!="window"&&tokens[first+1]!="stream")return false;
    command.kind=CommandKind::Transport;command.value=tokens[first+1]=="stream";
  }else if(name=="model"&&arguments==1) {
    const auto model=tokens[first+1];
    if(model!="default"&&model!="q15"&&model!="float"&&model!="first-order"&&model!="maccormack")return false;
    // Preserve explicit aliases so the target can reject a model belonging to
    // a different specimen instead of silently treating it as the default.
    command.kind=CommandKind::Model;
    command.value=model=="float"?1:model=="first-order"?2:model=="q15"?3:model=="maccormack"?4:0;
  }else return false;
  output=command;error="";return true;
}
} // namespace visions
