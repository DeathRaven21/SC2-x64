namespace device_test {
static int Run(int n) {
    floats::Random rnd{0x91c8362};
    PrepareViewport();
    for (int i=0; i<n; ++i) {
        U width=rnd.Next(),height=rnd.Next();
        area={int(width),int(height)};
        Construct(i&1,names[(i>>1)%8],area);
        Configure(false,i&2,i&4,i&8,i&16);
        handle=(i&1)!=0;
        Refresh(i&2,int(rnd.Next()),int(rnd.Next()));
        Attach();
        Erase();
        Paint();
        for (U j=0; j<6; ++j) {
            U message=j==0 ? rnd.Next() : 0x20;
            U w=rnd.Next(),l=(rnd.Next()&0xffff0000u) | (j==1 ? 2 : 1);
            if (j==3) Configure(true,i&2,i&4,i&8,i&16);
            Trace('m',Message(message,w,l));
        }
        Erase();
        if (i&32) Attach();
        if (i&64) Paint();
        Configure(false,false,true,false,false);
        if (i&128) Erase();
        ReleaseWindow();
        std::puts("");
    }
    ShutdownCases();
    return 0;
}
} // namespace device_test
