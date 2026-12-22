#include "../src/moho/NetAddress.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace Moho;
using Host=NetSocketHost;
using Resolver=NetNameResolver;

#include "netaddress_script.inc"

void Probe::Prepare() {}
bool Probe::InitProbe() { return Init(); }
const char* Probe::ErrorProbe() { return Error(); }
bool Probe::Lookup(const char* name,uint16_t fallback,bool tcp,uint32_t& a,uint16_t& p) {
    return NET_Resolve(*this,*this,name,fallback,tcp,a,p);
}
std::string Format(uint32_t address,bool shifted) {
    return shifted ? NET_FormatIPv4(address) : NET_FormatAddress(address);
}
std::string Replace(const char* source,unsigned pos,unsigned count,const char* replacement) {
    return std::string(source).replace(pos,count,replacement);
}
uint32_t Parse(const char* text) { return NET_ParseIPv4(text); }
}

int main(int argc,char** argv) {
    RunAddresses(argc>1?std::atoi(argv[1]):512);
}
