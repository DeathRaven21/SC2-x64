static int Run(unsigned count,const char* path) {
    Setup();
    FILE* file=std::fopen(path,"w+b");
    if (!file) return 2;
    floats::Random rng{0x49b710};
    for (unsigned n=0;n<count;++n) {
        auto vec=[&] { return n%5 ? gpg::Vector3{rng.Value(),rng.Value(),rng.Value()} :
                                   gpg::Vector3{rng.Finite(),rng.Finite(),rng.Finite()}; };
        auto box=[&] { return Box{vec(),{vec(),vec(),vec()},vec()}; };
        Box source=box(),other=box(),target{};
        if (!(n%3)) {
            source.axis[0]={1,0,0};
            source.axis[1]={0,1,0};
            source.axis[2]={0,0,1};
        }
        if (!(n%7)) source.extent={-0.f,0.f,-0.f};
        if (!(n%11)) source.center.y=floats::FromBits(0xff801234u);
        if (!(n%13)) source.extent.x=floats::FromBits(0x7f801234u);
        if (!(n%17)) source.center.x=-0.f;
        if (!(n%19)) source.axis[0].z=floats::FromBits(0xff805678u);
        if (!(n%23)) source.axis[2]={};
        Geometry(source,other);
        std::rewind(file);
        Save(file,source,n&1);
        long length=std::ftell(file);
        if (length<=0 || length>256) return 3;
        std::rewind(file);
        for (long i=0;i<length;++i) std::printf("%02x",std::fgetc(file));
        std::putchar(' ');
        std::rewind(file);
        Load(file,target,n&1);
        if (std::ftell(file)!=length) return 4;
        floats::Print(target);
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    return 0;
}
