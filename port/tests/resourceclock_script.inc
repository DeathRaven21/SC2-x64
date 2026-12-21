static int Run(int count) {
    const T invalid=0x7ffffffffffffffeLL,pos=invalid+1,neg=-pos-1;
    const T special[]={invalid,pos,neg,0,-1,1,42,1234567891011LL};
    for (auto a:special) for (auto b:special) Print(Add(a,b));
    for (uint32_t day:{0u,1u,2440588u,~1u,~0u}) Print(Midnight(day));
    Print(Epoch());
    std::puts("");
    uint64_t rng=0xfeb84127abc493e1ULL;
    auto next=[&]() { return rng=rng*6364136223846793005ULL+1; };
    for (int n=0;n<count;++n) {
        int sec=n==0 ? INT32_MIN : n==1 ? INT32_MAX : int32_t(next());
        int nano=n==0 ? INT32_MAX : n==1 ? INT32_MIN : int(next()%1000000000);
        T d=T(next()),v=T(next());
        Print(Add(d,v));
        Print(Duration(sec,d));
        Print(Whole(d));
        Print(Part(d));
        Print(To(sec,nano));
        auto utc=Epoch()+T(sec)*1000000+nano/1000;
        auto value=From(utc);
        Print(value.seconds);
        Print(value.nanos);
        Print(To(value.seconds,value.nanos));
        uint64_t ft=116444736000000000ULL+next()%41024448000000000ULL;
        value=Current(ft);
        Print(value.seconds);
        Print(value.nanos);
        std::puts("");
    }
    return 0;
}
