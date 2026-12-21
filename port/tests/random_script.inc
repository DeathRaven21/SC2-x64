static int Run(int n) {
    floats::Random inputs{0xb92450};
    uint32_t lcg = 123;
    Snapshot(false);
    // Compare every word, the normalized next index and the countdown both
    // sides of refresh, with identical odd/even seeds and a default reseed.
    for (uint32_t seed : {0u,1u,2u,3u,4357u,0x80000000u,0xffffffffu}) {
        Seed(seed);
        Snapshot(false);
        for (int i = 0; i < 1250; ++i) {
            if (i%624 <= 1 || i%624 == 623) Snapshot(false);
            floats::Print(Draw(false,0));
        }
        putchar('\n');
    }
    Unseeded();
    floats::Print(Draw(false,0));
    Snapshot(false);
    Snapshot(true);
    for (int i = 0; i < n; ++i) {
        bool tls = (inputs.Next() & 1) != 0;
        uint32_t hi = inputs.Next(), lo = inputs.Next();
        if (hi == 0xffffffffu || hi+1 == lo) hi = lo = 7;
        float a = inputs.Value(), b = inputs.Value();
        if (i%3011 == 0) {
            ticks = inputs.Next();
            Reseed();
            Snapshot(false);
            Snapshot(true);
        }
        switch (inputs.Next()%12) {
        case 0: case 1: case 2: floats::Print(Draw(tls,i%3)); break;
        case 3: floats::Print(Bit(tls)); break;
        case 4: case 5: floats::Print(Integer(tls,true,0,hi,i&1)); break;
        case 6: case 7: floats::Print(Integer(tls,false,lo,hi,i&1)); break;
        case 8: floats::Print(Real(tls,0,a,b)); break;
        case 9: floats::Print(Real(tls,1,a,b)); break;
        case 10: floats::Print(Real(tls,2,a,b)); break;
        case 11: floats::Print(Real(tls,3,a,b)); break;
        }
        floats::Print(Lcg(lcg));
        floats::Print(lcg);
        if (i%521 == 0) { Snapshot(false); Snapshot(true); }
        putchar('\n');
    }
    Snapshot(false); Snapshot(true);
    return 0;
}
