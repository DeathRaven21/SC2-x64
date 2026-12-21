namespace prefetchtest {
static std::string Input(unsigned n) {
    static const char* cases[]={"","\\","ATLAS/Foo.Dds","A//B\\C\\..\\D","..//.\\","abc",
                               "\xc7\x86_AaZz/123","Maps\\Mission 01\\Main.scmap","A\\\0Z"};
    auto s=std::string(cases[n%9]);
    if (n>=9) s+=std::string(n%78,char('A'+n%26))+"\\D3D\\tail.dds";
    if (n%9==8) s.append("\0Part\\B",7);
    return s;
}

static void Run(unsigned count,const char* path) {
    Register();
    Wire wire(path);
    {
        Writer out(wire.file);
        Id id;
        for (unsigned n=0;n<count;++n) {
            auto s=Input(n);
            Set(id,s,n%3);
            Bytes(Get(id));
            out.Save(id,n&1);
        }
    }
    wire.Rewind();
    {
        Reader in(wire.file);
        Id id;
        for (unsigned n=0;n<count;++n) {
            Id expected;
            Set(expected,Input(n),n%3);
            in.Load(id,n&1);
            Check(Get(id)==Get(expected));
            Bytes(Get(id));
        }
    }
    Finish();
}
} // namespace prefetchtest
