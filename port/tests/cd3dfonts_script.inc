namespace font_test {
static int Run(int argc,char** argv) {
    archives=argc>1 && !std::strcmp(argv[1],"--archives");
    if (archives) {
        ReadFiles();
        Setup();
        Load();
        return registered==files.size() ? 0 : 3;
    }
    // Synthetic inputs only. Neither fixture includes any game material.
    Setup();
    Load();
    int n=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x433300};
    for (int i=0; i<n; ++i) {
        Bytes data(1+rng.Next()%113);
        for (auto& b:data) b=char(rng.Next());
        auto archive=MakeZip(data,i);
        Archive(archive,data);
        auto encoded=EncodeFixture(archive);
        files={{"missing.ttf","",{}},{"empty.ttf","/empty.ttf",{}},
               {"direct.ttf","/fonts/example.ttf",data},
               {"long-enough-to-allocate.ttf",i%2 ? "resolved.ttf.EnC" : "x.enc",std::move(encoded)}};
        registered=0;
        Load();
        Check(registered==2);
        std::puts("");
    }
    Extra();
    return 0;
}
} // namespace font_test
