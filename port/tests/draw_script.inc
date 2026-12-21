static int Run(int count) {
    SetupDevices();
    floats::Random r{0xb9d3f0};
    Case c{};
    for (int i=0; i<count; ++i) {
        if (i%3 == 0) {
            c.first = r.Next()%6;
            c.second = r.Next()%6;
            c.depth = r.Next()%5;
            c.cube = r.Next()%7;
            c.face = r.Next()%6;
        }
        c.flags = i%8;
        c.argb = r.Next();
        c.z = r.Finite();
        c.mask = r.Next();
        c.stream = i%5 ? 0 : 1 + r.Next()%15;
        c.type = i%4;
        c.format = (i/2)%4;
        c.stride = i%2 ? r.Next()%512 : r.Next();
        c.start = r.Next();
        c.frequency = i%4 == 3 ? r.Next() : i%4;
        result = i%3 == 0 ? E_FAIL : i%3 == 1 ? S_OK : S_FALSE;
        U t = (i/4)%7;
        U n = i%7 ? r.Next() : i%3;
        U minVertex = r.Next(), offset = r.Next(), nv = r.Next();
        int base = int(r.Next());
        Apply(c,DrawContext(t,n,offset),DrawIndexedContext(t,minVertex,nv,n,offset,base),i%10);
        std::puts("");
    }
    return 0;
}
