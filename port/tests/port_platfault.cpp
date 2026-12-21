#include "../src/moho/PlatformFault.h"
#include "../src/moho/CommandLine.h"
#include <cstdio>
#include <cstdlib>
#include "platfault_script.inc"
namespace faulttest {
struct Host final : Moho::FaultHost {
    Filter filter=nullptr;
    void SetFilter(Filter f) override { filter=f; }
    void PrepareReport() override { Prepare(); }
    void Report(const Moho::StructuredException& e) override { faulttest::Report(e.code,U(e.instruction)); }
};
static Host host;
static const char* Name(U code) { return Moho::PLAT_ExceptionName(code); }
static bool Enabled(int argc,const char* const* argv) {
    return Moho::PLAT_BugReportsEnabled(Moho::CommandLine(argc,argv));
}
static int Handle(int argc,const char* const* argv,U code,U ip,U kind,U address,std::string& out) {
    return host.filter(host,Moho::CommandLine(argc,argv),{code,ip,kind,address},&out);
}
static void Setup() {
    PLAT_SetExceptionFilter(host);
    if (!host.filter) std::abort();
    std::string text;
    const char* args[]={"test","/nobugreport"};
    if (host.filter(host,Moho::CommandLine(2,args),
        {0xc0000005,0x8282831285123456ull,0,0x44991234abcdef56ull},&text)
        || text.find("0x8282831285123456")==std::string::npos
        || text.find("0x44991234abcdef56")==std::string::npos) std::abort();
}
}
int main(int argc,char** argv) {
    faulttest::Setup();
    faulttest::Run(argc>1 ? std::atoi(argv[1]) : 576);
}
