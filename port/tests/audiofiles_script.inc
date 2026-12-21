namespace filetest {
static int Run(unsigned count) {
    floats::Random rng{0x50f600};
    Init();
    for (unsigned i=0;i<count;++i) {
        length=rng.Next()%64;
        status=i%5;
        readLimit=rng.Next()%40;
        seekMode=i%4;
        for (auto& b:bytes) b=char(rng.Next());
        auto* buffer=Allocate(96);
        Check(buffer!=nullptr);
        std::memcpy(buffer,bytes,96);
        buffer=Grow(buffer,160);
        Check(buffer && !std::memcmp(buffer,bytes,96));
        U size=0x7fffffff;
        int result=Open(i%2 ? "/sounds/win/fmod/music.fsb" : "voice.fev",size);
        std::printf(" o%d:%u",result,size);
        if (!result) {
            for (U n:{0u,length/2,length-length/2,87u}) {
                U read=~0u;
                std::memset(buffer,0xfe,96);
                int rc=Read(buffer,n,read);
                Check(read<=n);
                auto* data=static_cast<unsigned char*>(buffer);
                U hash=0;
                for (unsigned j=0;j<read;++j) hash=hash*31+data[j];
                std::printf(" r%d:%u:%d:%08x",rc,read,int(data[read]),hash);
            }
            for (U position:{0u,rng.Next(),~0u}) std::printf(" =%d",Seek(position));
        }
        std::printf(" c%d",Close());
        Release(buffer);
        if (!(i%8)) Report(rng.Next());
        std::putchar('\n');
    }
    return 0;
}
} // namespace filetest
