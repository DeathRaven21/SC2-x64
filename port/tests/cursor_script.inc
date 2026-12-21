static int Run(int n) {
    floats::Random r{0xbaf770};
    for (int i=0;i<n;++i) {
        counter=int(r.Next()%17)-8;
        rowPitch=128+r.Next()%192;
        for (auto& v:source) v=r.Next();
        CursorContext::Point p{int(r.Next()),int(r.Next())};
        Apply(p,i);
        std::printf(" %d %u\n",counter,Id(active));
    }
    return 0;
}
