static int Exercise(U n) {
    for (U i=0;i<n;++i) {
        Begin(i);
        Setup();
        for (U mode=0;mode<8;++mode) {
            policyCase=mode;
            Require(Permissions()==!mode);
        }
        Require(policyIndex==27);
        for (auto name:{"Missing","FAILED","Quiet","ROOT/","Root","root/",
                        "Error","retire","A/LongDirectoryName\\","a/longdirectoryname\\"})
            std::printf("add%d ",int(Add(name)));
        std::printf("t%.12g ",Elapsed(clockTicks-257));
        Poll();
        for (auto name:{"NotWatched","ROOT/","root/","ERROR","quiet"})
            std::printf("remove%d ",int(Remove(name)));
        Poll();
        Finish();
        End();
    }
    return 0;
}
