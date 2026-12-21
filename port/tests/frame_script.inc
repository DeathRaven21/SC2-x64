static int Run(int count) {
    Setup();
    floats::Random r{0xb9d210};
    auto viewport = [&] { return Viewport{r.Next(),r.Next(),r.Next(),r.Next(),
        floats::FromBits(r.Next()),floats::FromBits(r.Next())}; };
    for (int i=0; i<count; ++i) {
        pending=r.Next()%8;
        hasSurface=i%2;
        result=(i&2) ? E_FAIL : (i&4) ? 2 : S_OK;
        chains.clear();
        for (int j=0; j<i%7; ++j) chains.push_back(&swaps[r.Next()%6]);
        fromDriver=viewport();
        Viewport input=viewport(), a=input, b=input;
        CursorContext::Point hotspot{int(r.Next()),int(r.Next())};
        Apply(input,a,b,hotspot,(i&8)!=0,r.Next());
        floats::Print(a);
        floats::Print(b);
        std::putchar('\n');
    }
    return 0;
}
