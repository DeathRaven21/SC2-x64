static int Run(unsigned n) {
    static const char* const masks[] = {nullptr,"","*.dds;*.tga;*.bmp;*.jpg;*.png;*.hlsl","*.*",
        "/textures/*.dds","?at.*;*.lua","*.png;*.HLSL","*","no_match"};
    static const char* const paths[] = {"/textures/full/path/to/image.DDS","tile.pNg","x.tga",
        "shaders/test.HLSL","file","application.lua","bat.png","", "sheet.dds.tmp","/textures/.DDS",
        "/textures/sub/UI_a.dds","other.BMP","map.SCMAP","cat","cat.jpG","name.xyz"};
    floats::Random rng{0x523a44u};
    Start();
    for (unsigned i=0;i<n;++i) {
        const char* mask=masks[i%9];
        Begin(mask);
        unsigned count=rng.Next()%23;
        for (unsigned j=0;j<count;++j) {
            const char* name=paths[rng.Next()%16];
            unsigned action=rng.Next()%7;
            uint64_t value=uint64_t(rng.Next())<<32;
            value|=rng.Next();
            Send(name,action,value);
            if (j%7==3 && mask && *mask) Drain();
        }
        if (mask && *mask && i%3) { Drain(); Drain(); }
        End();
        std::putchar('\n');
    }
    return 0;
}
