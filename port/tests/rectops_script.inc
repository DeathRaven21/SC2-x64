namespace rectops {
static int Run(int n) {
    floats::Random rng{0xa8211};
    auto next=[&]() { return int(rng.Next()%7)-3; };
    for (int i=0;i<n;++i) {
        auto value=[&]() { return i%4?next():int(rng.Next()); };
        I a{value(),value(),value(),value()},b{value(),value(),value(),value()};
        if (i%3) {
            if (a.x1<a.x0) std::swap(a.x0,a.x1);
            if (a.y1<a.y0) std::swap(a.y0,a.y1);
            if (b.x1<b.x0) std::swap(b.x0,b.x1);
            if (b.y1<b.y0) std::swap(b.y0,b.y1);
        }
        if (i%9==0) b.x0=a.x1;
        if (i%5==0) b.y0=a.y1;
        int x=i%2?a.x0:b.x1,y=i%2?b.y1:a.y1;
        int factor=(i%3?-3:int(rng.Next()))|1;
        if (factor==-1) factor=3;
        Integer(a,b,x,y,factor);
        auto f=[&](int n) { return i%4?float(n):rng.Finite(); };
        F p{f(a.x0),f(a.y0),f(a.x1),f(a.y1)},q{f(b.x0),f(b.y0),f(b.x1),f(b.y1)};
        if (i%101==0) p.x0=floats::FromBits(0x7fc00222);
        if (i%103==0) p.y0=floats::FromBits(0xff800000);
        if (i%107==0) q.y1=floats::FromBits(0x7f800000);
        Float(p,q,f(x),f(y),i%13?rng.Value():0.f);
        std::putchar('\n');
    }
    return 0;
}
} // namespace rectops
