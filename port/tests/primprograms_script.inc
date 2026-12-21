static void Exercise(unsigned n) {
    const char* names[]{
        "TAlphaBlendLinearSample","TAlphaBlendLinearSampleNoDepth",
        "TAlphaBlendLinearSampleNoDepthWrap","TCommand","TCommandGlow","TCommandOther",
        "TCursor","TLifeBar","TMinimapFog","TMinimapIntel","TRed","TResourceIcon",
        "TSelectionBracket","TStrategicFormationIcon","TStrategicIcon","TYUVMovie","TYellow",
        "tyellow","","T","a very long name that does not exist"
    };
    SelectAndPrint("");
    for (auto* name:names) {
        fail=true;
        SelectAndPrint(name);
        fail=false;
        SelectAndPrint(name);
        SelectAndPrint(name);
    }
    floats::Random rng{0x43a590};
    for (unsigned i=0;i<n;++i) {
        float a=rng.Finite(),b=rng.Finite(),c=rng.Finite(),d=rng.Finite();
        Sum(a,b,c,d);
        std::uint16_t source[8]{},dest[8]{};
        for (auto& word:source) word=std::uint16_t(rng.Next());
        Copy(source,dest,i%9);
        floats::Print(dest);
        SelectAndPrint(names[rng.Next()%(sizeof(names)/sizeof(names[0]))]);
    }
}
