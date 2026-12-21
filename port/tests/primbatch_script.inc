static int Exercise(unsigned count) {
    floats::Random rng{0x43aff0};
    std::vector<Vertex> input;
    std::vector<Index> indices;
    for (unsigned i=0;i<18000;++i) {
        input.push_back({{rng.Value(),rng.Value(),rng.Value()},rng.Next(),{rng.Value(),rng.Value()}});
        indices.push_back(Index(rng.Next()%131));
    }
    // Exercise the copy path with raw signaling NaNs, infinities and
    // negative zero already present in the input storage.
    for (unsigned i=0;i<16;++i) {
        input[i].position.x=floats::FromBits(0x7f800020u+i);
        input[i].position.z=floats::FromBits(0xff800000u);
        input[i].texCoord.u=floats::FromBits(0x80000000u);
        input[i].texCoord.v=floats::FromBits(0xff800400u+i);
    }
    for (bool reserve : {false,true}) {
        Session s(reserve);
        for (unsigned j=0;j<4;++j) {
            for (bool remap : {false,true}) {
                for (unsigned n : {0u,1u,2u,3u,4097u}) {
                    s.Bulk(j,input.data(),131,remap?indices.data():nullptr,n);
                    s.Draw(j,input.data());
                    s.Finish();
                }
            }
        }
        for (unsigned j=0;j<4;++j) {
            s.Bulk(3,input.data(),131,nullptr,2048);
            s.Draw(j,input.data());
            s.Finish();
        }
    }
    Session session(true);
    for (unsigned i=0;i<count;++i) {
        std::printf("%u ",i);
        if (i%19==0) {
            session.Finish();
            session.UVs({rng.Value(),rng.Value()},{rng.Value(),rng.Value()});
        }
        const unsigned mode=rng.Next()%18;
        unsigned first=rng.Next()%400;
        auto* p=input.data()+first;
        if (mode<6) session.Draw(mode,p);
        else if (mode<14) {
            const unsigned vertices=1+rng.Next()%150;
            const unsigned n=rng.Next()%14;
            for (unsigned j=0;j<n*4;++j) indices[j]=Index(rng.Next()%vertices);
            session.Bulk((mode-6)%4,p,vertices,mode<10?indices.data():nullptr,n);
        } else if (mode<17) {
            Matrix a{},b{};
            for (auto& row:a.row) for (float& x:row) x=rng.Value();
            for (auto& row:b.row) for (float& x:row) x=rng.Value();
            session.Matrices(mode-14,a,b);
        } else session.Finish();
    }
    session.Finish();
    return 0;
}
