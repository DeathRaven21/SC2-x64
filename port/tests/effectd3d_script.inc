static int Run(int n) {
    Setup9();
    Setup10();
    SetupDevice();
    Defaults();
    floats::Random random{0xba46f0};
    for (int i = 0; i < n; ++i) {
        trial = unsigned(i);
        effectctx::Sample sample(trial,random);
        index=random.Next();
        count=(trial/3)%6;
        mode=trial%3;
        bytes=random.Next();
        number=int(random.Next());
        value=random.Finite();
        fx::boolean=BOOL(trial%5)-2;
        result=(trial&1) ? E_FAIL : S_OK;
        std::memset(payload,0,sizeof payload);
        effectctx::Sample::Fill(payload,trial%sizeof payload,random);
        for (float& x : values) x=random.Finite();
        refs=1;
        EffectCase(sample,false);
        EffectCase(sample,true);
        Check(!refs);
        PoolCase(sample);
        std::puts("");
    }
    return 0;
}
