static int Archives() {
    _setmode(_fileno(stdin),_O_BINARY);
    U n;
    while (std::fread(&n,1,4,stdin)==4) {
        if (n<128 || n>(128u<<20)) return 3;
        raw.resize(n);
        if (std::fread(raw.data(),1,n,stdin)!=n) return 4;
        // Independently verify the length before letting the x86 reader
        // access data. It ignores its input-size parameter.
        bool match=!std::memcmp(raw.data(),"DDS ",4) && !std::memcmp(raw.data()+84,"DXT5",4);
        if (match) {
            U w,h;
            std::memcpy(&w,raw.data()+16,4); std::memcpy(&h,raw.data()+12,4);
            if (!w || !h || w>65536 || h>65536 || uint64_t((w+3)/4)*((h+3)/4)*16!=n-128) return 5;
        }
        Output out;
        out.Read(raw.data(),n);
        if (match && (out.Size()!=n-128 || std::memcmp(out.Data(),raw.data()+128,n-128))) return 6;
        std::printf("%u %u %u\n",out.w,out.h,out.Size());
        std::fflush(stdout);
    }
    return std::ferror(stdin) ? 7 : 0;
}

static void Dump(const Output& x,const char* old) {
    U hash=2166136261;
    for (U i=0;i<x.Size();++i) hash=(hash^static_cast<unsigned char>(x.Data()[i]))*16777619;
    std::printf("(%u,%u,%u,%d,%08x)",x.w,x.h,x.Size(),x.Data()==old,hash);
}
static int Run(int argc,char** argv) {
    if (argc>1 && !std::strcmp(argv[1],"--archives")) return Archives();
    Setup();
    int count=argc>1 ? std::atoi(argv[1]) : 10;
    floats::Random r{0xb9ce10};
    for (int i=0;i<count;++i) {
        U w=1+r.Next()%191,h=1+r.Next()%137;
        U pitch=((w+3)/4)*16, rows=(h+3)/4, n=pitch*rows;
        stride=pitch+((i&1) ? r.Next()%79 : 0);
        desc={w,h,1,1,DXGI_FORMAT_BC3_UNORM,{1,0},D3D10_USAGE_DEFAULT,r.Next(),0,r.Next()};
        raw.resize(128+n+r.Next()%95);
        padded.resize(stride*rows);
        for (auto& c:raw) c=char(r.Next());
        std::memcpy(raw.data(),i%13 ? "DDS " : "XDS ",4);
        std::memcpy(raw.data()+84,i%17 ? "DXT5" : "DXT1",4);
        Store(raw.data()+16,w); Store(raw.data()+12,h);
        for (U j=0;j<rows;++j) std::memcpy(padded.data()+j*stride,raw.data()+128+j*pitch,pitch);
        fail=(i%11==0);
        U initial=i%3==0 ? n : i%3==1 ? 13 : 0;
        Output x,y;
        x.Init(initial);
        y.Init(initial);
        const char* old=x.Data();
        const char* oldGPU=y.Data();
        const char* p=i%37 ? raw.data() : nullptr;
        x.Read(p,raw.size());
        Dump(x,old);
        y.GPU(p,raw.size());
        Dump(y,oldGPU);
        if (p && i%13 && i%17) Check(x.Size()==n && !std::memcmp(x.Data(),raw.data()+128,n));
        if (p && !fail) Check(y.Size()==n && !std::memcmp(y.Data(),raw.data()+128,n));
        std::putchar('\n');
    }
    return 0;
}
