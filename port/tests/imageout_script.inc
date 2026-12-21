static int Run(int n) {
    Setup();
    floats::Random r{0xb9cbd0};
    const char* names[]{"a", "long/texture/export path.dds", "map/\xce\xb2.png", "units/\xe9\x9b\xaa/texture.bmp"};
    for (int i=0;i<n;++i) {
        for (auto& c:bytes) c=char(r.Next());
        countBytes=1+r.Next()%sizeof bytes;
        result=i&1 ? S_OK : E_FAIL;
        Apply(names[(i/3)%4],i%5,i%3==0 ? countBytes : i%3==1 ? 0 : 11);
        std::putchar('\n');
    }
    return 0;
}
