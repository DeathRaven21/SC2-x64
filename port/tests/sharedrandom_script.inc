static int Run(unsigned count) {
    floats::Random r{0x50f390};
    for (unsigned i=0;i<count;++i) {
        if (!(i%1301)) {
            int64_t seconds[]={0,1600000000,2147483647,0x7fffd27f,0x7fffd280,0x100000000ll};
            unsigned ticks=r.Next(),seed=r.Next();
            Seed(seconds[(i/1301)%6],ticks,seed);
        }
        float lo=r.Finite(),hi=r.Finite();
        if (i%4==0) { lo=0; hi=1; }
        if (i%4==1) { lo=r.Value(); hi=r.Value(); }
        if (i%4==2) hi=lo;
        floats::Print(Local(lo,hi));
        floats::Print(Shared(lo,hi));
        floats::Print(Next());
        floats::Print(Bit());
        const unsigned bound[]{0,1,2,13,65536,0x80000000u,~0u,r.Next()};
        floats::Print(Integer(bound[i%8]));
        unsigned first=bound[(i/8)%8],last=bound[i%8];
        floats::Print(Integer(first,last));
        // This draw checks that even equal endpoints consumed a word.
        floats::Print(Next());
        std::putchar('\n');
    }
    return 0;
}
