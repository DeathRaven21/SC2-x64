namespace device_test {
static int Run(int n) {
    floats::Random rnd{0xc856a40};
    Setup();
    for (phase=0; phase<U(n); ++phase) {
        mutate = phase%3==1;
        unsigned count = 1u+((phase>>2)&1);
        auto c = MakeContext(rnd,count);
        Trace('p',phase);
        Start(c,phase&1,phase&2);
        Inspect();
        for (bool failed : {false,true}) {
            failFactory = failed;
            Targets();
        }
        if (phase&4) Cursor();
        texWidth = phase&8 ? floats::FromBits(rnd.Next()) : rnd.Value();
        texHeight = phase&16 ? floats::FromBits(rnd.Next()) : rnd.Value();
        Clone(rnd.Next(),phase&1);
        Select(count);
        // Exercise the early-outs, lost scene, first present and reset path.
        Frame(2,false,true);
        Frame(0,phase&8,false);
        Frame(0,!(phase&8),false);
        if (phase%4==0) Frame(1,false,true);
        else if (phase%4==1) ResetCurrent();
        else if (phase%4==2) Samples(rnd.Next());
        else ResetTo(MakeContext(rnd,count==1 ? 2 : 1));
        Inspect();
        auto text = std::to_string(int32_t(rnd.Next()));
        if (phase%5==0) text = "   -73 and more trailing input";
        if (phase%7==0) text = "not-a-number";
        Command(11,text,phase%4);
        Command(12,text,phase%3+1);
        Stop();
        std::puts("");
    }
    Complete();
    return 0;
}
} // namespace device_test
