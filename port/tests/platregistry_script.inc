namespace regtest {
using U=uint32_t;
struct Probe : RegistryHost {
    static constexpr Key token=Key(UINT64_C(0xaabbccdd11445566));
    unsigned mode=0;
    bool opened=false;
    static const char* Text(const char* name) { return name ? name : "<null>"; }
    bool Open(U root,const char* subkey,U access,Key& out) override {
        if (opened) std::abort();
        std::printf("open%08x,%s,%x ",root,Text(subkey),access);
        if (mode==1) return false;
        out=token;
        return opened=true;
    }
    bool Create(U root,const char* subkey,U access,Key& out) override {
        std::printf("create ");
        return Open(root,subkey,access,out);
    }
    bool Read(Key key,const char* name,void* data,U& n) override {
        if (!opened || key!=token) std::abort();
        std::printf("read%s,%u ",Text(name),n);
        if (mode==2) { n=1024; return false; }
        n/=2;
        std::memset(data,0x6d,n);
        return true;
    }
    bool Write(Key key,const char* name,U type,const void* data,U n) override {
        if (!opened || key!=token) std::abort();
        std::printf("write%s,%x,%d,%u,",Text(name),type,data!=nullptr,n);
        auto p=static_cast<const unsigned char*>(data);
        for (U i=0;i<n;++i) std::printf("%02x",p[i]);
        return mode!=2;
    }
    void Close(Key key) override {
        if (!opened || key!=token) std::abort();
        std::printf("close ");
        opened=false;
    }
    void Log(const char* text) override {
        if (opened) std::abort();
        std::printf("[%s] ",text);
    }
};
static Probe host;
static U Get(const char*,void*,U);
static bool Set(const char*,const void*,U,U);
static bool Dword(const char*,U);
static bool String(const char*,const char*);
static void Run(U count) {
    static const char* roots[]={"HKEY_CLASSES_ROOT","hkey_current_user","Hkey_LOCAL_MACHINE",
        "hkey_users","HKEY_PERFORMANCE_DATA","HKEY_CURRENT_CONFIG","HKEY_DYN_DATA","unknown",""};
    static const char* tails[]={"","\\","\\only-name","\\\\","\\a\\b","\\a\\b\\c\\d",
        "\\a\\b\\","\\a\\b\\\\c","/a/b"};
    for (U n=0;n<count;++n) {
        host.mode=n/81%3;
        std::string key=roots[n%9];
        key+=tails[n/9%9];
        auto path=key.c_str();
        uint8_t data[17]{};
        if (Get(nullptr,data,sizeof data) || Get(path,nullptr,1) || Get(path,data,0)
            || Set(nullptr,data,4,1)) std::abort();
        U got=Get(path,data,1+n%17);
        std::printf("got%u:",got);
        for (auto byte:data) std::printf("%02x",byte);
        bool a=Set(path,data,n%18,0x25u+n);
        bool b=Set(path,nullptr,0,3);
        bool c=Dword(path,0x40000000u+n*37);
        bool d=String(path,n&1 ? "test" : nullptr);
        std::printf(" %d%d%d%d\n",a,b,c,d);
        if (host.opened) std::abort();
    }
}
} // namespace regtest
