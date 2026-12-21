namespace stacktest {
using U=uint32_t;
struct Probe final : CallstackHost {
    unsigned serial=0;
    bool initOk=true;
    std::string file;
    void SetOptions(U options) override { std::printf("options%x ",options); }
    bool Initialize(bool modules) override { std::printf("init%d ",modules); return initOk; }
    void MarkProcess(const char* name) override { std::printf("mark%s ",name); }
    void Cleanup() override { std::printf("cleanup "); }
    void Capture(StackFrame& f) override {
        f.instruction=0x4ce9de;
        f.stack=f.frame=1;
    }
    bool Next(StackFrame& f) override {
        if (!f.stack || !f.frame) std::abort();
        auto i=U(f.cursor++);
        if (!i && f.instruction!=0x4ce9de) std::abort();
        std::printf("step%x ",U(f.instruction));
        if (i>=serial%12) return false;
        f.instruction=(i+serial)%4==0 ? 0u : (0x10001000u+serial*511u+i*89u);
        return true;
    }
    bool Symbol(uintptr_t a,U& displacement,char* name,unsigned capacity) override {
        if (capacity!=233) std::abort();
        if ((a&3)==0) return false;
        displacement=U(a>>3);
        auto text=(a&4) ? std::string(215,'s') : "symbol"+std::to_string(a);
        std::memcpy(name,text.c_str(),text.size()+1);
        return true;
    }
    bool Source(uintptr_t a,std::string& out,U& line,U& offset) override {
        if (a&2) return false;
        out="source/"+std::to_string(a)+".cpp";
        line=U(a%223);
        offset=U(a%107);
        return true;
    }
    bool Undecorate(const char* name,char* out,unsigned capacity,U flags) override {
        if (capacity!=1023) std::abort();
        std::printf("undec%s,%x ",name,flags);
        if (serial&1) return false;
        std::strcpy(out,flags ? "func" : "int func(unsigned)");
        return true;
    }
};
static Probe host;
static void Init();
static void Shutdown();
static unsigned Capture(unsigned,void**);
static void Symbol(U address);
static std::string Undecorate(const char*,bool);
static std::string Format(int,void* const*);
static std::string Exception(int n,void* const* frames);

static void Run(unsigned count) {
    void* frames[32];
    for (unsigned i=0;i<32;++i) frames[i]=reinterpret_cast<void*>(uintptr_t(0x100+i));
    for (unsigned i=0;i<count;++i) {
        host.serial=i;
        host.initOk=i%5!=0;
        std::printf("case%u ",i);
        if (Capture(4,frames)) std::abort();
        auto before=Undecorate("?func@@YAHI@Z",i&2);
        std::printf("[%s] ",before.c_str());
        Init();
        Init();
        auto n=Capture(i%11,frames);
        std::printf("frames%u ",n);
        for (unsigned k=0;k<n;++k) std::printf("%08x ",U(uintptr_t(frames[k])));
        auto raw=Format(int(n),frames);
        std::printf("format[%s] ",raw.c_str());
        Symbol(0xc0002230u+i);
        int limit=i%4==0 ? 32 : int(n);
        auto note=Exception(limit,frames);
        std::printf("what[%s] ",note.c_str());
        Shutdown();
        Shutdown();
        if (!Format(-1,frames).empty()) std::abort();
        std::printf("[%s]\n",Format(1,frames).c_str());
    }
}
} // namespace stacktest
