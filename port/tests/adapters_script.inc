static int Run(unsigned n) {
    dvt.GetAdapterCount=AdapterCount; dvt.GetAdapterIdentifier=Identifier;
    dvt.GetAdapterModeCount=ModeCount; dvt.EnumAdapterModes=Mode;
    fvt.EnumAdapters=Adapters;
    avt.GetDesc=AdapterDesc; avt.EnumOutputs=Outputs; avt.Release=ReleaseAdapter;
    ovt.GetDesc=OutputDesc; ovt.GetDisplayModeList=Modes; ovt.Release=ReleaseOutput;
    for (auto& x:adapter) x.lpVtbl=&avt;
    for (auto& x:outputs) x.lpVtbl=&ovt;
    floats::Random r{0xbad770};
    for (U i=0; i<n; ++i) {
        seed=r.Next();
        count=r.Next()%5; invalid=r.Next()%7;
        closing=false; acquired=releases=0;
        Test9(r.Next()%5,r.Next()%4);
        Test10();
        std::puts("");
    }
    return 0;
}
