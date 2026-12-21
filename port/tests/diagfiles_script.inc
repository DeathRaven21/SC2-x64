namespace diagfiles {
using U=uint32_t;
static void WideText(const wchar_t* p) {
    std::putchar('[');
    for (;*p;++p) std::printf("%04x",unsigned(*p));
    std::putchar(']');
}
struct Probe : FileHost {
    unsigned state=0;
    static Handle Id(U id) { return Handle(UINT64_C(0x6712345600000000)|id); }
    bool Launch(const wchar_t* text,U flags,Handle& process,Handle& thread) override {
        if (process || thread) std::abort();
        std::printf("run%08x",flags);
        WideText(text);
        if (state&1) return false;
        process=Id(1); thread=Id(2);
        return true;
    }
    void Wait(Handle process,U time) override {
        if (process!=Id(1)) std::abort();
        std::printf("wait%u",time);
    }
    void Close(Handle h) override {
        if (h!=Id(U(h))) std::abort();
        std::printf("close%u",U(h));
    }
    bool GetInfo(const char* path,bool archives,bool platform) override {
        std::printf("info%d%d[%s]",archives,platform,path);
        return state&2;
    }
    Handle Open(const wchar_t* text,U access,U share,U creation,U flags) override {
        std::printf("open%08x,%u,%u,%u",access,share,creation,flags);
        WideText(text);
        return ((state>>2)&3)==0 ? Invalid : Id(3);
    }
    bool Write(Handle file,const void* bytes,U length,U& written) override {
        if (file!=Id(3) || written) std::abort();
        std::printf("write%u:",length);
        auto p=static_cast<const unsigned char*>(bytes);
        for (U i=0;i<length;++i) std::printf("%02x",p[i]);
        written=((state>>2)&3)==2 ? length/2 : length;
        return ((state>>2)&3)!=1;
    }
    void FileError() override { std::printf("error"); }
};
static Probe host;
static void SetDirectory(const wchar_t*);
static void Add(const wchar_t*);
static void DxDiag();
static void Log(const char*,const std::string&);
static void Show();
static void Reset();

static void Run(unsigned count) {
    static const wchar_t* dirs[]={L"",L"short",L"already\\",L"spaces in name",
        L"/alias/",L"long dir\\\u65e5\u672c\u8a9e",L"x\\y",L"abcdefg"};
    static const char* names[]={"A","Case","app with spaces","application-long-name",
        "test-\xc3\xb1","c\xce\xa9","\xe8\xa9\xa6",""};
    for (unsigned n=0;n<count;++n) {
        host.state=n;
        std::printf("%u ",n);
        SetDirectory(dirs[(n*11+n/16)%8]);
        Add(nullptr);
        Add(L"");
        Add(L"File");
        Add(L"File");
        Add(L"file");
        Add(L"file.x");
        Add(L"fil");
        Add(L"\u2603.log");
        DxDiag();
        auto name=names[(n*5+n/8)%8];
        std::string text((n*7)%43,' ');
        for (unsigned i=0;i<text.size();++i) text[i]=char(i*100);
        Log(name,text);
        Show();
        host.state^=1;
        DxDiag();
        Log(name,"");
        Show();
        Reset();
        std::putchar('\n');
    }
}
} // namespace diagfiles
