#include "visions/command.h"
#include <cmath>
#include <cstring>
#include <iostream>
#include <string>

namespace {
unsigned checks=0;
void require(bool pass,const char* what){++checks;if(!pass){std::cerr<<"FAIL "<<what<<'\n';std::exit(1);}}
bool parse(std::string_view line,visions::Command& c){const char* error=nullptr;const bool ok=visions::parseCommand(line,c,error);require(error!=nullptr,"error string always valid");return ok;}
}
int main(){
 using namespace visions;
 Command c;
 for(const char* text:{"prepare 0","prepare 1","@19 prepare 1","status","stop","reset","next","previous","help","scene gate","preset 2","palette 7","params .5 1e-1","horizon auto","horizon 32","horizon 54","horizon 144","cap 60","pipeline 1","pipeline 4","pipeline 8","pipeline 16","parallel 1","compute 0","compute 1","model default","model q15","model float","model maccormack","model first-order","bench 128","kernels 101","hud 0","pause 1","damage 1","transport stream","transport window"})require(parse(text,c),text);
 require(parse("horizon 54",c)&&c.kind==CommandKind::Horizon&&c.value==54,"live horizon row parsed");
 require(parse("horizon auto",c)&&c.kind==CommandKind::Horizon&&c.value==0,"live horizon auto parsed");
 require(parse(" \t@4294967295\tparams 0.250 1.0e-1  ",c),"max request id and decimal grammar");
 require(c.request_id==UINT32_MAX&&c.kind==CommandKind::Parameters&&std::abs(c.x-.25f)<1e-6f&&std::abs(c.y-.1f)<1e-6f,"parsed values");
 require(parse("@0 scene reaction-diffusion",c)&&std::strcmp(c.scene,"reaction-diffusion")==0,"scene storage");
 for(const char* text:{""," ","@","@-1 status","@+1 status","@4294967296 status","@18446744073709551616 status","@1status","@1","status extra","stop 1","unknown","scene","scene gate extra","scene GATE","scene ga\"te","preset -1","preset 3","palette 8","params nan 0","params inf 0","params -0 0","params 0x1p-1 0","params 1.00001 0","params 0 2","params 0e999 0","params . 0","params 1e 0","params 0.5 0.5 extra","horizon 31","horizon 145","horizon -1","horizon 1e2","horizon AUTO","horizon auto extra","prepare","prepare 2","prepare -1","prepare +1","prepare 1x","prepare 1 extra","prepare 4294967296","cap 61","pipeline 2","parallel 2","compute 2","compute -1","model Q15","model double","model 0","bench 0","bench 129","bench 4294967297","kernels 2","kernels 102","hud +1","pause 1x","damage 2","transport dma","status\nreset"}) {
   c.request_id=123;c.value=987;c.kind=CommandKind::Help;require(!parse(text,c),text);
   require(c.request_id==123&&c.value==987&&c.kind==CommandKind::Help,"failure leaves output unchanged");
 }
 const char embedded[]={'s','t','a','t','u','s','\0','x'};require(!parse(std::string_view(embedded,sizeof(embedded)),c),"NUL rejects entire line");
 require(!parse(std::string(160,' '),c),"bounded line length");
 require(!parse(std::string("scene ")+std::string(48,'a'),c),"bounded scene id");
 // Exercise all byte values and nonterminated spans under the same sanitizers
 // as the application; no malformed input may become a partial command.
 for(unsigned b=0;b<256;++b){std::string text="status";text.push_back(static_cast<char>(b));if(b!=' '&&b!='\t')require(!parse(text,c),"trailing byte rejection");}
 uint32_t rng=0x9e3779b9;char bytes[160];
 for(unsigned n=0;n<20000;++n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;const size_t length=rng%160;for(size_t i=0;i<length;++i){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;bytes[i]=static_cast<char>(rng);}parse(std::string_view(bytes,length),c);}
 std::cout<<"command qualification: "<<checks<<" checks\n";
}
