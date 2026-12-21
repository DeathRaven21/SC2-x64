static int64_t now,frequency;
static void Reset();
static double Seconds(int64_t start);
static int64_t Micros(int64_t start);

static void Run(unsigned n) {
    constexpr int64_t rates[]={1,1000,1048576,10000000,3579545,24000000,312500000};
    uint32_t seed=0x8d453c52;
    for (unsigned i=0;i<n;++i) {
        seed=seed*1103515245u+12345;
        now=0x1220040000ll+int64_t(i)*0x280000;
        frequency=rates[i%7];
        auto delta=int64_t(int32_t(seed))*13;
        if (i%17==0) delta=0;
        int64_t start=now-delta;
        Reset();
        double s=Seconds(start);
        int64_t us=Micros(start);
        Reset();
        if (Micros(start)!=us || Seconds(start)!=s) std::abort();
        uint64_t bits;
        std::memcpy(&bits,&s,sizeof bits);
        std::printf("%016llx %lld\n",static_cast<unsigned long long>(bits),
                    static_cast<long long>(us));
    }
}
