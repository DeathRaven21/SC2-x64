static int Exercise(unsigned n) {
    Describe("ren_MipSkipLevels");
    Describe("DumpPreloadedTextures");
    for (auto* value:{"","-1","1 2","3","0x20","17suffix","'15'","0000017",
                      "abc","2147483647","2147483648","-2147483650","999999999999999999999"})
        Run(("ren_MipSkipLevels "+std::string(value)).c_str());
    Run("DumpPreloadedTextures unused");
    unsigned seed=0x441d90;
    for (unsigned i=0;i<n;++i) {
        seed=seed*1664525u+1013904223u;
        Run(("REN_MIPSKIPLEVELS "+std::to_string(int(seed))).c_str());
        if (i%11==0) Run("DumpPreloadedTextures");
    }
    return 0;
}
