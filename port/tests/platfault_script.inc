namespace faulttest {
using U=uint32_t;
static bool prepared;
static void Prepare() {
    if (prepared) std::abort();
    prepared=true;
    std::printf("prepare ");
}
static void Report(U code,U ip) {
    if (!prepared) std::abort();
    prepared=false;
    std::printf("report%08x,%08x ",code,ip);
}
static const char* Name(U);
static bool Enabled(int,const char* const*);
static int Handle(int,const char* const*,U code,U ip,U kind,U address,std::string& out);
static void Run(unsigned count) {
    constexpr U codes[]={0x80000002,0x80000003,0x80000004,0xc0000005,0xc0000006,0xc000001d,
        0xc0000025,0xc0000026,0xc000008c,0xc000008d,0xc000008e,0xc000008f,0xc0000090,
        0xc0000091,0xc0000092,0xc0000093,0xc0000094,0xc0000095,0xc0000096,0xc00000fd,
        0,0x80000000,0xc00000fe,0xfffffffe};
    for (unsigned i=0;i<count;++i) {
        U code=codes[(i/4)%24];
        U ip=0x400000u+i*20244021u;
        unsigned mode=i%4;
        const char* argv[]={"test",mode==1 ? "/BuGReport" : "/NOBUGreport","/bugreport"};
        int argc=mode==0 ? 1 : mode==3 ? 3 : 2;
        bool enabled=Enabled(argc,argv);
        std::string text;
        int result=Handle(argc,argv,code,ip,(i/96)%3,i*39159u,text);
        std::printf("%08x %s %d %d [%s]\n",code,Name(code),enabled,result,text.c_str());
        if (prepared || enabled!=(mode!=2) || result!=int(enabled)) std::abort();
    }
}
} // namespace faulttest
