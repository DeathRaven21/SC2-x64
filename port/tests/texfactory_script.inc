static int Run(int n) {
    Setup();
    floats::Random r{0xb9bdd0};
    for (int i=0;i<n;++i) {
        U source=i%3 ? 1 : 2;
        kind=3+(i/3)%4;
        sourceFormat=(i&1) ? D3DFMT_DXT5 : r.Next()%118;
        driverFormat=(i&2) ? sourceFormat : (i&4) ? D3DFMT_A8R8G8B8 : r.Next()%118;
        levels=1+r.Next()%12;
        sequence=r.Next();
        desc.Width=r.Next();
        desc.Height=r.Next();
        desc.Format=DXGI_FORMAT(r.Next()%89);
        desc.MipLevels=levels;
        desc.MiscFlags=(i&1) ? 4 : (i&2) ? 5 : 0;
        const char* name=i%5 ? "unit.dds" : "textures/terrain/a longer file name.dds";
        U options[]{0,r.Next()%4,r.Next()%21,(i&8) ? r.Next()%16 : 0,r.Next(),
                    (i&16) ? r.Next() : 0,(i&32) ? r.Next() : 0,r.Next()};
        Apply(source,name,options);
        std::putchar('\n');
    }
    return 0;
}
