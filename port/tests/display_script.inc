static int Run(int n) {
    floats::Random rng{0xb9f280};
    for (int i = 0; i < n; ++i) {
        DeviceContext c{DeviceContext::API(i%3)};
        c.option08 = i%2; c.adapter = rng.Next(); c.vsync = i%3 != 0;
        c.supportsInstancing = i%2; c.supportsFloat16 = i%4 > 1;
        c.vertexProfile = rng.Next(); c.pixelProfile = rng.Next();
        c.maxPrimitiveCount = rng.Next(); c.maxVertexIndex = rng.Next();
        for (int j = 0; j < i%6; ++j) {
            Head h;
            h.focusWindow = reinterpret_cast<void*>(uintptr_t(rng.Next()));
            h.deviceWindow = (i+j)%8 ? reinterpret_cast<void*>(uintptr_t(rng.Next())) : nullptr;
            h.deviceId = rng.Next(); h.vendorId = rng.Next(); h.fullscreen = (i+j)%4 < 2;
            h.mode = {rng.Next(),rng.Next(),rng.Next()};
            h.sampleType = rng.Next()%17; h.sampleQuality = rng.Next();
            h.adapterName.assign(rng.Next()%44, char('A'+j));
            for (unsigned k = rng.Next()%4; k; --k)
                h.samples.push_back({rng.Next(),rng.Next(),std::string(rng.Next()%34,char('a'+k))});
            for (unsigned k = rng.Next()%5; k; --k) h.modes.push_back({rng.Next(),rng.Next(),rng.Next()});
            for (auto v : {&h.textureFormats,&h.targetFormats,&h.depthFormats})
                for (unsigned k = rng.Next()%7; k; --k) v->push_back(rng.Next()%16);
            c.AddHead(h);
        }
        Check(c,rng.Next()%16);
    }
    return 0;
}
