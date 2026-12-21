static int Run(int n) {
    Setup();
    floats::Random r{0xb9c990};
    for (int i=0;i<n;++i) {
        RECT from{LONG(r.Next()),LONG(r.Next()),LONG(r.Next()),LONG(r.Next())};
        RECT to{LONG(r.Next()),LONG(r.Next()),LONG(r.Next()),LONG(r.Next())};
        viewport={int(r.Next()),int(r.Next()),r.Next(),r.Next(),r.Finite(),r.Finite()};
        U w=r.Next(),h=r.Next(),format=r.Next()%22,levels=r.Next();
        U mode=(i/8)%4;
        passes=r.Next()%5;
        Apply(i&1 ? &from : nullptr,i&2 ? &to : nullptr,(i&4)!=0,(i&32)!=0,
              w,h,format,levels,mode);
        std::putchar('\n');
    }
    return 0;
}
