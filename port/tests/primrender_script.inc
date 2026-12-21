static int Exercise(unsigned n) {
    floats::Random matrices{0x10c5a64u};
    for (unsigned i=0;i<4096;++i) {
        Matrix a{},b{};
        for (auto& row:a.row) for (auto& f:row) f=matrices.Finite();
        for (auto& row:b.row) for (auto& f:row) f=matrices.Finite();
        Multiply(a,b);
        std::putchar('\n');
    }
    Setup();
    floats::Random rng{0x43c680};
    auto draw=[&](unsigned mode) {
        auto next=[&] {
            return Vertex{{rng.Value(),rng.Value(),rng.Value()},rng.Next(),{rng.Value(),rng.Value()}};
        };
        Vertex v[]{next(),next(),next(),next()};
        Issue(mode,v);
    };
    auto change=[&](unsigned mode) {
        Matrix view{},projection{};
        for (auto& row:view.row) for (auto& f:row) f=rng.Value();
        for (auto& row:projection.row) for (auto& f:row) f=rng.Value();
        SetMatrices(mode,view,projection);
        std::printf("camera%u ",mode);
        floats::Print(view);
        floats::Print(projection);
    };
    SelectName("TAlphaBlendLinearSample");
    Flush();
    // Two copies of the same atlas entry and a different entry in one batch.
    for (unsigned id:{0,0,1}) { RawTexture(id); draw(0); }
    Flush();
    draw(0);
    Flush();
    for (unsigned id:{5,6,7,8,9,2,2,3,4,1}) { RawTexture(id); draw(0); }
    Flush();
    // Exercise the three planar maps, the render target path and restoration
    // after one temporary draw. Calling Override with the current name is inert.
    for (U i=0;i<3;++i) SetSlot(i,i,true);
    Override("TYUVMovie",true);
    Override("TYUVMovie",false);
    draw(0);
    Flush();
    draw(0);
    Override("TRed",false);
    draw(0);
    Flush();
    SetTarget(0);
    draw(0);
    SetTarget(0);
    draw(0);
    SetTarget(1);
    Override("TYUVMovie",true);
    draw(0);
    Flush();
    ReleaseTextures();
    change(2);
    for (U i=0;i<2049;++i) draw(0);
    Flush();
    const char* names[]{"TAlphaBlendLinearSample","TYUVMovie","TRed","TCommandGlow",
                        "TStrategicFormationIcon","TCommand","TLifeBar","unknown"};
    for (unsigned i=0;i<n;++i) {
        U value=rng.Next();
        U index=rng.Next();
        switch (value%16) {
            case 0: SelectName(names[index%8]); break;
            case 1: Override(names[index%8],(index&8)!=0); break;
            case 2: SetSlot(0,index%4,false); break;
            case 3: SetSlot(index%3,(index/3)%4,true); break;
            case 4: SetTarget(index%3); break;
            case 5: case 6: RawTexture(index%10); break;
            case 7: ReleaseTextures(); break;
            case 8: change(index%3); break;
            case 9: Flush(); break;
            default: draw(index%4); break;
        }
        Status();
    }
    Flush();
    draw(0);
    Teardown();
    return 0;
}
