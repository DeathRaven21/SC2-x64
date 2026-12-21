static int Run(unsigned n) {
    factory::Setup();
    floats::Random r{0xb9f3c0};
    for (trial=0; trial<n; ++trial) {
        effectctx::Sample sample(trial,r);
        stage=trial%7;
        source=trial%6<4 ? 2 : unsigned((trial/6)%4);
        option=(trial/7)%16;
        usePool=(trial&1)!=0;
        opened=(trial&2)!=0;
        shortWrite=(trial&4)!=0;
        length=trial%59;
        codeSize=(trial/3)%64;
        for (auto& b : input) b=char(r.Next());
        for (auto& b : binary) b=char(r.Next());
        std::memset(message,0,sizeof message);
        effectctx::Sample::Fill(message,trial%64,r);
        Test(sample);
        std::puts("");
    }
    return 0;
}
