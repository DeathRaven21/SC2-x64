#include "../src/moho/PlatformRegistry.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace regtest { using Moho::RegistryHost; }
#include "platregistry_script.inc"
namespace regtest {
static U Get(const char* p,void* data,U n) { return PLAT_GetRegistryValue(host,p,data,n); }
static bool Set(const char* p,const void* data,U n,U t) { return PLAT_SetRegistryValue(host,p,data,n,t); }
static bool Dword(const char* p,U n) { return PLAT_SetRegistryDword(host,p,n); }
static bool String(const char* p,const char* s) { return PLAT_SetRegistryString(host,p,s); }
}
int main(int argc,char** argv) { regtest::Run(argc>1 ? std::atoi(argv[1]) : 486); }
